#include "jimdroid/adb_bridge.hpp"
#include "jimdroid/adb_registrar.hpp"
#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/control_server.hpp"
#include "jimdroid/dhcp_server.hpp"
#include "jimdroid/dns_server.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/net_manager.hpp"
#include "jimdroid/sleep_inhibitor.hpp"
#include "jimdroid/web_server.hpp"

#include <csignal>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>

namespace {

jimdroid::ControlServer* g_ctl = nullptr;
jimdroid::WebServer* g_web = nullptr;
jimdroid::DnsServer* g_dns = nullptr;
jimdroid::DhcpServer* g_dhcp = nullptr;

bool parse_port_arg(std::string_view s, std::uint16_t& out) {
    if (s.empty()) return false;
    unsigned long v = 0;
    for (unsigned char c : s) {
        if (c < '0' || c > '9') return false;
        v = v * 10UL + static_cast<unsigned long>(c - '0');
        if (v > 65535UL) return false;
    }
    out = static_cast<std::uint16_t>(v);
    return true;
}

void handle_signal(int) {
    if (g_ctl) g_ctl->stop();
    if (g_web) g_web->stop();
    if (g_dns) g_dns->stop();
    if (g_dhcp) g_dhcp->stop();
}

} // namespace

int main(int argc, char** argv) {
    using namespace jimdroid;

    GlobalConfig cfg;
    std::string cfg_err;
    (void)ConfigStore::load_global(ConfigStore::default_global_config_path(), cfg, cfg_err);

    std::string socket_path = "/tmp/jimdroid-control.sock";
    std::string bridge_ip = "192.168.240.1";
    std::string bind_iface;
    std::uint16_t dns_port = 0;
    std::uint16_t dhcp_port = 0;
    bool once = false;
    bool enable_web = true;
    bool inhibit_sleep = false;

    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        if (a == "--once") {
            once = true;
        } else if (a == "--no-web") {
            enable_web = false;
        } else if (a == "--inhibit-sleep") {
            inhibit_sleep = true;
        } else if (a == "--socket" && i + 1 < argc) {
            socket_path = argv[++i];
        } else if (a == "--web-port" && i + 1 < argc) {
            if (!parse_port_arg(argv[++i], cfg.web_port)) {
                std::cerr << "Invalid --web-port value: " << argv[i] << '\n';
                return 1;
            }
        } else if (a == "--dns-port" && i + 1 < argc) {
            if (!parse_port_arg(argv[++i], dns_port)) {
                std::cerr << "Invalid --dns-port value: " << argv[i] << '\n';
                return 1;
            }
        } else if (a == "--dhcp-port" && i + 1 < argc) {
            if (!parse_port_arg(argv[++i], dhcp_port)) {
                std::cerr << "Invalid --dhcp-port value: " << argv[i] << '\n';
                return 1;
            }
        } else if (a == "--bridge-ip" && i + 1 < argc) {
            bridge_ip = argv[++i];
        } else if (a == "--iface" && i + 1 < argc) {
            bind_iface = argv[++i];
        }
    }

    BinderAllocation alloc;
    const auto alloc_res = BinderAllocator::allocate("default", cfg.binder_mode, alloc);
    const auto docker = DockerCoexist::inspect(cfg.firewall, cfg.bridge_name);

    AdbRegistrar adb_reg;
    const auto lxc_adb = adb_reg.register_instance("default-container", BackendKind::Lxc, cfg.adb_container_port);
    const auto compat_adb = adb_reg.register_instance("default-compat", BackendKind::Compat, cfg.adb_compat_port);

    std::cout << "jimdroidd starting (GPL-2.0-or-later, " << JIMDROID_VERSION << ")\n"
              << "  binder backend : " << to_string(alloc.mode) << " (" << alloc_res.message << ")\n"
              << "  docker         : " << (docker.docker_detected ? "detected" : "not detected") << '\n'
              << "  cgroup v2      : " << (docker.cgroup_v2 ? "yes" : "no") << '\n'
              << "  adb (container): " << lxc_adb.tcp_address() << " (" << lxc_adb.unix_socket << ")\n"
              << "  adb (compat)   : " << compat_adb.tcp_address() << " (" << compat_adb.unix_socket << ")\n"
              << "  control socket : " << socket_path << '\n'
              << "  web ui         : " << (enable_web ? (cfg.web_bind + ":" + std::to_string(cfg.web_port)) : "disabled") << '\n'
              << "  dns server     : " << (dns_port ? (bridge_ip + ":" + std::to_string(dns_port)) : "disabled (pass --dns-port)") << '\n'
              << "  dhcp server    : " << (dhcp_port ? (bridge_ip + ":" + std::to_string(dhcp_port)) : "disabled (pass --dhcp-port)") << '\n';

    if (once) {
        return 0;
    }

    const std::string root = ConfigStore::default_user_data_dir();
    NetManager net_mgr(root + "/leases.conf");
    std::string lease_err;
    (void)net_mgr.load_leases(lease_err);

    SleepInhibitor sleep_inhib;
    if (inhibit_sleep) {
        const auto sres = sleep_inhib.acquire();
        std::cout << "  sleep inhibitor: " << sres.message << '\n';
    }

    ControlServer ctl(socket_path, cfg, root);
    WebServer web(cfg, root);
    DnsServer dns(bridge_ip, dns_port, bind_iface);
    dns.set_record("jimdroid.local", DnsServer::parse_ipv4_host(bridge_ip));
    DhcpServer dhcp(net_mgr, bridge_ip, dhcp_port, bind_iface);

    g_ctl = &ctl;
    g_web = &web;
    g_dns = &dns;
    g_dhcp = &dhcp;
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    std::thread web_thread;
    if (enable_web) {
        web_thread = std::thread([&web]() {
            std::string err;
            if (!web.serve(err)) {
                std::cerr << "WebUI stopped: " << err << '\n';
            }
        });
    }

    std::thread dns_thread;
    if (dns_port != 0) {
        dns_thread = std::thread([&dns]() {
            std::string err;
            if (!dns.serve(err)) {
                std::cerr << "DnsServer stopped: " << err << '\n';
            }
        });
    }

    std::thread dhcp_thread;
    if (dhcp_port != 0) {
        dhcp_thread = std::thread([&dhcp]() {
            std::string err;
            if (!dhcp.serve(err)) {
                std::cerr << "DhcpServer stopped: " << err << '\n';
            }
        });
    }

    std::string err;
    const bool ok = ctl.serve(err);

    web.stop();
    dns.stop();
    dhcp.stop();
    if (web_thread.joinable()) web_thread.join();
    if (dns_thread.joinable()) dns_thread.join();
    if (dhcp_thread.joinable()) dhcp_thread.join();
    (void)net_mgr.save_leases(lease_err);

    if (!ok) {
        std::cerr << "ControlServer error: " << err << '\n';
        return 1;
    }
    return 0;
}
