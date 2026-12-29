#include "jimdroid/docker_coexist.hpp"

#include <arpa/inet.h>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace jimdroid {

namespace {

std::string find_binary(std::initializer_list<const char*> candidates) {
    std::error_code ec;
    for (const char* p : candidates) {
        if (std::filesystem::exists(p, ec)) {
            return p;
        }
    }
    return {};
}

std::string read_small_file(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) return {};
    std::string line;
    std::getline(in, line);
    return line;
}

bool read_sysctl_bool(const std::string& path) {
    const std::string v = read_small_file(path);
    return !v.empty() && v[0] == '1';
}

bool detect_port53_listener() {
    for (const char* p : {"/proc/net/udp", "/proc/net/tcp"}) {
        std::ifstream in(p);
        if (!in.is_open()) continue;
        std::string line;
        std::getline(in, line); // header
        while (std::getline(in, line)) {
            // Look for ":0035 " (hex port 53) in local_address column
            if (line.find(":0035 ") != std::string::npos) {
                return true;
            }
        }
    }
    return false;
}

std::uint32_t read_iface_mtu(const std::string& iface) {
    const std::string v = read_small_file("/sys/class/net/" + iface + "/mtu");
    if (v.empty()) return 1500;
    try {
        const auto m = static_cast<std::uint32_t>(std::stoul(v));
        return (m >= 576 && m <= 9000) ? m : 1500;
    } catch (...) {
        return 1500;
    }
}

std::vector<std::string> detect_docker_bridges() {
    namespace fs = std::filesystem;
    std::vector<std::string> out;
    std::error_code ec;
    if (!fs::is_directory("/sys/class/net", ec)) return out;
    for (const auto& e : fs::directory_iterator("/sys/class/net", ec)) {
        const std::string n = e.path().filename().string();
        if (n == "docker0" || n.rfind("br-", 0) == 0) {
            out.push_back(n);
        }
    }
    return out;
}

} // namespace

bool DockerCoexist::parse_cidr(const std::string& cidr,
                               std::uint32_t& network_out,
                               std::uint32_t& mask_out) noexcept {
    const auto slash = cidr.find('/');
    const std::string ip_str = (slash == std::string::npos) ? cidr : cidr.substr(0, slash);
    int prefix = 32;
    if (slash != std::string::npos) {
        try {
            prefix = std::stoi(cidr.substr(slash + 1));
        } catch (...) {
            return false;
        }
    }
    if (prefix < 0 || prefix > 32) return false;
    struct in_addr addr {};
    if (::inet_pton(AF_INET, ip_str.c_str(), &addr) != 1) return false;
    mask_out = (prefix == 0) ? 0U : (~0U << (32 - prefix));
    network_out = ntohl(addr.s_addr) & mask_out;
    return true;
}

bool DockerCoexist::subnets_overlap(const std::string& a_cidr, const std::string& b_cidr) noexcept {
    std::uint32_t na = 0, ma = 0, nb = 0, mb = 0;
    if (!parse_cidr(a_cidr, na, ma) || !parse_cidr(b_cidr, nb, mb)) return false;
    const std::uint32_t common = ma & mb;
    return (na & common) == (nb & common);
}

std::string DockerCoexist::build_nftables_ruleset(const std::string& bridge_name,
                                                  const std::string& bridge_subnet,
                                                  bool docker_present) {
    std::ostringstream o;
    o << "table inet jimdroid {\n"
      << "    chain input {\n"
      << "        type filter hook input priority filter; policy accept;\n"
      << "        iifname \"" << bridge_name << "\" udp dport { 53, 67 } accept\n"
      << "        iifname \"" << bridge_name << "\" tcp dport 53 accept\n"
      << "    }\n"
      << "    chain forward {\n"
      << "        type filter hook forward priority filter - 5; policy accept;\n"
      << "        iifname \"" << bridge_name << "\" accept\n"
      << "        oifname \"" << bridge_name << "\" ct state established,related accept\n"
      << "    }\n"
      << "    chain postrouting {\n"
      << "        type nat hook postrouting priority srcnat; policy accept;\n"
      << "        ip saddr " << bridge_subnet << " oifname != \"" << bridge_name << "\" masquerade\n"
      << "    }\n"
      << "}\n";
    if (docker_present) {
        o << "# Docker coexistence (idempotent DOCKER-USER rules when Docker uses iptables-nft):\n"
          << "#   nft insert rule ip filter DOCKER-USER iifname \"" << bridge_name << "\" accept\n"
          << "#   nft insert rule ip filter DOCKER-USER oifname \"" << bridge_name << "\" ct state established,related accept\n"
          << "#   nft insert rule ip filter DOCKER-USER iifname \"" << bridge_name << "\" oifname \"" << bridge_name << "\" accept\n";
    }
    return o.str();
}

std::vector<std::string> DockerCoexist::build_iptables_commands(const std::string& bridge_name,
                                                                const std::string& bridge_subnet,
                                                                bool docker_present) {
    std::vector<std::string> cmds = {
        "iptables -C INPUT -i " + bridge_name + " -p udp --dport 67 -j ACCEPT 2>/dev/null || iptables -I INPUT 1 -i " + bridge_name + " -p udp --dport 67 -j ACCEPT",
        "iptables -C INPUT -i " + bridge_name + " -p udp --dport 53 -j ACCEPT 2>/dev/null || iptables -I INPUT 1 -i " + bridge_name + " -p udp --dport 53 -j ACCEPT",
        "iptables -C INPUT -i " + bridge_name + " -p tcp --dport 53 -j ACCEPT 2>/dev/null || iptables -I INPUT 1 -i " + bridge_name + " -p tcp --dport 53 -j ACCEPT",
        "iptables -C FORWARD -i " + bridge_name + " -j ACCEPT 2>/dev/null || iptables -I FORWARD 1 -i " + bridge_name + " -j ACCEPT",
        "iptables -C FORWARD -o " + bridge_name + " -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT 2>/dev/null || iptables -I FORWARD 1 -o " + bridge_name + " -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT",
        "iptables -t nat -C POSTROUTING -s " + bridge_subnet + " ! -o " + bridge_name + " -j MASQUERADE 2>/dev/null || iptables -t nat -I POSTROUTING 1 -s " + bridge_subnet + " ! -o " + bridge_name + " -j MASQUERADE",
    };
    if (docker_present) {
        cmds.push_back("iptables -C DOCKER-USER -i " + bridge_name + " -j ACCEPT 2>/dev/null || iptables -I DOCKER-USER 1 -i " + bridge_name + " -j ACCEPT");
        cmds.push_back("iptables -C DOCKER-USER -o " + bridge_name + " -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT 2>/dev/null || iptables -I DOCKER-USER 1 -o " + bridge_name + " -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT");
    }
    return cmds;
}

std::vector<std::string> DockerCoexist::build_teardown_commands(const std::string& bridge_name,
                                                                const std::string& bridge_subnet,
                                                                bool docker_present) {
    std::vector<std::string> cmds = {
        "nft delete table inet jimdroid 2>/dev/null || true",
        "iptables -D INPUT -i " + bridge_name + " -p udp --dport 67 -j ACCEPT 2>/dev/null || true",
        "iptables -D INPUT -i " + bridge_name + " -p udp --dport 53 -j ACCEPT 2>/dev/null || true",
        "iptables -D INPUT -i " + bridge_name + " -p tcp --dport 53 -j ACCEPT 2>/dev/null || true",
        "iptables -D FORWARD -i " + bridge_name + " -j ACCEPT 2>/dev/null || true",
        "iptables -D FORWARD -o " + bridge_name + " -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT 2>/dev/null || true",
        "iptables -t nat -D POSTROUTING -s " + bridge_subnet + " ! -o " + bridge_name + " -j MASQUERADE 2>/dev/null || true",
    };
    if (docker_present) {
        cmds.push_back("iptables -D DOCKER-USER -i " + bridge_name + " -j ACCEPT 2>/dev/null || true");
        cmds.push_back("iptables -D DOCKER-USER -o " + bridge_name + " -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT 2>/dev/null || true");
    }
    return cmds;
}

std::string DockerCoexist::build_lxc_coexist_snippet(const std::string& bridge_name,
                                                     std::uint32_t mtu,
                                                     bool cgroup_v2,
                                                     bool br_netfilter_active) {
    std::ostringstream o;
    o << "# Jimdroid LXC + Docker coexistence patch snippet\n"
      << "lxc.net.0.link = " << bridge_name << '\n'
      << "lxc.net.0.mtu = " << mtu << '\n';
    if (cgroup_v2) {
        o << "lxc.cgroup2.devices.allow = a\n"
          << "# Isolate under /sys/fs/cgroup/jimdroid.slice (separate from docker.service)\n";
    }
    if (br_netfilter_active) {
        o << "# br_netfilter active: keep DOCKER-USER allow rules loaded for " << bridge_name << '\n';
    }
    o << "lxc.apparmor.profile = unconfined\n"
      << "lxc.mount.auto = proc:mixed sys:ro cgroup:mixed\n";
    return o.str();
}

DockerCoexistReport DockerCoexist::inspect(FirewallBackend preferred,
                                           const std::string& bridge_name,
                                           const std::string& bridge_subnet) {
    namespace fs = std::filesystem;
    std::error_code ec;

    DockerCoexistReport report;
    report.docker_detected = fs::exists("/var/run/docker.sock", ec) || fs::exists("/run/docker.sock", ec);
    report.cgroup_v2 = fs::exists("/sys/fs/cgroup/cgroup.controllers", ec);
    report.br_netfilter_loaded = fs::exists("/proc/sys/net/bridge/bridge-nf-call-iptables", ec);
    report.bridge_nf_call_iptables = report.br_netfilter_loaded &&
                                     read_sysctl_bool("/proc/sys/net/bridge/bridge-nf-call-iptables");
    report.ip_forward_enabled = read_sysctl_bool("/proc/sys/net/ipv4/ip_forward");
    report.dns_port53_busy = detect_port53_listener();
    report.docker_bridges = detect_docker_bridges();
    report.subnet_conflict = subnets_overlap(bridge_subnet, "172.17.0.0/16");
    report.recommended_mtu = report.docker_bridges.empty() ? 1500 : read_iface_mtu(report.docker_bridges.front());

    report.nft_path = find_binary({"/usr/bin/nft", "/usr/sbin/nft", "/sbin/nft", "/bin/nft"});
    report.iptables_path = find_binary({"/usr/bin/iptables", "/usr/sbin/iptables", "/sbin/iptables", "/bin/iptables"});

    if (preferred != FirewallBackend::Auto) {
        report.firewall = preferred;
    } else if (!report.nft_path.empty()) {
        report.firewall = FirewallBackend::Nftables;
    } else {
        report.firewall = FirewallBackend::Iptables;
    }

    if (report.docker_detected) {
        report.findings.push_back("Docker daemon detected; idempotent DOCKER-USER rules required.");
        report.recommended_rules.push_back("Allow " + bridge_name + " <-> external traffic in DOCKER-USER / nftables forward hook.");
    }
    if (report.cgroup_v2) {
        report.findings.push_back("cgroup v2 unified hierarchy active; isolate container cgroups under /" + report.cgroup_isolation_slice + ".");
    }
    if (report.bridge_nf_call_iptables) {
        report.findings.push_back("br_netfilter bridge-nf-call-iptables=1; bridge packets traverse iptables/DOCKER-USER.");
    }
    if (!report.ip_forward_enabled) {
        report.findings.push_back("net.ipv4.ip_forward=0; enable IP forwarding for container internet access.");
    }
    if (report.dns_port53_busy) {
        report.findings.push_back("Port 53 already in use on host; bind Jimdroid DnsServer strictly to " + bridge_name + " (SO_BINDTODEVICE).");
    }
    if (report.subnet_conflict) {
        report.findings.push_back("Configured subnet " + bridge_subnet + " overlaps Docker default 172.17.0.0/16!");
    }

    report.nftables_ruleset = build_nftables_ruleset(bridge_name, bridge_subnet, report.docker_detected);
    report.iptables_commands = build_iptables_commands(bridge_name, bridge_subnet, report.docker_detected);
    report.teardown_commands = build_teardown_commands(bridge_name, bridge_subnet, report.docker_detected);
    report.lxc_coexist_snippet = build_lxc_coexist_snippet(
        bridge_name, report.recommended_mtu, report.cgroup_v2, report.bridge_nf_call_iptables);

    return report;
}

} // namespace jimdroid
