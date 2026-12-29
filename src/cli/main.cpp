#include "jimdroid/adb_bridge.hpp"
#include "jimdroid/apk_inspector.hpp"
#include "jimdroid/backend_registry.hpp"
#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/binder_client.hpp"
#include "jimdroid/bionic_shim.hpp"
#include "jimdroid/boot_coordinator.hpp"
#include "jimdroid/clipboard_bridge.hpp"
#include "jimdroid/compat_prefix.hpp"
#include "jimdroid/compat_runner.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/control_server.hpp"
#include "jimdroid/dbus_compat.hpp"
#include "jimdroid/desktop_entry.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/doctor.hpp"
#include "jimdroid/elf_scanner.hpp"
#include "jimdroid/extras_manager.hpp"
#include "jimdroid/hardware_bridges.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/host_services.hpp"
#include "jimdroid/image_provider.hpp"
#include "jimdroid/image_store.hpp"
#include "jimdroid/init_services.hpp"
#include "jimdroid/nested_container.hpp"
#include "jimdroid/net_manager.hpp"
#include "jimdroid/notification_bridge.hpp"
#include "jimdroid/nvidia_support.hpp"
#include "jimdroid/props_gen.hpp"
#include "jimdroid/rootfs_mount.hpp"
#include "jimdroid/session_manager.hpp"
#include "jimdroid/snapshot_manager.hpp"
#include "jimdroid/upgrader.hpp"
#include "jimdroid/wifi_bridge.hpp"
#include "jimdroid/window_policy.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

namespace {

std::string_view fw_name(jimdroid::FirewallBackend fw) {
    switch (fw) {
        case jimdroid::FirewallBackend::Nftables: return "nftables";
        case jimdroid::FirewallBackend::Iptables: return "iptables";
        case jimdroid::FirewallBackend::Auto: return "auto";
    }
    return "unknown";
}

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

void print_usage() {
    std::cout << "Usage: jimdroid <command> [args]\n"
              << "\nCommands:\n"
              << "  status                                         Show live binder, Minder, Docker, & ADB status\n"
              << "  doctor [--json]                                Run full system readiness & Docker/GPU checks\n"
              << "  bugreport                                      Emit diagnostic bundle for issue reports\n"
              << "  services                                       List Waydroid/lapis host binder services\n"
              << "  extras [libndk|libhoudini]                     List ARM translation extras & props\n"
              << "  upgrade --plan [--from <ver>] [--offline]      Print Waydroid/Jimdroid upgrade plan\n"
              << "  gen-dbus-compat [out_dir]                      Write D-Bus & Polkit compatibility files\n"
              << "  version                                        Show rolling release version (yymmdd-<hash>)\n"
              << "  probe [--json]                                 Probe init, GPU/NVIDIA/VM, cameras, WLAN, audio\n"
              << "  bridges [--json]                               Show Camera/Wi-Fi/BT/Mic/GPS/Sensor bridges\n"
              << "  net plan                                       Print jimdroid0 bridge setup/teardown plan\n"
              << "  providers                                      List unified image providers & verified OTA status\n"
              << "  docker-rules [--iptables|--teardown|--lxc-snippet]  Print Docker/LXC coexistence rules\n"
              << "  binder-ping [device_path]                      Open binder/minder & ping servicemanager\n"
              << "  verify-image <system.img> <vendor.img>         Compute SHA-256 & verify local image bundle\n"
              << "  gen-init-services [out_dir]                    Write systemd/OpenRC/runit/s6/dinit templates\n"
              << "  instance list                                  List configured instances\n"
              << "  instance create <id> [--backend lxc|nspawn|compat] [--provider <p>] [--form-factor <f>]\n"
              << "  instance rm <id>                               Remove an instance config\n"
              << "  instance lxc-config <id>                       Print generated LXC config for instance\n"
              << "  instance props <id>                            Print generated Android properties for instance\n"
              << "  compat <init|status|shim|plan> [id|file.apk] [--flavor FOSS|MICROG|GAPPS]\n"
              << "  boot-plan <id> <system.img> <vendor.img> [--json]  Full coordinated container boot plan\n"
              << "  snapshot <create|restore|list|rm|clone> ...    OverlayFS snapshot & clone manager\n"
              << "  wifi-plan <netns_pid> [wlan] [--mandatory]     Wi-Fi / mac80211_hwsim namespace plan\n"
              << "  nested-check [--json]                          Check nested container readiness (binder/minder)\n"
              << "  nvidia [--json] [--mode <m>] [--native-gl] [--refresh <hz>]\n"
              << "                                                 Inspect NVIDIA mode (prolapse/glibc-shim/venus)\n"
              << "  clipboard <get|set> [text]                     Host Wayland/X11 clipboard bridge\n"
              << "  notify <summary> <body>                        Send desktop notification via D-Bus\n"
              << "  session <start|stop> | prop <get|set> | show-full-ui  Waydroid-compatible aliases\n"
              << "  container <start|stop|freeze|unfreeze|status> [id]  Waydroid-compatible container verbs\n"
              << "  ctl <socket_path> <command...>                 Send command to running jimdroidd over AF_UNIX\n"
              << "  init --provider <waydroid|lapis|droidloom|jimdroid|local-custom>\n"
              << "  mount-plan <id> <system.img> <vendor.img>      Print OverlayFS mount/umount plan\n"
              << "  apk inspect <file.apk>                         Inspect APK ZIP/DEX/ABI compatibility\n"
              << "  elf-scan <file.so|binary>                      Scan ELF32/ELF64 arch, libc & DT_NEEDED\n"
              << "  adb <list|connect|disconnect> [port]           Manage default ADB bridges (5505/5005)\n"
              << "  apk <install|run|list|rm> --mode <compat|container> [path]\n"
              << "  help                                           Show this help message\n";
}

} // namespace

int main(int argc, char** argv) {
    using namespace jimdroid;

    if (argc < 2) {
        print_usage();
        return 0;
    }

    const std::string_view cmd = argv[1];
    const std::string root = ConfigStore::default_user_data_dir();
    GlobalConfig gcfg;
    std::string cfg_err;
    (void)ConfigStore::load_global(ConfigStore::default_global_config_path(), gcfg, cfg_err);

    if (cmd == "help" || cmd == "--help" || cmd == "-h") {
        print_usage();
        return 0;
    }

    if (cmd == "version" || cmd == "--version" || cmd == "-V") {
        std::cout << "jimdroid " << JIMDROID_VERSION << " (GPL-2.0-or-later)\n";
        return 0;
    }

    if (cmd == "doctor") {
        const auto rep = Doctor::run(gcfg);
        if (argc >= 3 && std::string_view(argv[2]) == "--json") {
            std::cout << Doctor::to_json(rep) << '\n';
        } else {
            std::cout << Doctor::format_text(rep);
        }
        return rep.fail_count > 0 ? 1 : 0;
    }

    if (cmd == "services") {
        std::cout << "Host binder services (namespace=" << HostServices::kNamespace
                  << ", prop=" << HostServices::kPropFile << ")\n";
        for (const auto& s : HostServices::all_host_services()) {
            std::cout << "  - " << s.service_name << " -> " << s.interface_descriptor << '\n';
        }
        return 0;
    }

    if (cmd == "extras") {
        if (argc >= 3) {
            ExtraSpec spec;
            if (!ExtrasManager::find(argv[2], spec)) {
                std::cerr << "Unknown extra: " << argv[2] << '\n';
                return 1;
            }
            std::cout << spec.id << " — " << spec.description << "\n\n"
                      << ExtrasManager::format_props(spec);
            return 0;
        }
        std::cout << "Available ARM translation extras:\n";
        for (const auto& e : ExtrasManager::catalog()) {
            std::cout << "  - " << e.id << ": " << e.description
                      << " (" << e.sources.size() << " Android tiers)\n";
        }
        return 0;
    }

    if (cmd == "upgrade") {
        std::string from_ver = "1.6.3";
        bool offline = false;
        for (int i = 2; i < argc; ++i) {
            const std::string_view a = argv[i];
            if (a == "--from" && i + 1 < argc) from_ver = argv[++i];
            else if (a == "--offline") offline = true;
        }
        const auto plan = Upgrader::build_plan(from_ver, offline, false, false);
        std::cout << "Upgrade plan (from " << from_ver << "):\n";
        for (std::size_t i = 0; i < plan.steps.size(); ++i) {
            std::cout << "  " << (i + 1) << ". " << plan.steps[i] << '\n';
        }
        return 0;
    }

    if (cmd == "gen-dbus-compat") {
        const std::string out_dir = (argc >= 3) ? argv[2] : "packaging/dbus";
        const auto res = DbusCompat::write_compat_files(out_dir);
        std::cout << res.message << '\n';
        return res.ok ? 0 : 1;
    }

    if (cmd == "bugreport") {
        const auto doc = Doctor::run(gcfg);
        const auto host = HostProbe::run();
        const auto docker = DockerCoexist::inspect(gcfg.firewall, gcfg.bridge_name);
        ContainerInstance def_inst{.id = "default", .backend = gcfg.default_backend,
                                   .wifi_bridging = (gcfg.wifi_mode == "wlan-bridge")};
        const auto br = HardwareBridges::plan(host, def_inst);
        std::cout << "=== Jimdroid Bugreport (" << JIMDROID_VERSION << ") ===\n"
                  << Doctor::format_text(doc)
                  << "Host JSON: " << HostProbe::to_json(host) << '\n'
                  << "Bridges JSON: " << HardwareBridges::to_json(br) << '\n'
                  << "Docker detected: " << (docker.docker_detected ? "yes" : "no") << '\n'
                  << "=== End Bugreport ===\n";
        return 0;
    }

    if (cmd == "container") {
        const std::string_view sub = (argc >= 3) ? argv[2] : "status";
        const std::string id = (argc >= 4) ? argv[3] : "default";
        if (sub == "freeze") {
            const auto res = SessionManager::freeze_container(id, gcfg.default_backend);
            std::cout << res.message << '\n';
            return res.ok ? 0 : 1;
        }
        if (sub == "unfreeze") {
            const auto res = SessionManager::unfreeze_container(id, gcfg.default_backend);
            std::cout << res.message << '\n';
            return res.ok ? 0 : 1;
        }
        auto backend = BackendRegistry::create(gcfg.default_backend);
        if (!backend) {
            std::cerr << "No backend available\n";
            return 1;
        }
        InstanceConfig ic{.id = id, .data_dir = root, .image_provider = "waydroid",
                          .adb_port = gcfg.adb_container_port, .use_overlayfs = gcfg.overlayfs,
                          .wifi_bridging = (gcfg.wifi_mode == "wlan-bridge")};
        OpResult res;
        if (sub == "start") res = backend->start(ic);
        else if (sub == "stop") res = backend->stop(id);
        else if (sub == "prepare") res = backend->prepare(ic);
        else res = backend->status(id);
        std::cout << res.message << '\n';
        return res.ok ? 0 : 1;
    }

    if (cmd == "bridges") {
        ContainerInstance inst;
        inst.id = "default";
        inst.backend = gcfg.default_backend;
        inst.wifi_bridging = (gcfg.wifi_mode == "wlan-bridge");
        const auto plan = HardwareBridges::plan(HostProbe::run(), inst);
        if (argc >= 3 && std::string_view(argv[2]) == "--json") {
            std::cout << HardwareBridges::to_json(plan) << '\n';
            return 0;
        }
        std::cout << "Hardware bridges\n";
        for (const auto& b : plan.bridges) {
            std::cout << "  - " << b.name << " [" << (b.available ? "ready" : "fallback")
                      << "] backend=" << b.backend << " — " << b.detail << '\n';
        }
        return 0;
    }

    if (cmd == "net") {
        const auto plan = NetManager::build_bridge_plan(gcfg.bridge_name, gcfg.bridge_cidr);
        std::cout << "# bridge up (" << plan.bridge_name << ", " << plan.subnet_cidr << ")\n";
        for (const auto& c : plan.up_commands) {
            for (std::size_t i = 0; i < c.size(); ++i) std::cout << (i ? " " : "") << c[i];
            std::cout << '\n';
        }
        std::cout << "# bridge down\n";
        for (const auto& c : plan.down_commands) {
            for (std::size_t i = 0; i < c.size(); ++i) std::cout << (i ? " " : "") << c[i];
            std::cout << '\n';
        }
        return 0;
    }

    if (cmd == "probe") {
        const auto report = HostProbe::run();
        if (argc >= 3 && std::string_view(argv[2]) == "--json") {
            std::cout << HostProbe::to_json(report) << '\n';
            return 0;
        }
        std::cout << "Host probe\n"
                  << "  kernel         : " << report.kernel_release << " (" << report.arch << ")\n"
                  << "  init           : " << report.init_system << (report.is_systemd ? " (nspawn allowed)" : " (LXC/compat only)") << '\n'
                  << "  vm             : " << (report.is_vm ? ("yes (" + report.vm_vendor + ")") : "no") << '\n'
                  << "  nvidia         : " << (report.has_nvidia ? "yes" : "no") << '\n'
                  << "  gpu nodes      : " << report.gpus.size() << " (recommended: " << report.recommended_gpu_mode << ")\n"
                  << "  recommended    : " << report.recommended_backend << '\n'
                  << "  cameras        : " << report.cameras.size() << '\n'
                  << "  wlan           : " << report.wlan_ifaces.size() << '\n'
                  << "  bluetooth      : " << report.bt_adapters.size() << '\n'
                  << "  display        : wayland=" << (report.has_wayland ? "yes" : "no")
                  << " x11=" << (report.has_x11 ? "yes" : "no") << '\n'
                  << "  audio          : pipewire=" << (report.has_pipewire ? "yes" : "no")
                  << " pulseaudio=" << (report.has_pulseaudio ? "yes" : "no") << '\n'
                  << "  adb tool       : " << (report.has_adb ? "yes" : "no") << '\n';
        return 0;
    }

    if (cmd == "providers") {
        std::cout << "Jimdroid image providers:\n";
        for (const auto& p : ImageProviders::all()) {
            std::cout << "  - " << p.id << " [" << (p.has_live_ota ? "OTA live" : "local/future") << "] "
                      << p.notes << '\n';
        }
        return 0;
    }

    if (cmd == "docker-rules") {
        const std::string_view mode = (argc >= 3) ? argv[2] : "";
        const auto docker = DockerCoexist::inspect(gcfg.firewall, gcfg.bridge_name);
        if (mode == "--iptables") {
            for (const auto& c : docker.iptables_commands) std::cout << c << '\n';
        } else if (mode == "--teardown") {
            for (const auto& c : docker.teardown_commands) std::cout << c << '\n';
        } else if (mode == "--lxc-snippet") {
            std::cout << docker.lxc_coexist_snippet;
        } else {
            for (const auto& f : docker.findings) std::cout << "# finding: " << f << '\n';
            std::cout << docker.nftables_ruleset;
        }
        return 0;
    }

    if (cmd == "binder-ping") {
        const std::string dev = (argc >= 3) ? argv[2] : "/dev/minder";
        BinderClient client(dev);
        const auto open_res = client.open();
        std::cout << "open: " << (open_res.ok ? "ok" : "fail") << " — " << open_res.message << '\n';
        if (!open_res.ok) return 1;
        const auto ping_res = client.ping_service_manager();
        std::cout << "ping: " << (ping_res.ok ? "ok" : "no servicemanager") << " — " << ping_res.message << '\n';
        return 0;
    }

    if (cmd == "verify-image") {
        if (argc < 4) {
            std::cerr << "Usage: jimdroid verify-image <system.img> <vendor.img>\n";
            return 1;
        }
        std::string sys_hash, ven_hash, err;
        if (!Sha256::hash_file(argv[2], sys_hash, err)) {
            std::cerr << "Error: " << err << '\n';
            return 1;
        }
        if (!Sha256::hash_file(argv[3], ven_hash, err)) {
            std::cerr << "Error: " << err << '\n';
            return 1;
        }
        std::cout << "system.img sha256: " << sys_hash << '\n'
                  << "vendor.img sha256: " << ven_hash << '\n';
        return 0;
    }

    if (cmd == "gen-init-services") {
        const std::string out_dir = (argc >= 3) ? argv[2] : "packaging";
        const auto res = InitServices::write_all(out_dir);
        std::cout << res.message << '\n';
        return res.ok ? 0 : 1;
    }

    if (cmd == "instance") {
        if (argc < 3) {
            std::cerr << "Missing instance subcommand (list|create|rm|lxc-config)\n";
            return 1;
        }
        const std::string_view sub = argv[2];
        if (sub == "list") {
            const auto list = ConfigStore::list_instances(root);
            if (list.empty()) {
                std::cout << "No instances configured under " << ConfigStore::instances_dir(root) << '\n';
                return 0;
            }
            for (const auto& inst : list) {
                std::cout << inst.id << "  backend=" << to_string(inst.backend)
                          << " provider=" << inst.image_provider
                          << " form=" << inst.form_factor
                          << " (" << inst.width << "x" << inst.height << ")"
                          << " adb=" << inst.adb_port << '\n';
            }
            return 0;
        }
        if (sub == "create" && argc >= 4) {
            ContainerInstance inst;
            inst.id = argv[3];
            inst.adb_port = gcfg.adb_container_port;
            inst.use_overlayfs = gcfg.overlayfs;
            for (int i = 4; i < argc; ++i) {
                const std::string_view a = argv[i];
                if (a == "--backend" && i + 1 < argc) {
                    const std::string_view b = argv[++i];
                    if (b == "nspawn") inst.backend = BackendKind::Nspawn;
                    else if (b == "compat") {
                        inst.backend = BackendKind::Compat;
                        inst.adb_port = gcfg.adb_compat_port;
                        inst.wifi_bridging = true;
                    } else inst.backend = BackendKind::Lxc;
                } else if (a == "--provider" && i + 1 < argc) {
                    inst.image_provider = argv[++i];
                } else if (a == "--form-factor" && i + 1 < argc) {
                    inst.form_factor = argv[++i];
                    if (inst.form_factor == "wear") {
                        inst.width = 600;
                        inst.height = 600;
                    } else if (inst.form_factor == "xr") {
                        inst.width = 1280;
                        inst.height = 720;
                    }
                }
            }
            std::string err;
            if (!ConfigStore::save_instance(root, inst, err)) {
                std::cerr << "Error: " << err << '\n';
                return 1;
            }
            std::cout << "Created instance '" << inst.id << "' (" << to_string(inst.backend)
                      << ", " << inst.width << "x" << inst.height << ", adb=" << inst.adb_port << ")\n";
            return 0;
        }
        if (sub == "rm" && argc >= 4) {
            std::string err;
            if (!ConfigStore::remove_instance(root, argv[3], err)) {
                std::cerr << "Error: " << err << '\n';
                return 1;
            }
            std::cout << "Removed instance '" << argv[3] << "'\n";
            return 0;
        }
        if (sub == "lxc-config" && argc >= 4) {
            ContainerInstance inst;
            std::string err;
            if (!ConfigStore::load_instance(root, argv[3], inst, err)) {
                std::cerr << "Error: " << err << '\n';
                return 1;
            }
            const auto nodes = BinderDetector::make_container_nodes(inst.id);
            std::cout << ConfigStore::to_lxc_config(gcfg, inst, nodes);
            return 0;
        }
        if (sub == "props" && argc >= 4) {
            ContainerInstance inst;
            std::string err;
            if (!ConfigStore::load_instance(root, argv[3], inst, err)) {
                std::cerr << "Error: " << err << '\n';
                return 1;
            }
            const bool ashmem = std::filesystem::exists("/dev/ashmem");
            const auto props = PropsGenerator::generate(gcfg, inst, HostProbe::run(), ashmem);
            std::cout << PropsGenerator::format(props);
            return 0;
        }
        std::cerr << "Invalid instance command\n";
        return 1;
    }

    if (cmd == "nested-check") {
        const auto rep = NestedContainer::inspect();
        if (argc >= 3 && std::string_view(argv[2]) == "--json") {
            std::cout << NestedContainer::to_json(rep) << '\n';
        } else {
            std::cout << NestedContainer::format_text(rep);
        }
        return rep.nested_ready ? 0 : 1;
    }

    if (cmd == "nvidia") {
        std::string mode = gcfg.nvidia_mode;
        bool native_gl = gcfg.nvidia_native_gl;
        bool want_json = false;
        double refresh_hz = static_cast<double>(gcfg.refresh_rate_hz);
        for (int i = 2; i < argc; ++i) {
            const std::string_view a = argv[i];
            if (a == "--json") want_json = true;
            else if (a == "--native-gl") native_gl = true;
            else if (a == "--mode" && i + 1 < argc) mode = argv[++i];
            else if (a == "--refresh" && i + 1 < argc) {
                std::uint16_t hz = 0;
                if (!parse_port_arg(argv[++i], hz)) {
                    std::cerr << "Invalid --refresh value\n";
                    return 1;
                }
                refresh_hz = static_cast<double>(hz);
            }
        }
        const auto st = NvidiaSupport::inspect(HostProbe::run(), mode, native_gl);
        if (want_json) {
            std::cout << NvidiaSupport::to_json(st) << '\n';
        } else {
            std::cout << NvidiaSupport::format_text(st);
            const auto props = NvidiaSupport::mode_properties(st.selected_mode, st.native_gl, refresh_hz);
            if (!props.empty()) {
                std::cout << "  Properties:\n";
                for (const auto& [k, v] : props) {
                    std::cout << "    " << k << '=' << v << '\n';
                }
            }
        }
        return 0;
    }

    if (cmd == "wifi-plan") {
        if (argc < 3) {
            std::cerr << "Usage: jimdroid wifi-plan <netns_pid> [wlan] [--mandatory]\n";
            return 1;
        }
        std::string wlan;
        bool mandatory = false;
        for (int i = 3; i < argc; ++i) {
            const std::string_view a = argv[i];
            if (a == "--mandatory") mandatory = true;
            else wlan = std::string(a);
        }
        const auto wp = WifiBridge::build_plan(argv[2], wlan, mandatory);
        std::cout << "Wi-Fi plan: mode=" << wp.mode << " iface/phy=" << wp.iface_or_phy
                  << " hwsim=" << (wp.hwsim_available ? "yes" : "no")
                  << " iw=" << (wp.iw_available ? "yes" : "no") << '\n'
                  << "  " << wp.notes << '\n';
        for (const auto& c : wp.setup_commands) {
            std::cout << "  setup: ";
            for (std::size_t i = 0; i < c.size(); ++i) std::cout << (i ? " " : "") << c[i];
            std::cout << '\n';
        }
        return 0;
    }

    if (cmd == "snapshot") {
        if (argc < 4) {
            std::cerr << "Usage: jimdroid snapshot <create|restore|list|rm|clone> <instance> [name|dst]\n";
            return 1;
        }
        const std::string_view sub = argv[2];
        const std::string inst = argv[3];
        if (sub == "list") {
            const auto list = SnapshotManager::list(root, inst);
            if (list.empty()) {
                std::cout << "No snapshots for '" << inst << "'.\n";
                return 0;
            }
            for (const auto& s : list) {
                std::cout << s.name << " (" << s.file_count << " files)\n";
            }
            return 0;
        }
        if (argc < 5) {
            std::cerr << "Missing snapshot name or clone destination.\n";
            return 1;
        }
        OpResult res;
        if (sub == "create") res = SnapshotManager::create(root, inst, argv[4]);
        else if (sub == "restore") res = SnapshotManager::restore(root, inst, argv[4]);
        else if (sub == "rm") res = SnapshotManager::remove(root, inst, argv[4]);
        else if (sub == "clone") res = SnapshotManager::clone_instance(root, inst, argv[4]);
        else { std::cerr << "Unknown snapshot subcommand: " << sub << '\n'; return 1; }
        std::cout << res.message << '\n';
        return res.ok ? 0 : 1;
    }

    if (cmd == "session") {
        const std::string_view sub = (argc >= 3) ? argv[2] : "start";
        ContainerInstance inst{.id = "default", .backend = gcfg.default_backend,
                               .adb_port = gcfg.adb_container_port};
        const auto sp = SessionManager::build_plan(gcfg, inst);
        std::cout << "session " << sub << ": instance=" << sp.instance_id
                  << " adb=" << sp.adb_port
                  << " binder=" << sp.binder_device << '\n';
        return 0;
    }

    if (cmd == "prop") {
        const std::string_view sub = (argc >= 3) ? argv[2] : "get";
        ContainerInstance inst{.id = "default", .backend = gcfg.default_backend,
                               .adb_port = gcfg.adb_container_port};
        const auto props = PropsGenerator::generate(gcfg, inst, HostProbe::run(),
                                                    std::filesystem::exists("/dev/ashmem"));
        if (sub == "get" && argc >= 4) {
            const std::string v = PropsGenerator::lookup(props, argv[3]);
            if (!v.empty()) std::cout << v << '\n';
            return 0;
        }
        std::cout << PropsGenerator::format(props);
        return 0;
    }

    if (cmd == "show-full-ui") {
        std::cout << "show-full-ui: target app_id=" << HostServices::kFullUiAppId
                  << " (connect via Wayland session or WebUI at http://"
                  << gcfg.web_bind << ":" << gcfg.web_port << ")\n";
        return 0;
    }

    if (cmd == "boot-plan") {
        if (argc < 5) {
            std::cerr << "Usage: jimdroid boot-plan <id> <system.img> <vendor.img> [--json]\n";
            return 1;
        }
        ContainerInstance inst;
        std::string err;
        if (!ConfigStore::load_instance(root, argv[2], inst, err)) {
            inst.id = argv[2];
            inst.backend = gcfg.default_backend;
            inst.adb_port = gcfg.adb_container_port;
            inst.use_overlayfs = gcfg.overlayfs;
        }
        const auto plan = BootCoordinator::build_plan(gcfg, inst, argv[3], argv[4], HostProbe::run());
        if (argc >= 6 && std::string_view(argv[5]) == "--json") {
            std::cout << BootCoordinator::to_json(plan) << '\n';
        } else {
            std::cout << BootCoordinator::format_summary(plan);
        }
        return 0;
    }

    if (cmd == "clipboard") {
        if (argc < 3) {
            std::cout << "clipboard backend: " << ClipboardBridge::backend_name(ClipboardBridge::detect_backend()) << '\n';
            return 0;
        }
        const std::string_view sub = argv[2];
        if (sub == "get") {
            std::string text;
            const auto res = ClipboardBridge::get_text(text);
            if (!res.ok) { std::cerr << res.message << '\n'; return 1; }
            std::cout << text << '\n';
            return 0;
        }
        if (sub == "set" && argc >= 4) {
            const auto res = ClipboardBridge::set_text(argv[3]);
            std::cout << res.message << '\n';
            return res.ok ? 0 : 1;
        }
        std::cerr << "Usage: jimdroid clipboard <get|set> [text]\n";
        return 1;
    }

    if (cmd == "notify") {
        if (argc < 4) {
            std::cerr << "Usage: jimdroid notify <summary> <body>\n";
            return 1;
        }
        const auto res = NotificationBridge::send_notification("Jimdroid", argv[2], argv[3]);
        std::cout << res.message << '\n';
        return res.ok ? 0 : 1;
    }

    if (cmd == "compat") {
        const std::string_view sub = (argc >= 3) ? argv[2] : "status";
        if (sub == "plan" && argc >= 4) {
            std::string inst_id = "default";
            for (int i = 4; i < argc; ++i) {
                if (std::string_view(argv[i]) == "--instance" && i + 1 < argc) {
                    inst_id = argv[++i];
                }
            }
            const auto plan = CompatRunner::build_plan(
                argv[3], root + "/compat-prefix/" + inst_id, "x86_64", gcfg.adb_compat_port);
            if (!plan.valid) {
                std::cerr << "Invalid APK: " << plan.error << '\n';
                return 1;
            }
            std::cout << "Compat launch plan for '" << plan.package_id << "'\n"
                      << "  prefix     : " << plan.prefix_root << '\n'
                      << "  translator : " << CompatPrefix::to_string(plan.translator) << '\n'
                      << "  dex runtime: " << plan.dex_runtime << '\n'
                      << "  display    : " << plan.display_backend << '\n'
                      << "  adb port   : " << plan.adb_port << '\n';
            for (const auto& w : plan.warnings) std::cout << "  warning    : " << w << '\n';
            return 0;
        }
        std::string id = "default";
        CompatFlavor flavor = CompatFlavor::Foss;
        for (int i = 3; i < argc; ++i) {
            const std::string_view a = argv[i];
            if (a == "--flavor" && i + 1 < argc) {
                const std::string_view f = argv[++i];
                if (f == "MICROG" || f == "microg") flavor = CompatFlavor::MicroG;
                else if (f == "GAPPS" || f == "gapps") flavor = CompatFlavor::GApps;
                else flavor = CompatFlavor::Foss;
            } else if (a.rfind("--", 0) != 0) {
                id = std::string(a);
            }
        }
        CompatPrefix prefix(root + "/compat-prefix/" + id);
        if (sub == "shim") {
            const auto tbl = BionicShim::table();
            std::cout << "Bionic-to-host shim table (" << BionicShim::implemented_count()
                      << "/" << tbl.size() << " direct/implemented)\n";
            for (const auto& e : tbl) {
                std::cout << "  [" << (e.implemented ? "ok" : "todo") << "] "
                          << e.category << ": " << e.bionic_name << " -> " << e.host_target << '\n';
            }
            return 0;
        }
        if (sub == "init") {
            const auto res = prefix.ensure_layout(flavor);
            std::cout << res.message << '\n';
            return res.ok ? 0 : 1;
        }
        const auto info = prefix.inspect();
        std::cout << "compat prefix '" << id << "': "
                  << (info.initialized ? "initialized" : "not initialized")
                  << " (flavor=" << info.flavor << ", userland=" << info.userland
                  << ", apps=" << info.installed_apps.size() << ")\n";
        return 0;
    }

    if (cmd == "ctl") {
        if (argc < 4) {
            std::cerr << "Usage: jimdroid ctl <socket_path> <command...>\n";
            return 1;
        }
        std::string payload;
        for (int i = 3; i < argc; ++i) {
            if (i > 3) payload.push_back(' ');
            payload += argv[i];
        }
        std::string resp, err;
        if (!ControlServer::send_request(argv[2], payload, resp, err)) {
            std::cerr << "ctl error: " << err << '\n';
            return 1;
        }
        std::cout << resp << '\n';
        return 0;
    }

    if (cmd == "status") {
        BinderAllocation alloc;
        const auto alloc_res = BinderAllocator::allocate("default", gcfg.binder_mode, alloc);
        const auto docker = DockerCoexist::inspect(gcfg.firewall, gcfg.bridge_name);
        const auto lxc_adb = AdbBridge::default_for(BackendKind::Lxc, "default");
        const auto compat_adb = AdbBridge::default_for(BackendKind::Compat, "default");

        std::cout << "Jimdroid status\n"
                  << "  binder backend : " << to_string(alloc.mode) << " (" << alloc_res.message << ")\n"
                  << "  binder uapi    : " << (alloc.using_minder_uapi ? "minder_uapi.h" : "fallback")
                  << " (proto=" << alloc.protocol_version << ")\n"
                  << "  binder nodes   : " << alloc.nodes.binder << ", " << alloc.nodes.hwbinder << ", " << alloc.nodes.vndbinder << '\n'
                  << "  docker         : " << (docker.docker_detected ? "detected" : "not detected") << '\n'
                  << "  cgroup v2      : " << (docker.cgroup_v2 ? "yes" : "no") << '\n'
                  << "  br_netfilter   : " << (docker.br_netfilter_loaded ? "loaded" : "not loaded") << '\n'
                  << "  firewall       : " << fw_name(docker.firewall) << '\n'
                  << "  adb (container): " << lxc_adb.tcp_address() << '\n'
                  << "  adb (compat)   : " << compat_adb.tcp_address() << '\n';
        return 0;
    }

    if (cmd == "init") {
        std::string_view provider = "waydroid";
        for (int i = 2; i < argc; ++i) {
            if (std::string_view(argv[i]) == "--provider" && i + 1 < argc) {
                provider = argv[++i];
            }
        }
        ImageProviderInfo info;
        if (!ImageProviders::find(provider, info)) {
            std::cerr << "Unknown provider: " << provider << "\n";
            return 1;
        }
        std::string err;
        if (!ConfigStore::save_global(ConfigStore::default_global_config_path(), gcfg, err)) {
            std::cerr << "Warning: failed to write global config: " << err << '\n';
        }
        std::cout << "jimdroid init: provider='" << info.id << "' ("
                  << (info.has_live_ota ? info.system_ota : "local import / future OTA") << ")\n";
        return 0;
    }

    if (cmd == "mount-plan") {
        if (argc < 5) {
            std::cerr << "Usage: jimdroid mount-plan <id> <system.img> <vendor.img>\n";
            return 1;
        }
        const std::string cdir = ConfigStore::instances_dir(root) + "/" + argv[2];
        const auto plan = RootfsMount::build_plan(cdir, argv[3], argv[4], gcfg.overlayfs);
        std::cout << "# mount\n";
        for (const auto& m : plan.mount_commands) {
            for (std::size_t i = 0; i < m.size(); ++i) std::cout << (i ? " " : "") << m[i];
            std::cout << '\n';
        }
        std::cout << "# umount\n";
        for (const auto& u : plan.umount_commands) {
            for (std::size_t i = 0; i < u.size(); ++i) std::cout << (i ? " " : "") << u[i];
            std::cout << '\n';
        }
        return 0;
    }

    if (cmd == "elf-scan") {
        if (argc < 3) {
            std::cerr << "Usage: jimdroid elf-scan <file.so|binary>\n";
            return 1;
        }
        const auto rep = ElfScanner::scan_file(argv[2]);
        if (!rep.valid) {
            std::cerr << "ELF error: " << rep.error << '\n';
            return 1;
        }
        std::cout << "ELF report: " << argv[2] << '\n'
                  << "  class       : " << (rep.is_64bit ? "ELF64" : "ELF32") << '\n'
                  << "  arch        : " << rep.arch << '\n'
                  << "  libc        : " << rep.libc_kind << '\n'
                  << "  DT_NEEDED   : " << rep.needed.size() << '\n';
        for (const auto& n : rep.needed) {
            std::cout << "    - " << n << '\n';
        }
        return 0;
    }

    if (cmd == "adb") {
        if (argc < 3 || std::string_view(argv[2]) == "list") {
            const auto devs = AdbBridge::list_devices();
            if (devs.empty()) {
                std::cout << "No active ADB devices.\n";
                return 0;
            }
            for (const auto& d : devs) {
                std::cout << d.serial << '\t' << d.state << ' ' << d.details << '\n';
            }
            return 0;
        }
        const std::string_view sub = argv[2];
        AdbEndpoint ep = AdbBridge::default_for(BackendKind::Lxc, "default");
        if (argc >= 4 && !parse_port_arg(argv[3], ep.port)) {
            std::cerr << "Invalid ADB port: " << argv[3] << '\n';
            return 1;
        }
        const auto res = (sub == "disconnect") ? AdbBridge::disconnect(ep) : AdbBridge::connect(ep);
        std::cout << res.message;
        return res.ok ? 0 : 1;
    }

    if (cmd == "apk") {
        if (argc < 3) {
            std::cerr << "Usage: jimdroid apk <inspect|install|list|rm|run> [args]\n";
            return 1;
        }
        const std::string_view sub = argv[2];
        if (sub == "inspect" && argc >= 4) {
            const auto rep = ApkInspector::inspect_file(argv[3]);
            if (!rep.valid_zip) {
                std::cerr << "Invalid APK: " << rep.error << '\n';
                return 1;
            }
            const auto tr = CompatPrefix::select_translator(rep);
            std::cout << "APK report: " << argv[3] << '\n'
                      << "  manifest    : " << (rep.has_manifest ? "yes" : "no") << '\n'
                      << "  entries     : " << rep.entry_count << '\n'
                      << "  dex files   : " << rep.dex_count << '\n'
                      << "  native libs : " << rep.native_lib_count << '\n'
                      << "  abis        : ";
            for (std::size_t i = 0; i < rep.abis.size(); ++i) {
                std::cout << (i ? ", " : "") << rep.abis[i];
            }
            if (rep.abis.empty()) std::cout << "(none / pure dex)";
            std::cout << "\n  compat hint : " << rep.compat_hint
                      << "\n  translator  : " << CompatPrefix::to_string(tr) << '\n';
            return 0;
        }

        std::string mode = "compat";
        std::string instance_id = "default";
        std::string target;
        for (int i = 3; i < argc; ++i) {
            const std::string_view a = argv[i];
            if (a == "--mode" && i + 1 < argc) mode = argv[++i];
            else if (a == "--instance" && i + 1 < argc) instance_id = argv[++i];
            else if (a.rfind("--", 0) != 0) target = std::string(a);
        }

        if (sub == "list") {
            CompatPrefix prefix(root + "/compat-prefix/" + instance_id);
            const auto info = prefix.inspect();
            for (const auto& app : info.installed_apps) {
                std::cout << app << " (mode=" << mode << ", instance=" << instance_id << ")\n";
            }
            if (info.installed_apps.empty()) {
                std::cout << "No apps installed in compat prefix '" << instance_id << "'.\n";
            }
            return 0;
        }

        if (sub == "install" && !target.empty()) {
            const auto rep = ApkInspector::inspect_file(target);
            if (!rep.valid_zip || !rep.has_manifest) {
                std::cerr << "Invalid APK: " << (rep.error.empty() ? "missing AndroidManifest.xml" : rep.error) << '\n';
                return 1;
            }
            const std::string stem = DesktopEntryStore::sanitize_token(
                std::filesystem::path(target).stem().string());
            if (mode == "compat") {
                CompatPrefix prefix(root + "/compat-prefix/" + instance_id);
                if (!prefix.inspect().initialized) {
                    const auto init_res = prefix.ensure_layout(CompatFlavor::Foss);
                    if (!init_res.ok) { std::cerr << init_res.message << '\n'; return 1; }
                }
                const auto sb_res = prefix.ensure_app_sandbox(stem);
                if (!sb_res.ok) { std::cerr << sb_res.message << '\n'; return 1; }
                std::error_code ec;
                const std::string dst = prefix.root() + "/data/app/" + stem + "/base.apk";
                std::filesystem::copy_file(target, dst, std::filesystem::copy_options::overwrite_existing, ec);
                if (ec) {
                    std::cerr << "Failed to copy APK: " << ec.message() << '\n';
                    return 1;
                }
                AndroidAppEntry entry{.instance_id = instance_id, .package_name = stem,
                                      .label = stem, .icon_path = "", .mode = mode};
                (void)DesktopEntryStore::write_entry(DesktopEntryStore::default_apps_dir(), entry);
                const auto tr = CompatPrefix::select_translator(rep);
                std::cout << "Installed '" << stem << "' into compat prefix '" << instance_id
                          << "' (translator=" << CompatPrefix::to_string(tr) << ")\n";
                return 0;
            }
            std::cerr << "Container-mode install requires running container ADB at 127.0.0.1:"
                      << gcfg.adb_container_port << '\n';
            return 1;
        }

        if (sub == "rm" && !target.empty()) {
            const std::string pkg = DesktopEntryStore::sanitize_token(target);
            std::error_code ec;
            const std::string base = root + "/compat-prefix/" + instance_id;
            std::filesystem::remove_all(base + "/data/app/" + pkg, ec);
            std::filesystem::remove_all(base + "/data/data/" + pkg, ec);
            std::filesystem::remove_all(base + "/sdcard/Android/data/" + pkg, ec);
            (void)DesktopEntryStore::remove_entry(DesktopEntryStore::default_apps_dir(), instance_id, pkg);
            std::cout << "Removed '" << pkg << "' from compat prefix '" << instance_id << "'\n";
            return 0;
        }

        std::cerr << "Usage: jimdroid apk <inspect|install|list|rm> [path] [--mode compat|container] [--instance id]\n";
        return 1;
    }

    std::cerr << "Unknown command: " << cmd << "\n";
    print_usage();
    return 1;
}
