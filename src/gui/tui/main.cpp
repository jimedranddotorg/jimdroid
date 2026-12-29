#include "jimdroid/adb_bridge.hpp"
#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/doctor.hpp"
#include "jimdroid/hardware_bridges.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/image_provider.hpp"
#include "jimdroid/nested_container.hpp"

#include <iostream>
#include <string>
#include <string_view>
#include <termios.h>
#include <unistd.h>

namespace {

using namespace jimdroid;

struct TermiosGuard {
    termios saved{};
    bool active = false;

    void enable_raw() {
        if (!::isatty(STDIN_FILENO)) return;
        if (::tcgetattr(STDIN_FILENO, &saved) != 0) return;
        termios raw = saved;
        raw.c_lflag &= static_cast<tcflag_t>(~(ECHO | ICANON));
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        if (::tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0) {
            active = true;
        }
    }

    ~TermiosGuard() {
        if (active) {
            (void)::tcsetattr(STDIN_FILENO, TCSANOW, &saved);
        }
    }
};

void render_page(int page, const GlobalConfig& cfg, const std::string& root, bool use_ansi) {
    if (use_ansi) {
        std::cout << "\033[2J\033[H";
    }
    std::cout << "==============================================================\n"
              << "  Jimdroid TUI (" << JIMDROID_VERSION << ") — GPL-2.0-or-later\n"
              << "  [1] Status  [2] Doctor  [3] Instances  [4] Bridges  [5] Docker  [6] Nested  [q] Quit\n"
              << "==============================================================\n\n";

    switch (page) {
        case 1: {
            BinderAllocation alloc;
            const auto res = BinderAllocator::allocate("default", cfg.binder_mode, alloc);
            const auto host = HostProbe::run();
            std::cout << "Runtime Status\n"
                      << "  binder / minder : " << to_string(alloc.mode) << " (" << res.message << ")\n"
                      << "  init system     : " << host.init_system
                      << (host.is_systemd ? " (lxc / nspawn / compat)" : " (lxc / compat only)") << '\n'
                      << "  recommended     : " << host.recommended_backend
                      << ", gpu=" << host.recommended_gpu_mode << '\n'
                      << "  adb (container) : 127.0.0.1:" << cfg.adb_container_port << '\n'
                      << "  adb (compat)    : 127.0.0.1:" << cfg.adb_compat_port << '\n'
                      << "  webui           : http://" << cfg.web_bind << ':' << cfg.web_port << "\n\n"
                      << "Image Providers\n";
            for (const auto& p : ImageProviders::all()) {
                std::cout << "  - " << p.id << " [" << (p.has_live_ota ? "OTA live" : "local/future") << "]\n";
            }
            break;
        }
        case 2:
            std::cout << Doctor::format_text(Doctor::run(cfg));
            break;
        case 3: {
            const auto list = ConfigStore::list_instances(root);
            std::cout << "Instances (" << ConfigStore::instances_dir(root) << ")\n";
            if (list.empty()) {
                std::cout << "  (none configured — use `jimdroid instance create <id>` or WebUI)\n";
            } else {
                for (const auto& inst : list) {
                    std::cout << "  - " << inst.id
                              << "  backend=" << to_string(inst.backend)
                              << "  provider=" << inst.image_provider
                              << "  form=" << inst.form_factor
                              << " (" << inst.width << "x" << inst.height << ")"
                              << "  adb=" << inst.adb_port << '\n';
                }
            }
            break;
        }
        case 4: {
            ContainerInstance inst;
            inst.id = "default";
            inst.backend = cfg.default_backend;
            inst.wifi_bridging = (cfg.wifi_mode == "wlan-bridge");
            const auto plan = HardwareBridges::plan(HostProbe::run(), inst);
            std::cout << "Hardware Bridges\n";
            for (const auto& b : plan.bridges) {
                std::cout << "  [" << (b.available ? "ready" : "fallback") << "] "
                          << b.name << " (" << b.backend << ") — " << b.detail << '\n';
            }
            break;
        }
        case 5: {
            const auto docker = DockerCoexist::inspect(cfg.firewall, cfg.bridge_name);
            std::cout << "Docker + LXC Coexistence\n"
                      << "  docker detected : " << (docker.docker_detected ? "yes" : "no") << '\n'
                      << "  subnet conflict : " << (docker.subnet_conflict ? "YES" : "no") << '\n'
                      << "  firewall        : " << (docker.firewall == FirewallBackend::Nftables ? "nftables" : "iptables") << "\n\n"
                      << docker.nftables_ruleset;
            break;
        }
        case 6:
            std::cout << NestedContainer::format_text(NestedContainer::inspect());
            break;
        default:
            break;
    }
    std::cout << std::flush;
}

} // namespace

int main(int argc, char** argv) {
    GlobalConfig cfg;
    std::string err;
    (void)ConfigStore::load_global(ConfigStore::default_global_config_path(), cfg, err);
    const std::string root = ConfigStore::default_user_data_dir();

    bool snapshot = false;
    int initial_page = 1;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        if (a == "--snapshot" || a == "--once") {
            snapshot = true;
        } else if (a == "--page" && i + 1 < argc) {
            const std::string_view p = argv[++i];
            if (p.size() == 1 && p[0] >= '1' && p[0] <= '6') {
                initial_page = p[0] - '0';
            }
        } else if (a == "--help" || a == "-h") {
            std::cout << "Usage: jimdroid-tui [--snapshot] [--page 1..6]\n";
            return 0;
        }
    }

    if (snapshot || !::isatty(STDIN_FILENO)) {
        render_page(initial_page, cfg, root, false);
        return 0;
    }

    TermiosGuard guard;
    guard.enable_raw();

    int page = initial_page;
    for (;;) {
        render_page(page, cfg, root, true);
        char ch = 0;
        if (::read(STDIN_FILENO, &ch, 1) <= 0) break;
        if (ch == 'q' || ch == 'Q' || ch == 3) break;
        if (ch >= '1' && ch <= '6') {
            page = ch - '0';
        }
    }
    std::cout << "\033[2J\033[H";
    return 0;
}
