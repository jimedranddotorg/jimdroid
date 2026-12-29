#include "jimdroid/adb_bridge.hpp"
#include "jimdroid/adb_registrar.hpp"
#include "jimdroid/apk_inspector.hpp"
#include "jimdroid/audio_protocol.hpp"
#include "jimdroid/backend_registry.hpp"
#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/binder_client.hpp"
#include "jimdroid/binder_parcel.hpp"
#include "jimdroid/binder_server.hpp"
#include "jimdroid/bionic_runtime.hpp"
#include "jimdroid/bionic_shim.hpp"
#include "jimdroid/boot_coordinator.hpp"
#include "jimdroid/clipboard_bridge.hpp"
#include "jimdroid/compat_prefix.hpp"
#include "jimdroid/compat_runner.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/control_server.hpp"
#include "jimdroid/cpu_placement.hpp"
#include "jimdroid/dbus_compat.hpp"
#include "jimdroid/desktop_entry.hpp"
#include "jimdroid/device_protocol.hpp"
#include "jimdroid/dhcp_server.hpp"
#include "jimdroid/dns_server.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/doctor.hpp"
#include "jimdroid/elf_scanner.hpp"
#include "jimdroid/extras_manager.hpp"
#include "jimdroid/frame_timing.hpp"
#include "jimdroid/gamepad_input.hpp"
#include "jimdroid/hardware_bridges.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/host_service_dispatcher.hpp"
#include "jimdroid/host_services.hpp"
#include "jimdroid/hwc_layer.hpp"
#include "jimdroid/image_manifest.hpp"
#include "jimdroid/image_provider.hpp"
#include "jimdroid/image_store.hpp"
#include "jimdroid/init_services.hpp"
#include "jimdroid/nested_container.hpp"
#include "jimdroid/net_manager.hpp"
#include "jimdroid/net_proto.hpp"
#include "jimdroid/nvidia_support.hpp"
#include "jimdroid/ota_downloader.hpp"
#include "jimdroid/proc.hpp"
#include "jimdroid/props_gen.hpp"
#include "jimdroid/rate_limiter.hpp"
#include "jimdroid/rootfs_mount.hpp"
#include "jimdroid/seccomp_filter.hpp"
#include "jimdroid/service_manager.hpp"
#include "jimdroid/session_manager.hpp"
#include "jimdroid/sleep_inhibitor.hpp"
#include "jimdroid/snapshot_manager.hpp"
#include "jimdroid/upgrader.hpp"
#include "jimdroid/web_server.hpp"
#include "jimdroid/wifi_bridge.hpp"
#include "jimdroid/window_policy.hpp"

#include <linux/audit.h>
#include <linux/seccomp.h>

#include <arpa/inet.h>
#include <cassert>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

namespace {

int g_passed = 0;

#define CHECK(expr)                                                                 \
    do {                                                                            \
        if (!(expr)) {                                                              \
            std::cerr << "FAIL [" << __FILE__ << ":" << __LINE__ << "]: " #expr "\n"; \
            return 1;                                                               \
        }                                                                           \
        ++g_passed;                                                                 \
    } while (0)

int test_parcel() {
    using namespace jimdroid;
    BinderParcel p;
    p.write_interface_token("android.os.IServiceManager");
    p.write_int32(-42);
    p.write_uint32(0xDEADBEEFU);
    p.write_int64(1234567890123LL);
    p.write_bool(true);
    p.write_string16("jimdroid-utf8-✓");

    CHECK((p.size() % 4U) == 0U);

    std::int32_t strict = 99;
    std::int32_t ws = 99;
    std::uint32_t magic = 0;
    std::string desc;
    std::int32_t i32 = 0;
    std::uint32_t u32 = 0;
    std::int64_t i64 = 0;
    bool b = false;
    std::string s;

    CHECK(p.read_int32(strict) && strict == 0);
    CHECK(p.read_int32(ws) && ws == -1);
    CHECK(p.read_uint32(magic) && magic == 0x53595354U);
    CHECK(p.read_string16(desc) && desc == "android.os.IServiceManager");
    CHECK(p.read_int32(i32) && i32 == -42);
    CHECK(p.read_uint32(u32) && u32 == 0xDEADBEEFU);
    CHECK(p.read_int64(i64) && i64 == 1234567890123LL);
    CHECK(p.read_bool(b) && b == true);
    CHECK(p.read_string16(s) && s == "jimdroid-utf8-✓");
    CHECK(p.remaining() == 0U);
    return 0;
}

int test_binder_live() {
    using namespace jimdroid;
    BinderAllocation alloc;
    const auto res = BinderAllocator::allocate("testinst", BinderMode::Auto, alloc);
    CHECK(alloc.nodes.binder == "binder-testinst");
    CHECK(alloc.nodes.hwbinder == "hwbinder-testinst");
    CHECK(alloc.nodes.vndbinder == "vndbinder-testinst");
    if (alloc.mode == BinderMode::Minder) {
        CHECK(alloc.using_minder_uapi);
        CHECK(res.ok);
        CHECK(alloc.protocol_version >= 7);
    }
    return 0;
}

int test_config_and_lxc_gen() {
    using namespace jimdroid;
    namespace fs = std::filesystem;
    const fs::path tmp = fs::temp_directory_path() / ("jimdroid-test-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp, ec);

    GlobalConfig g;
    g.bridge_name = "jimdroid0";
    g.adb_container_port = 5505;
    g.adb_compat_port = 5005;
    std::string err;
    const std::string gpath = (tmp / "jimdroid.conf").string();
    CHECK(ConfigStore::save_global(gpath, g, err));

    GlobalConfig g2;
    CHECK(ConfigStore::load_global(gpath, g2, err));
    CHECK(g2.adb_container_port == 5505);
    CHECK(g2.adb_compat_port == 5005);

    ContainerInstance inst;
    inst.id = "wear-dev";
    inst.backend = BackendKind::Lxc;
    inst.form_factor = "wear";
    inst.width = 600;
    inst.height = 600;
    inst.ipv4 = "192.168.240.10";
    inst.limits.memory_max = "2G";
    CHECK(ConfigStore::save_instance(tmp.string(), inst, err));
    CHECK(!ConfigStore::is_valid_instance_id("../bad"));

    const auto list = ConfigStore::list_instances(tmp.string());
    CHECK(list.size() == 1U && list[0].id == "wear-dev" && list[0].width == 600);

    const std::string lxc_cfg = ConfigStore::to_lxc_config(g2, list[0], BinderDetector::make_container_nodes("wear-dev"));
    CHECK(lxc_cfg.find("lxc.net.0.link = jimdroid0") != std::string::npos);
    CHECK(lxc_cfg.find("lxc.cgroup2.memory.max = 2G") != std::string::npos);
    CHECK(lxc_cfg.find("binder-wear-dev") != std::string::npos);

    CHECK(ConfigStore::remove_instance(tmp.string(), "wear-dev", err));
    CHECK(ConfigStore::list_instances(tmp.string()).empty());

    fs::remove_all(tmp, ec);
    return 0;
}

int test_docker_and_probe() {
    using namespace jimdroid;
    const auto d = DockerCoexist::inspect(FirewallBackend::Auto, "jimdroid0", "192.168.240.0/24");
    CHECK(d.nftables_ruleset.find("table inet jimdroid") != std::string::npos);
    CHECK(!d.iptables_commands.empty());

    const auto r = HostProbe::run();
    CHECK(!r.kernel_release.empty());
    CHECK(!r.arch.empty());
    const std::string json = HostProbe::to_json(r);
    CHECK(json.find("\"init_system\":") != std::string::npos);
    return 0;
}

int test_providers_and_adb() {
    using namespace jimdroid;
    ImageProviderInfo info;
    CHECK(ImageProviders::find("waydroid", info) && info.has_live_ota);
    CHECK(ImageProviders::find("lapis", info) && info.has_live_ota);
    CHECK(ImageProviders::find("droidloom", info) && !info.has_live_ota);
    CHECK(ImageProviders::find("jimdroid", info) && !info.has_live_ota);
    CHECK(ImageProviders::find("local-custom", info) && !info.has_live_ota);

    const auto c_adb = AdbBridge::default_for(BackendKind::Lxc, "demo");
    const auto k_adb = AdbBridge::default_for(BackendKind::Compat, "demo");
    CHECK(c_adb.port == 5505);
    CHECK(k_adb.port == 5005);
    return 0;
}

int test_control_server_unix_roundtrip() {
    using namespace jimdroid;
    namespace fs = std::filesystem;
    const std::string sock = "/tmp/jimdroid-test-" + std::to_string(::getpid()) + ".sock";
    const fs::path tmp_root = fs::temp_directory_path() / ("jimdroid-ctl-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp_root, ec);

    ControlServer server(sock, GlobalConfig{}, tmp_root.string());
    std::thread th([&server]() {
        std::string err;
        (void)server.serve(err);
    });

    // Wait briefly for socket creation
    std::string resp, err;
    bool sent = false;
    for (int i = 0; i < 40; ++i) {
        if (ControlServer::send_request(sock, "ping", resp, err)) {
            sent = true;
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    CHECK(sent);
    CHECK(resp.find("\"pong\":true") != std::string::npos);

    CHECK(ControlServer::send_request(sock, "instances.create demo1", resp, err));
    CHECK(resp.find("\"ok\":true") != std::string::npos);
    CHECK(ControlServer::send_request(sock, "instances.list", resp, err));
    CHECK(resp.find("\"demo1\"") != std::string::npos);
    CHECK(ControlServer::send_request(sock, "instances.remove demo1", resp, err));
    CHECK(resp.find("\"removed\":\"demo1\"") != std::string::npos);

    server.stop();
    if (th.joinable()) th.join();
    fs::remove_all(tmp_root, ec);
    return 0;
}

int test_sha256_and_image_store() {
    using namespace jimdroid;
    namespace fs = std::filesystem;
    // NIST FIPS 180-4 test vectors
    CHECK(Sha256::hash_string("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(Sha256::hash_string("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    const fs::path tmp = fs::temp_directory_path() / ("jimdroid-img-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp, ec);
    const std::string sys = (tmp / "system.img").string();
    const std::string ven = (tmp / "vendor.img").string();
    {
        std::ofstream(sys) << "abc";
        std::ofstream(ven) << "";
    }
    ImageBundle b;
    b.provider = "local-custom";
    b.system_img = sys;
    b.vendor_img = ven;
    b.system_sha256 = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    b.vendor_sha256 = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
    CHECK(ImageStore::verify_bundle(b).ok);
    b.system_sha256 = "0000000000000000000000000000000000000000000000000000000000000000";
    CHECK(!ImageStore::verify_bundle(b).ok);

    CHECK(ImageStore::ota_manifest_url("https://ota.waydro.id/system", "waydroid_x86_64", "x86_64", "VANILLA")
          == "https://ota.waydro.id/system/lineage/waydroid_x86_64/x86_64/VANILLA.json");
    fs::remove_all(tmp, ec);
    return 0;
}

int test_proc_and_init_services() {
    using namespace jimdroid;
    namespace fs = std::filesystem;
    const auto pr = Proc::run({"echo", "jimdroid-ok"});
    CHECK(pr.spawned && pr.exit_code == 0);
    CHECK(pr.stdout_text.find("jimdroid-ok") != std::string::npos);

    const fs::path tmp = fs::temp_directory_path() / ("jimdroid-init-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp, ec);
    CHECK(InitServices::write_all(tmp.string()).ok);
    CHECK(fs::exists(tmp / "systemd" / "jimdroidd.service"));
    CHECK(fs::exists(tmp / "openrc" / "jimdroidd"));
    CHECK(fs::exists(tmp / "runit" / "run"));
    CHECK(fs::exists(tmp / "s6" / "run"));
    CHECK(fs::exists(tmp / "dinit" / "jimdroidd"));
    fs::remove_all(tmp, ec);
    return 0;
}

int test_binder_client_open_live() {
    using namespace jimdroid;
    if (!std::filesystem::exists("/dev/minder")) {
        return 0;
    }
    BinderClient client("/dev/minder");
    const auto res = client.open(4, 256U * 1024U);
    CHECK(res.ok);
    CHECK(client.is_open());
    CHECK(client.protocol_version() >= 7);
    client.close();
    CHECK(!client.is_open());
    return 0;
}

int test_ota_mount_sm_and_apk() {
    using namespace jimdroid;
    namespace fs = std::filesystem;

    // 1. OTA JSON manifest parser
    const std::string ota_json = R"JSON({"response":[{"datetime":1730000000,"filename":"lineage-20.zip","id":"abc123","url":"https://ota.waydro.id/system/lineage-20.zip","version":"20.0"}]})JSON";
    const auto entries = OtaDownloader::parse_manifest_json(ota_json);
    CHECK(entries.size() == 1U);
    CHECK(entries[0].filename == "lineage-20.zip");
    CHECK(entries[0].sha256 == "abc123");
    CHECK(entries[0].datetime == 1730000000);

    // 2. OverlayFS mount plan builder
    const auto plan = RootfsMount::build_plan("/var/lib/jimdroid/containers/demo", "/sys.img", "/ven.img", true);
    CHECK(plan.mount_commands.size() == 4U);
    CHECK(plan.umount_commands.size() == 4U);

    // 3. ServiceManagerClient parcel format
    BinderParcel sm_p = ServiceManagerClient::build_get_service_parcel("waydroidplatform");
    std::int32_t strict = 9, ws = 9;
    std::uint32_t magic = 0;
    std::string iface, svc;
    CHECK(sm_p.read_int32(strict) && strict == 0);
    CHECK(sm_p.read_int32(ws) && ws == -1);
    CHECK(sm_p.read_uint32(magic) && magic == 0x53595354U);
    CHECK(sm_p.read_string16(iface) && iface == "android.os.IServiceManager");
    CHECK(sm_p.read_string16(svc) && svc == "waydroidplatform");

    // 4. Pure-C++ ZIP Central Directory APK inspector on a synthetic APK
    auto push_u16 = [](std::vector<std::uint8_t>& b, std::uint16_t v) {
        b.push_back(static_cast<std::uint8_t>(v & 0xFFU));
        b.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFU));
    };
    auto push_u32 = [](std::vector<std::uint8_t>& b, std::uint32_t v) {
        for (int s = 0; s < 32; s += 8) b.push_back(static_cast<std::uint8_t>((v >> s) & 0xFFU));
    };
    std::vector<std::uint8_t> cd;
    const std::vector<std::string> names = {"AndroidManifest.xml", "classes.dex", "lib/arm64-v8a/libgame.so"};
    for (const auto& name : names) {
        push_u32(cd, 0x02014b50U); // CD header sig
        push_u16(cd, 20); push_u16(cd, 20); push_u16(cd, 0); push_u16(cd, 0);
        push_u16(cd, 0); push_u16(cd, 0);
        push_u32(cd, 0); push_u32(cd, 0); push_u32(cd, 0);
        push_u16(cd, static_cast<std::uint16_t>(name.size()));
        push_u16(cd, 0); push_u16(cd, 0); push_u16(cd, 0); push_u16(cd, 0);
        push_u32(cd, 0); push_u32(cd, 0);
        cd.insert(cd.end(), name.begin(), name.end());
    }
    std::vector<std::uint8_t> apk = cd;
    push_u32(apk, 0x06054b50U); // EOCD sig
    push_u16(apk, 0); push_u16(apk, 0);
    push_u16(apk, static_cast<std::uint16_t>(names.size()));
    push_u16(apk, static_cast<std::uint16_t>(names.size()));
    push_u32(apk, static_cast<std::uint32_t>(cd.size()));
    push_u32(apk, 0);
    push_u16(apk, 0);

    const fs::path apk_path = fs::temp_directory_path() / ("jimdroid-test-" + std::to_string(::getpid()) + ".apk");
    {
        std::ofstream out(apk_path, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(apk.data()), static_cast<std::streamsize>(apk.size()));
    }
    const auto rep = ApkInspector::inspect_file(apk_path.string(), "x86_64");
    std::error_code ec;
    fs::remove(apk_path, ec);

    CHECK(rep.valid_zip);
    CHECK(rep.has_manifest);
    CHECK(rep.dex_count == 1U);
    CHECK(rep.native_lib_count == 1U);
    CHECK(rep.abis.size() == 1U && rep.abis[0] == "arm64-v8a");
    CHECK(rep.compat_hint == "needs-arm-translation");
    return 0;
}

int test_adb_seccomp_desktop_and_elf() {
    using namespace jimdroid;
    namespace fs = std::filesystem;

    // 1. ADB port allocation & output parser
    CHECK(AdbBridge::allocate_port(BackendKind::Lxc, {5505, 5506}) == 5507);
    CHECK(AdbBridge::allocate_port(BackendKind::Compat, {5005}) == 5006);
    const auto devs = AdbBridge::parse_devices_output(
        "List of devices attached\n127.0.0.1:5505\tdevice product:lineage model:Jimdroid\n");
    CHECK(devs.size() == 1U && devs[0].serial == "127.0.0.1:5505" && devs[0].state == "device");

    // 2. Seccomp cBPF simulation on both x86_64 and aarch64
    const auto bpf = SeccompFilter::build_container_filter();
    CHECK(!bpf.empty());
    CHECK(SeccompFilter::simulate(bpf, AUDIT_ARCH_X86_64, 0) == SECCOMP_RET_ALLOW);   // read
    CHECK(SeccompFilter::simulate(bpf, AUDIT_ARCH_X86_64, 1) == SECCOMP_RET_ALLOW);   // write
    for (std::uint32_t nr : SeccompFilter::blocked_syscalls_for_arch(AUDIT_ARCH_X86_64)) {
        CHECK((SeccompFilter::simulate(bpf, AUDIT_ARCH_X86_64, nr) & SECCOMP_RET_ACTION_FULL) == SECCOMP_RET_ERRNO);
    }
    CHECK(SeccompFilter::simulate(bpf, AUDIT_ARCH_AARCH64, 63) == SECCOMP_RET_ALLOW); // read
    for (std::uint32_t nr : SeccompFilter::blocked_syscalls_for_arch(AUDIT_ARCH_AARCH64)) {
        CHECK((SeccompFilter::simulate(bpf, AUDIT_ARCH_AARCH64, nr) & SECCOMP_RET_ACTION_FULL) == SECCOMP_RET_ERRNO);
    }

    // 3. DesktopEntryStore write / list / remove
    const fs::path tmp = fs::temp_directory_path() / ("jimdroid-apps-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp, ec);
    AndroidAppEntry app{.instance_id = "pc1", .package_name = "org.fdroid.fdroid", .label = "F-Droid", .icon_path = "", .mode = "compat"};
    CHECK(DesktopEntryStore::write_entry(tmp.string(), app).ok);
    const auto listed = DesktopEntryStore::list_entries(tmp.string());
    CHECK(listed.size() == 1U && listed[0] == "jimdroid-pc1-org.fdroid.fdroid.desktop");
    CHECK(DesktopEntryStore::remove_entry(tmp.string(), "pc1", "org.fdroid.fdroid").ok);
    CHECK(DesktopEntryStore::list_entries(tmp.string()).empty());
    fs::remove_all(tmp, ec);

    // 4. ElfScanner live self-scan (/proc/self/exe)
    const auto elf = ElfScanner::scan_file("/proc/self/exe");
    CHECK(elf.valid);
    CHECK(elf.is_64bit);
    CHECK(elf.arch == "x86_64" || elf.arch == "arm64");
    CHECK(!elf.needed.empty());
    CHECK(elf.libc_kind == "glibc" || elf.libc_kind == "musl");
    return 0;
}

int test_net_props_compat_and_bridges() {
    using namespace jimdroid;
    namespace fs = std::filesystem;
    const fs::path tmp = fs::temp_directory_path() / ("jimdroid-core2-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp, ec);

    // 1. NetManager IP lease allocation + persistence
    const std::string lease_file = (tmp / "leases.conf").string();
    NetManager nm(lease_file);
    CHECK(nm.allocate_ip("alpha") == "192.168.240.10");
    CHECK(nm.allocate_ip("beta") == "192.168.240.11");
    CHECK(nm.allocate_ip("alpha") == "192.168.240.10");
    std::string err;
    CHECK(nm.save_leases(err));
    NetManager nm2(lease_file);
    CHECK(nm2.load_leases(err));
    CHECK(nm2.get_ip("beta") == "192.168.240.11");
    CHECK(nm2.release_ip("alpha"));
    CHECK(nm2.get_ip("alpha").empty());
    const auto bp = NetManager::build_bridge_plan("jimdroid0", "192.168.240.1/24");
    CHECK(bp.subnet_cidr == "192.168.240.0/24");
    CHECK(bp.up_commands.size() == 4U);

    // 2. PropsGenerator: hardware vs VM software fallback + Wear 600x600 + XR 1280x720 + ADB 5505/5005
    GlobalConfig g;
    ContainerInstance wear_inst;
    wear_inst.id = "watch";
    wear_inst.form_factor = "wear";
    wear_inst.width = 0;
    wear_inst.height = 0;
    wear_inst.dpi = 0;
    wear_inst.adb_port = 5505;
    HostProbeReport vm_host;
    vm_host.is_vm = true;
    const auto wp = PropsGenerator::generate(g, wear_inst, vm_host, false);
    CHECK(PropsGenerator::lookup(wp, "sys.use_memfd") == "true");
    CHECK(PropsGenerator::lookup(wp, "ro.hardware.egl") == "swiftshader");
    CHECK(PropsGenerator::lookup(wp, "persist.waydroid.width") == "600");
    CHECK(PropsGenerator::lookup(wp, "persist.waydroid.height") == "600");
    CHECK(PropsGenerator::lookup(wp, "service.adb.tcp.port") == "5505");

    HostProbeReport hw_host;
    hw_host.is_vm = false;
    hw_host.gpus.push_back({.render_node = "/dev/dri/renderD128", .vendor_id = "0x1002", .device_id = "0x164c", .vendor_name = "amd", .is_nvidia = false});
    hw_host.cameras.push_back("/dev/video0");
    ContainerInstance xr_inst;
    xr_inst.id = "xr1";
    xr_inst.backend = BackendKind::Compat;
    xr_inst.form_factor = "xr";
    xr_inst.width = 0;
    xr_inst.height = 0;
    xr_inst.adb_port = 5005;
    const auto xp = PropsGenerator::generate(g, xr_inst, hw_host, true);
    CHECK(PropsGenerator::lookup(xp, "ro.hardware.egl") == "mesa");
    CHECK(PropsGenerator::lookup(xp, "ro.hardware.camera") == "v4l2");
    CHECK(PropsGenerator::lookup(xp, "persist.waydroid.width") == "1280");
    CHECK(PropsGenerator::lookup(xp, "persist.waydroid.height") == "720");
    CHECK(PropsGenerator::lookup(xp, "service.adb.tcp.port") == "5005");

    // 3. CompatPrefix layout & app sandbox
    CompatPrefix pfx((tmp / "prefix").string());
    CHECK(pfx.ensure_layout(CompatFlavor::MicroG).ok);
    CHECK(pfx.ensure_app_sandbox("org.fdroid.fdroid").ok);
    CHECK(!pfx.ensure_app_sandbox("../escape").ok);
    const auto pinfo = pfx.inspect();
    CHECK(pinfo.initialized);
    CHECK(pinfo.flavor == "MICROG");
    CHECK(pinfo.installed_apps.size() == 1U && pinfo.installed_apps[0] == "org.fdroid.fdroid");

    // 4. HardwareBridges: mandatory Wi-Fi in compat, camera bind mount when present
    const auto hbp = HardwareBridges::plan(hw_host, xr_inst);
    CHECK(hbp.bridges.size() == 9U);
    CHECK(!hbp.lxc_mount_entries.empty());
    bool wifi_required = false;
    for (const auto& b : hbp.bridges) {
        if (b.name == "wifi") wifi_required = b.required;
    }
    CHECK(wifi_required);
    CHECK(HardwareBridges::to_json(hbp).find("\"camera\"") != std::string::npos);

    fs::remove_all(tmp, ec);
    return 0;
}

int test_doctor_registry_shim_and_session() {
    using namespace jimdroid;
    GlobalConfig g;
    const auto rep = Doctor::run(g);
    CHECK(!rep.checks.empty());
    CHECK(Doctor::to_json(rep).find("\"checks\":[") != std::string::npos);

    BackendKind k = BackendKind::Lxc;
    CHECK(BackendRegistry::parse_kind("lxc", k) && k == BackendKind::Lxc);
    CHECK(BackendRegistry::parse_kind("nspawn", k) && k == BackendKind::Nspawn);
    CHECK(BackendRegistry::parse_kind("compat", k) && k == BackendKind::Compat);
    CHECK(BackendRegistry::create(BackendKind::Compat) != nullptr);
    CHECK(!BackendRegistry::available_backends().empty());

    BionicSymbolEntry entry{};
    CHECK(BionicShim::lookup("malloc", entry) && entry.implemented);
    CHECK(BionicShim::lookup("__libc_init", entry) && entry.implemented);
    CHECK(BionicShim::implemented_count() == BionicShim::table().size());

    // Live Bionic runtime tests
    jimdroid_prop_clear();
    CHECK(jimdroid_prop_set("ro.jimdroid.test", "ok") == 0);
    char pval[JIMDROID_PROP_VALUE_MAX] = {};
    CHECK(jimdroid_prop_get("ro.jimdroid.test", pval) == 2);
    CHECK(std::string(pval) == "ok");
    CHECK(jimdroid_prop_set("ro.jimdroid.missing", "1") == 0);
    CHECK(jimdroid_prop_get("does.not.exist", pval) == 0);
    CHECK(jimdroid_bionic_dlsym(nullptr, "__system_property_get") ==
          reinterpret_cast<void*>(&jimdroid_prop_get));
    auto sample_main = [](int argc, char**) -> int { return argc + 40; };
    CHECK(jimdroid_bionic_init(2, nullptr, sample_main) == 42);
    jimdroid_prop_clear();

    ContainerInstance inst;
    inst.id = "s1";
    inst.backend = BackendKind::Lxc;
    inst.adb_port = 5505;
    const auto sp = SessionManager::build_plan(g, inst);
    CHECK(sp.instance_id == "s1");
    CHECK(sp.adb_port == 5505);
    CHECK(!sp.env_vars.empty());
    return 0;
}

int test_host_services_cpu_window_and_device_proto() {
    using namespace jimdroid;

    // 1. HostServices (Waydroid/lapis contract)
    CHECK(HostServices::service_name("platform") == "waydroidplatform");
    CHECK(HostServices::interface_name("IPlatform") == "lineageos.waydroid.IPlatform");
    CHECK(HostServices::app_id("org.fdroid.fdroid") == "waydroid.org.fdroid.fdroid");
    CHECK(HostServices::all_host_services().size() == 4U);

    // Round-trip AppInfo parcel read
    BinderParcel ap;
    ap.write_int32(1); // present
    ap.write_string16("F-Droid");
    ap.write_string16("org.fdroid.fdroid");
    ap.write_string16("android.intent.action.MAIN");
    ap.write_string16("");
    ap.write_string16("org.fdroid.fdroid");
    ap.write_string16(".views.main.MainActivity");
    ap.write_int32(1);
    ap.write_string16("android.intent.category.LAUNCHER");
    AppInfo info;
    CHECK(HostServices::read_app_info(ap, info));
    CHECK(info.name == "F-Droid");
    CHECK(info.package_name == "org.fdroid.fdroid");
    CHECK(info.launchable());

    // 2. CpuPlacement (droidloom port)
    CpuSet cs;
    std::string err;
    CHECK(CpuSet::parse("0-3,6,8-9", cs, err));
    CHECK(cs.to_list() == "0,1,2,3,6,8,9");
    CHECK(!CpuSet::parse("5-2", cs, err));
    CpuSet cur;
    CHECK(CpuSet::current_affinity(cur, err) && !cur.empty());

    CpuSet dom({0, 1, 2, 3});
    bool hetero = false;
    CpuGroups grp;
    CHECK(CpuGroups::from_capacities(dom, {{0, 512}, {1, 512}, {2, 1024}, {3, 1024}}, hetero, grp, err));
    CHECK(hetero && grp.graphics.to_list() == "2,3" && grp.background.to_list() == "0,1");

    // 3. WindowPolicy (droidloom port + Wear/XR defaults)
    const auto wear = WindowPolicy::resolve("wear", "org.example.watch", {1920, 1080});
    CHECK(wear.mode == LaunchMode::Windowed && wear.size.width == 600 && wear.size.height == 600);
    CHECK(wear.app_id == "waydroid.org.example.watch");
    const auto xr = WindowPolicy::resolve("xr", "", {1920, 1080});
    CHECK(xr.size.width == 1280 && xr.size.height == 720 && xr.app_id == "Waydroid");
    const auto mob = WindowPolicy::resolve("mobile", "org.example.phone", {1080, 2400});
    CHECK(mob.mode == LaunchMode::FitOutput && mob.size.width == 1080 && mob.size.height == 2400);

    // 4. DeviceProtocol validation
    CHECK(DeviceProtocol::validate_vibrator_pattern({{100, 128}, {50, 0}, {100, 255}}, err));
    CHECK(!DeviceProtocol::validate_vibrator_pattern({}, err));
    CHECK(!DeviceProtocol::validate_vibrator_pattern({{12000, 255}}, err));
    CHECK(DeviceProtocol::validate_gps({-6.2, 106.8, 10.0, 5.0f}, err));
    CHECK(!DeviceProtocol::validate_gps({95.0, 106.8, 10.0, 5.0f}, err));
    CHECK(DeviceProtocol::validate_sensor({.type = "accel", .x = 0.1, .y = 9.8, .z = 0.0, .timestamp_ns = 1}, err));
    CHECK(!DeviceProtocol::validate_sensor({.type = "unknown"}, err));
    return 0;
}

int test_dbus_extras_upgrader_and_timing() {
    using namespace jimdroid;
    namespace fs = std::filesystem;

    // 1. DbusCompat file generation
    const fs::path tmp = fs::temp_directory_path() / ("jimdroid-dbus-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp, ec);
    CHECK(DbusCompat::write_compat_files(tmp.string()).ok);
    CHECK(fs::exists(tmp / "org.jimdroid.Container.conf"));
    CHECK(fs::exists(tmp / "org.jimdroid.Container.service"));
    CHECK(fs::exists(tmp / "org.jimdroid.Container.policy"));
    fs::remove_all(tmp, ec);

    // 2. ExtrasManager catalog (libndk + libhoudini)
    ExtraSpec spec;
    ExtraSource src;
    CHECK(ExtrasManager::find("libndk", spec) && ExtrasManager::find_source(spec, "13", src));
    CHECK(spec.props.at("ro.dalvik.vm.native.bridge") == "libndk_translation.so");
    CHECK(ExtrasManager::find("libhoudini", spec) && !spec.init_rc.empty());

    // 3. Upgrader version tuple & migration rules
    VersionTuple v134{}, v160{}, v163{};
    CHECK(VersionTuple::parse("1.3.4", v134) && VersionTuple::parse("1.6.0", v160) && VersionTuple::parse("1.6.3", v163));
    CHECK(v134 < v160 && v160 < v163);
    const auto old_plan = Upgrader::build_plan("1.3.0", false, false, true);
    CHECK(old_plan.needs_permission_tighten && old_plan.disable_auto_adb && old_plan.fetch_images);
    const auto new_plan = Upgrader::build_plan("1.6.3", true, false, false);
    CHECK(!new_plan.needs_permission_tighten && !new_plan.disable_auto_adb && !new_plan.fetch_images);

    // 4. FrameTiming stats & dropped frame counter
    FrameTiming ft(60.0);
    for (int i = 0; i < 9; ++i) ft.record_frame_ns(16'000'000ULL);
    ft.record_frame_ns(40'000'000ULL); // dropped (> 1.5 * 16.67ms)
    const auto st = ft.stats();
    CHECK(st.sample_count == 10U);
    CHECK(st.dropped_frames == 1U);
    CHECK(st.p50_ms >= 15.9 && st.p50_ms <= 16.1);
    CHECK(st.p99_ms >= 15.9);
    return 0;
}

int test_manifest_hwc_audio_and_gamepad() {
    using namespace jimdroid;
    std::string err;

    // 1. ImageManifest TOML round-trip (UAS contract, API 20..36+)
    ImageManifest m;
    m.provider = "jimdroid";
    m.api_level = 20;
    m.arch = "x86";
    m.flavor = "vanilla-foss";
    m.form_factor = "pc";
    m.version = "api20-261229-abc123";
    m.system_sha256 = "deadbeef";
    const std::string toml = ImageManifestCodec::serialize_toml(m);
    ImageManifest parsed;
    CHECK(ImageManifestCodec::parse_toml(toml, parsed, err));
    CHECK(parsed.api_level == 20 && parsed.arch == "x86" && parsed.version == "api20-261229-abc123");
    CHECK(!ImageManifestCodec::parse_toml("api_level = 19\n", parsed, err));

    // 2. HwcLayerParser ("TID:<task>#...")
    const auto hwc = HwcLayerParser::parse("TID:42#SurfaceView[org.fdroid.fdroid]");
    CHECK(hwc.is_app_layer && hwc.task_id == 42U);
    CHECK(HwcLayerParser::resolve_wayland_app_id("TID:42#foo", "org.fdroid.fdroid") == "waydroid.org.fdroid.fdroid");
    CHECK(HwcLayerParser::resolve_wayland_app_id("StatusBar", "com.android.systemui") == "Waydroid");

    // 3. AudioProtocol PCM stream math & validation
    AudioStreamConfig audio{.sample_rate = 48000, .channels = 2, .format = PcmFormat::S16LE, .buffer_frames = 480};
    CHECK(audio.validate(err));
    CHECK(audio.bytes_per_sample() == 2U);
    CHECK(audio.bytes_per_frame() == 4U);
    CHECK(audio.buffer_bytes() == 1920U);
    CHECK(audio.latency_ms() >= 9.9 && audio.latency_ms() <= 10.1);
    AudioStreamConfig bad_audio{.sample_rate = 100, .channels = 2};
    CHECK(!bad_audio.validate(err));

    // 4. GamepadInput deadzone & normalization
    CHECK(GamepadInput::normalize_axis(0, -32768, 32767, 1024) == 0.0f);
    CHECK(GamepadInput::normalize_axis(32767, -32768, 32767, 1024) > 0.99f);
    CHECK(GamepadInput::normalize_axis(-32768, -32768, 32767, 1024) < -0.99f);
    return 0;
}

int test_dispatcher_sleep_netproto_and_bionic_dlopen() {
    using namespace jimdroid;

    // 1. HostServiceDispatcher round-trips (IUserMonitor, IClipboard, IHardware, INotifications)
    int unlocked_uid = -1;
    std::string clip_val;
    int suspend_hits = 0;
    std::string notif_summary;
    HostServiceDispatcher disp({
        .on_user_unlocked = [&](std::int32_t u) { unlocked_uid = u; },
        .on_package_changed = nullptr,
        .on_clipboard_set = [&](const std::string& t) { clip_val = t; },
        .on_clipboard_get = [&]() { return clip_val; },
        .on_suspend = [&]() { ++suspend_hits; },
        .on_reboot = nullptr,
        .on_notify = [&](const std::string&, const std::string& s, const std::string&) { notif_summary = s; },
    });

    BinderParcel d1, r1;
    d1.write_int32(0);
    CHECK(disp.dispatch("lineageos.waydroid.IUserMonitor", 1, d1, r1));
    CHECK(unlocked_uid == 0);

    BinderParcel d2, r2;
    d2.write_string16("hello-jimdroid");
    CHECK(disp.dispatch("lineageos.waydroid.IClipboard", 1, d2, r2));
    CHECK(clip_val == "hello-jimdroid");

    BinderParcel d3, r3;
    CHECK(disp.dispatch("lineageos.waydroid.IClipboard", 2, d3, r3));
    std::int32_t exc = 99;
    std::string got_clip;
    CHECK(r3.read_int32(exc) && exc == 0 && r3.read_string16(got_clip) && got_clip == "hello-jimdroid");

    BinderParcel d4, r4;
    CHECK(disp.dispatch("lineageos.waydroid.IHardware", 3, d4, r4));
    CHECK(suspend_hits == 1);

    BinderParcel d5, r5;
    d5.write_string16("F-Droid");
    d5.write_string16("Update ready");
    d5.write_string16("1 app");
    CHECK(disp.dispatch("lineageos.waydroid.INotifications", 1, d5, r5));
    CHECK(notif_summary == "Update ready");

    // 2. SleepInhibitor state machine
    int frozen = 0, thawed = 0;
    SleepInhibitor::handle_prepare_for_sleep(true, [&]() { ++frozen; }, [&]() { ++thawed; });
    SleepInhibitor::handle_prepare_for_sleep(false, [&]() { ++frozen; }, [&]() { ++thawed; });
    CHECK(frozen == 1 && thawed == 1);

    // 3. NetProto DNS query/response & DHCPv4 DISCOVER parsing
    std::vector<std::uint8_t> q = {
        0x12, 0x34, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x07, 'a', 'n', 'd', 'r', 'o', 'i', 'd',
        0x05, 'l', 'o', 'c', 'a', 'l',
        0x00,
        0x00, 0x01, 0x00, 0x01,
    };
    DnsQuestion dq;
    CHECK(NetProto::parse_dns_question(q, dq));
    CHECK(dq.tx_id == 0x1234U && dq.qname == "android.local" && dq.qtype == 1 && dq.qclass == 1);
    const auto a_resp = NetProto::build_dns_a_response(q, dq, 0xC0A8F00AU, 60); // 192.168.240.10
    CHECK(a_resp.size() == q.size() + 16U);
    const auto nx_resp = NetProto::build_dns_nxdomain(q, dq);
    CHECK((nx_resp[3] & 0x0FU) == 3U); // RCODE = NXDOMAIN

    std::vector<std::uint8_t> dhcp(244, 0);
    dhcp[4] = 0xDE; dhcp[5] = 0xAD; dhcp[6] = 0xBE; dhcp[7] = 0xEF;
    dhcp[28] = 0x02; dhcp[29] = 0x00; dhcp[30] = 0x00; dhcp[31] = 0x00; dhcp[32] = 0x00; dhcp[33] = 0x01;
    dhcp[236] = 99; dhcp[237] = 130; dhcp[238] = 83; dhcp[239] = 99;
    dhcp[240] = 53; dhcp[241] = 1; dhcp[242] = 1; dhcp[243] = 255; // DISCOVER + END
    const auto dp = NetProto::parse_dhcpv4(dhcp);
    CHECK(dp.valid && dp.xid == 0xDEADBEEFU && dp.type == DhcpMsgType::Discover && dp.mac_hex == "02:00:00:00:00:01");

    // 4. Live Bionic dlopen/dlsym redirect test
    void* self_handle = jimdroid_bionic_dlopen(nullptr, 1 /* RTLD_LAZY */);
    CHECK(self_handle != nullptr);
    auto set_fn = reinterpret_cast<int (*)(const char*, const char*)>(
        jimdroid_bionic_dlsym(self_handle, "__system_property_set"));
    auto get_fn = reinterpret_cast<int (*)(const char*, char*)>(
        jimdroid_bionic_dlsym(self_handle, "__system_property_get"));
    CHECK(set_fn != nullptr && get_fn != nullptr);
    CHECK(set_fn("ro.jimdroid.dl", "live") == 0);
    char buf[JIMDROID_PROP_VALUE_MAX] = {};
    CHECK(get_fn("ro.jimdroid.dl", buf) == 4 && std::string(buf) == "live");
    CHECK(jimdroid_bionic_dlclose(self_handle) == 0);
    jimdroid_prop_clear();
    return 0;
}

int test_dns_server_binder_server_and_docker_coexist() {
    using namespace jimdroid;

    // 1. Live UDP DnsServer loopback round-trip (ephemeral port, no root required)
    DnsServer dns("127.0.0.1", 0);
    dns.set_record("jimdroid.local", DnsServer::parse_ipv4_host("192.168.240.10"));
    std::thread dth([&dns]() {
        std::string err;
        (void)dns.serve(err);
    });
    for (int i = 0; i < 40 && dns.bound_port() == 0; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    CHECK(dns.bound_port() != 0);

    const int cfd = ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    CHECK(cfd >= 0);
    struct sockaddr_in dst {};
    dst.sin_family = AF_INET;
    dst.sin_port = htons(dns.bound_port());
    ::inet_pton(AF_INET, "127.0.0.1", &dst.sin_addr);

    std::vector<std::uint8_t> query = {
        0xAB, 0xCD, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x08, 'j', 'i', 'm', 'd', 'r', 'o', 'i', 'd',
        0x05, 'l', 'o', 'c', 'a', 'l',
        0x00,
        0x00, 0x01, 0x00, 0x01,
    };
    CHECK(::sendto(cfd, query.data(), query.size(), 0,
                   reinterpret_cast<const struct sockaddr*>(&dst), sizeof(dst)) ==
          static_cast<ssize_t>(query.size()));
    struct timeval tv {.tv_sec = 2, .tv_usec = 0};
    ::setsockopt(cfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    std::uint8_t rbuf[512];
    const ssize_t rlen = ::recvfrom(cfd, rbuf, sizeof(rbuf), 0, nullptr, nullptr);
    ::close(cfd);
    dns.stop();
    if (dth.joinable()) dth.join();
    CHECK(rlen == static_cast<ssize_t>(query.size() + 16U));
    CHECK(rbuf[0] == 0xAB && rbuf[1] == 0xCD);
    CHECK(rbuf[rlen - 4] == 192 && rbuf[rlen - 3] == 168 && rbuf[rlen - 2] == 240 && rbuf[rlen - 1] == 10);

    // 2. BinderServer transaction decoding + dispatch
    std::string got_pkg;
    HostServiceDispatcher disp({
        .on_user_unlocked = nullptr,
        .on_package_changed = [&](std::int32_t, const std::string& p, std::int32_t) { got_pkg = p; },
        .on_clipboard_set = nullptr,
        .on_clipboard_get = nullptr,
        .on_suspend = nullptr,
        .on_reboot = nullptr,
        .on_notify = nullptr,
    });
    BinderServer bsrv(disp);
    BinderParcel in, out;
    in.write_interface_token("lineageos.waydroid.IUserMonitor");
    in.write_int32(0); // PackageAdded
    in.write_string16("org.fdroid.fdroid");
    in.write_int32(0); // uid 0
    CHECK(bsrv.handle_transaction(2, in, out, true));
    CHECK(got_pkg == "org.fdroid.fdroid");

    // 3. Enhanced DockerCoexist checks (CIDR overlap, idempotent rules, teardown, LXC snippet)
    CHECK(DockerCoexist::subnets_overlap("172.17.1.0/24", "172.17.0.0/16"));
    CHECK(!DockerCoexist::subnets_overlap("192.168.240.0/24", "172.17.0.0/16"));
    const auto drep = DockerCoexist::inspect(FirewallBackend::Auto, "jimdroid0", "192.168.240.0/24");
    CHECK(!drep.subnet_conflict);
    CHECK(!drep.teardown_commands.empty());
    CHECK(drep.lxc_coexist_snippet.find("lxc.net.0.link = jimdroid0") != std::string::npos);
    CHECK(drep.iptables_commands.front().find("-C INPUT") != std::string::npos);
    return 0;
}

int test_dhcp_registrar_boot_compat_and_clipboard() {
    using namespace jimdroid;
    namespace fs = std::filesystem;
    const fs::path tmp = fs::temp_directory_path() / ("jimdroid-6jobs-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp, ec);

    // 1. DHCPv4 OFFER / ACK round-trip via DhcpServer (offline + live UDP loopback)
    NetManager nm((tmp / "leases.conf").string());
    DhcpServer dhcp(nm, "192.168.240.1", 0);

    std::vector<std::uint8_t> discover(244, 0);
    discover[0] = 1; discover[1] = 1; discover[2] = 6;
    discover[4] = 0x11; discover[5] = 0x22; discover[6] = 0x33; discover[7] = 0x44;
    discover[28] = 0x02; discover[29] = 0xAA; discover[30] = 0xBB; discover[31] = 0xCC; discover[32] = 0xDD; discover[33] = 0x01;
    discover[236] = 99; discover[237] = 130; discover[238] = 83; discover[239] = 99;
    discover[240] = 53; discover[241] = 1; discover[242] = 1; discover[243] = 255; // DISCOVER

    const auto offer = dhcp.handle_packet(discover);
    CHECK(!offer.empty());
    const auto offer_info = NetProto::parse_dhcpv4(offer);
    CHECK(offer_info.valid && offer_info.type == DhcpMsgType::Offer);
    CHECK(offer_info.xid == 0x11223344U && offer_info.mac_hex == "02:aa:bb:cc:dd:01");
    CHECK(offer[16] == 192 && offer[17] == 168 && offer[18] == 240 && offer[19] == 10);

    discover[242] = 3; // REQUEST
    const auto ack = dhcp.handle_packet(discover);
    const auto ack_info = NetProto::parse_dhcpv4(ack);
    CHECK(ack_info.valid && ack_info.type == DhcpMsgType::Ack);
    CHECK(ack[16] == 192 && ack[17] == 168 && ack[18] == 240 && ack[19] == 10);

    // 2. AdbRegistrar auto-port allocation (5505+ container / 5005+ compat)
    AdbRegistrar reg;
    const auto c1 = reg.register_instance("c1", BackendKind::Lxc);
    const auto c2 = reg.register_instance("c2", BackendKind::Lxc);
    const auto k1 = reg.register_instance("k1", BackendKind::Compat);
    const auto k2 = reg.register_instance("k2", BackendKind::Compat);
    CHECK(c1.port == 5505 && c2.port == 5506);
    CHECK(k1.port == 5005 && k2.port == 5006);
    CHECK(reg.unregister_instance("c1"));
    AdbEndpoint found;
    CHECK(!reg.find("c1", found) && reg.find("c2", found));

    // 3. BootCoordinator full plan
    GlobalConfig g;
    g.system_data_dir = tmp.string();
    ContainerInstance inst;
    inst.id = "boot-test";
    inst.backend = BackendKind::Lxc;
    inst.adb_port = 5505;
    inst.form_factor = "pc";
    const auto bplan = BootCoordinator::build_plan(g, inst, "/sys.img", "/ven.img", HostProbe::run());
    CHECK(bplan.steps.size() == 7U);
    CHECK(!bplan.assigned_ip.empty());
    CHECK(BootCoordinator::to_json(bplan).find("\"steps\":[") != std::string::npos);

    // 4. CompatRunner runtime verification + synthetic APK launch plan
    CHECK(CompatRunner::verify_bionic_runtime().ok);
    auto push_u16 = [](std::vector<std::uint8_t>& b, std::uint16_t v) {
        b.push_back(static_cast<std::uint8_t>(v & 0xFFU));
        b.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFU));
    };
    auto push_u32 = [](std::vector<std::uint8_t>& b, std::uint32_t v) {
        for (int s = 0; s < 32; s += 8) b.push_back(static_cast<std::uint8_t>((v >> s) & 0xFFU));
    };
    std::vector<std::uint8_t> cd;
    for (const std::string name : {"AndroidManifest.xml", "classes.dex"}) {
        push_u32(cd, 0x02014b50U);
        push_u16(cd, 20); push_u16(cd, 20); push_u16(cd, 0); push_u16(cd, 0);
        push_u16(cd, 0); push_u16(cd, 0);
        push_u32(cd, 0); push_u32(cd, 0); push_u32(cd, 0);
        push_u16(cd, static_cast<std::uint16_t>(name.size()));
        push_u16(cd, 0); push_u16(cd, 0); push_u16(cd, 0); push_u16(cd, 0);
        push_u32(cd, 0); push_u32(cd, 0);
        cd.insert(cd.end(), name.begin(), name.end());
    }
    std::vector<std::uint8_t> apk = cd;
    push_u32(apk, 0x06054b50U);
    push_u16(apk, 0); push_u16(apk, 0);
    push_u16(apk, 2); push_u16(apk, 2);
    push_u32(apk, static_cast<std::uint32_t>(cd.size()));
    push_u32(apk, 0);
    push_u16(apk, 0);
    fs::create_directories(tmp, ec);
    const fs::path apk_path = tmp / "sample-foss.apk";
    {
        std::ofstream out(apk_path, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(apk.data()), static_cast<std::streamsize>(apk.size()));
    }
    const auto cplan = CompatRunner::build_plan(apk_path.string(), (tmp / "pfx").string(), "x86_64", 5005);
    CHECK(cplan.valid && cplan.package_id == "sample-foss" && cplan.adb_port == 5005);
    CHECK(cplan.translator == AbiTranslator::None);

    // 5. ClipboardBridge backend name check
    const auto cb = ClipboardBridge::detect_backend();
    CHECK(!ClipboardBridge::backend_name(cb).empty());

    fs::remove_all(tmp, ec);
    return 0;
}

int test_snapshots_wifi_nested_ratelimit_and_sm() {
    using namespace jimdroid;
    namespace fs = std::filesystem;
    const fs::path tmp = fs::temp_directory_path() / ("jimdroid-extra-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp, ec);

    // 1. SnapshotManager create / list / restore / clone / remove
    ContainerInstance inst;
    inst.id = "base";
    inst.backend = BackendKind::Lxc;
    inst.form_factor = "pc";
    std::string err;
    CHECK(ConfigStore::save_instance(tmp.string(), inst, err));
    const fs::path ov = fs::path(ConfigStore::instances_dir(tmp.string())) / "base" / "overlay";
    fs::create_directories(ov, ec);
    { std::ofstream(ov / "marker.txt") << "v1"; }

    CHECK(SnapshotManager::create(tmp.string(), "base", "snap1").ok);
    const auto snaps = SnapshotManager::list(tmp.string(), "base");
    CHECK(snaps.size() == 1U && snaps[0].name == "snap1" && snaps[0].file_count == 1U);

    { std::ofstream(ov / "marker.txt") << "v2"; }
    CHECK(SnapshotManager::restore(tmp.string(), "base", "snap1").ok);
    std::string restored;
    { std::ifstream(ov / "marker.txt") >> restored; }
    CHECK(restored == "v1");

    CHECK(SnapshotManager::clone_instance(tmp.string(), "base", "cloned").ok);
    CHECK(fs::exists(fs::path(ConfigStore::instances_dir(tmp.string())) / "cloned" / "overlay" / "marker.txt"));
    CHECK(SnapshotManager::remove(tmp.string(), "base", "snap1").ok);
    CHECK(SnapshotManager::list(tmp.string(), "base").empty());

    // 2. WifiBridge planning (mandatory compat vs ethernet default)
    const auto wp_compat = WifiBridge::build_plan("1234", "", true);
    CHECK(wp_compat.mode == "virtual-wifi" || wp_compat.mode == "hwsim");
    const auto wp_eth = WifiBridge::build_plan("1234", "", false);
    CHECK(wp_eth.mode == "ethernet" || wp_eth.mode == "hwsim");

    // 3. NestedContainer capability bit check + live report
    CHECK(NestedContainer::has_capability_bit("CapEff:\t0000000000201000\n", 12)); // CAP_NET_ADMIN
    CHECK(NestedContainer::has_capability_bit("CapEff:\t0000000000201000\n", 21)); // CAP_SYS_ADMIN
    CHECK(!NestedContainer::has_capability_bit("CapEff:\t0000000000000000\n", 21));
    const auto nr = NestedContainer::inspect();
    CHECK(!nr.runtime_hint.empty());
    CHECK(NestedContainer::to_json(nr).find("\"nested_ready\":") != std::string::npos);

    // 4. RateLimiter sliding-window verification
    RateLimiter rl(3, std::chrono::milliseconds(1000));
    const auto t0 = std::chrono::steady_clock::now();
    CHECK(rl.allow_at(1000, t0));
    CHECK(rl.allow_at(1000, t0 + std::chrono::milliseconds(100)));
    CHECK(rl.allow_at(1000, t0 + std::chrono::milliseconds(200)));
    CHECK(!rl.allow_at(1000, t0 + std::chrono::milliseconds(300)));
    CHECK(rl.allow_at(1001, t0 + std::chrono::milliseconds(300))); // distinct UID unaffected
    CHECK(rl.allow_at(1000, t0 + std::chrono::milliseconds(1100))); // oldest expired

    // 5. ServiceManager addService parcel + boot_completed parser
    BinderParcel ap = ServiceManagerClient::build_add_service_parcel("waydroidusermonitor", false, 0);
    std::int32_t s = 9, w = 9;
    std::uint32_t magic = 0;
    std::string iface, sname;
    bool iso = true;
    std::int32_t prio = 9;
    CHECK(ap.read_int32(s) && ap.read_int32(w) && ap.read_uint32(magic));
    CHECK(ap.read_string16(iface) && iface == "android.os.IServiceManager");
    CHECK(ap.read_string16(sname) && sname == "waydroidusermonitor");
    CHECK(ap.read_bool(iso) && !iso && ap.read_int32(prio) && prio == 0);
    CHECK(ServiceManagerClient::is_boot_completed_value("1"));
    CHECK(ServiceManagerClient::is_boot_completed_value("1\n"));
    CHECK(!ServiceManagerClient::is_boot_completed_value("0"));

    fs::remove_all(tmp, ec);
    return 0;
}

int test_webui_api_actions() {
    using namespace jimdroid;
    namespace fs = std::filesystem;
    const fs::path tmp = fs::temp_directory_path() / ("jimdroid-web-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(tmp, ec);

    WebServer web(GlobalConfig{}, tmp.string());
    int status = 0;

    const std::string html = WebServer::build_dashboard_html();
    CHECK(html.find("data-theme=\"suse\"") != std::string::npos);
    CHECK(html.find("data-theme=\"suse-mono\"") != std::string::npos);
    CHECK(html.find("SUSE Mono") != std::string::npos);
    CHECK(html.find("view-overview") != std::string::npos);
    CHECK(html.find("view-instances") != std::string::npos);
    CHECK(html.find("view-bridges") != std::string::npos);
    CHECK(html.find("view-network") != std::string::npos);
    CHECK(html.find("view-host") != std::string::npos);
    CHECK(html.find("view-providers") != std::string::npos);

    CHECK(web.handle_api_request("GET", "/api/status", status).find("\"version\":") != std::string::npos && status == 200);
    CHECK(web.handle_api_request("GET", "/api/doctor", status).find("\"checks\":[") != std::string::npos && status == 200);
    CHECK(web.handle_api_request("GET", "/api/bridges", status).find("\"bridges\":[") != std::string::npos && status == 200);
    CHECK(web.handle_api_request("GET", "/api/nested", status).find("\"nested_ready\":") != std::string::npos && status == 200);
    CHECK(web.handle_api_request("GET", "/api/nvidia", status).find("\"selected_mode\":") != std::string::npos && status == 200);

    const std::string created = web.handle_api_request(
        "POST", "/api/instances/create?id=web1&backend=compat&form_factor=wear&provider=jimdroid", status);
    CHECK(status == 200 && created.find("\"created\":\"web1\"") != std::string::npos);

    const std::string bad = web.handle_api_request("POST", "/api/instances/create?id=../bad", status);
    CHECK(status == 400 && bad.find("\"ok\":false") != std::string::npos);

    const std::string listed = web.handle_api_request("GET", "/api/instances", status);
    CHECK(status == 200 && listed.find("\"web1\"") != std::string::npos && listed.find("\"5005\"") == std::string::npos);
    CHECK(listed.find("5005") != std::string::npos);

    const std::string removed = web.handle_api_request("POST", "/api/instances/remove?id=web1", status);
    CHECK(status == 200 && removed.find("\"removed\":\"web1\"") != std::string::npos);

    fs::remove_all(tmp, ec);
    return 0;
}

int test_nvidia_support() {
    using namespace jimdroid;

    // 1. Driver version parser matching /proc/driver/nvidia/version
    std::string ver;
    int branch = 0;
    CHECK(NvidiaSupport::parse_driver_version(
        "NVRM version: NVIDIA UNIX Open Kernel Module for x86_64  570.124.04  Release Build\n",
        ver, branch));
    CHECK(ver == "570.124.04" && branch == 570);
    CHECK(!NvidiaSupport::parse_driver_version("no nvidia here\n", ver, branch));

    // 2. Branch compatibility checks (470 < 535 < 550)
    std::string reason;
    CHECK(!NvidiaSupport::check_glibc_shim_branch(470, reason));
    CHECK(!NvidiaSupport::check_glibc_shim_branch(535, reason));
    CHECK(NvidiaSupport::check_glibc_shim_branch(550, reason));
    CHECK(NvidiaSupport::check_glibc_shim_branch(615, reason));

    // 3. SurfaceFlinger vsync snap window calculation
    CHECK(NvidiaSupport::snap_window_ns(60.0) == 0);
    CHECK(NvidiaSupport::snap_window_ns(144.0) == 0);
    CHECK(NvidiaSupport::snap_window_ns(240.0) > 0 && NvidiaSupport::snap_window_ns(240.0) < 3'000'000);
    CHECK(NvidiaSupport::snap_window_ns(360.0) > 0 && NvidiaSupport::snap_window_ns(360.0) < 1'500'000);
    CHECK(NvidiaSupport::snap_window_ns(1200.0) == 0); // > 1000 Hz cap

    // 4. Mode properties for all modes
    const auto p_prolapse_angle = NvidiaSupport::mode_properties(NvidiaDriverMode::NvidiaProlapse, false, 0.0);
    CHECK(p_prolapse_angle.size() == 3U && p_prolapse_angle[0].second == "nvidia" && p_prolapse_angle[1].second == "angle");

    const auto p_prolapse_native = NvidiaSupport::mode_properties(NvidiaDriverMode::NvidiaProlapse, true, 240.0);
    CHECK(p_prolapse_native.size() == 4U && p_prolapse_native[1].second == "nvrm");
    CHECK(p_prolapse_native[3].first == "debug.sf.snap_to_same_vsync_within_ns");

    const auto p_shim = NvidiaSupport::mode_properties(NvidiaDriverMode::GlibcShim, true, 0.0);
    CHECK(p_shim[1].second == "nvnative");

    const auto p_venus = NvidiaSupport::mode_properties(NvidiaDriverMode::Venus, true, 0.0);
    CHECK(p_venus[0].second == "virtio" && p_venus[3].second == "/dev/venus/venus.sock");

    const auto p_sw = NvidiaSupport::mode_properties(NvidiaDriverMode::Software, false, 240.0);
    CHECK(p_sw.size() == 2U && p_sw[1].second == "swiftshader");

    // 5. Render node lookup strictly by PCI 0x10de flag
    HostProbeReport h;
    h.gpus.push_back({.render_node = "/dev/dri/renderD128", .vendor_id = "0x8086", .device_id = "0x1", .vendor_name = "intel", .is_nvidia = false});
    h.gpus.push_back({.render_node = "/dev/dri/renderD129", .vendor_id = "0x10de", .device_id = "0x2", .vendor_name = "nvidia", .is_nvidia = true});
    CHECK(NvidiaSupport::find_render_node(h) == "/dev/dri/renderD129");
    return 0;
}

} // namespace

int main() {
    if (test_parcel() != 0) return 1;
    if (test_binder_live() != 0) return 1;
    if (test_binder_client_open_live() != 0) return 1;
    if (test_config_and_lxc_gen() != 0) return 1;
    if (test_docker_and_probe() != 0) return 1;
    if (test_providers_and_adb() != 0) return 1;
    if (test_sha256_and_image_store() != 0) return 1;
    if (test_proc_and_init_services() != 0) return 1;
    if (test_ota_mount_sm_and_apk() != 0) return 1;
    if (test_adb_seccomp_desktop_and_elf() != 0) return 1;
    if (test_net_props_compat_and_bridges() != 0) return 1;
    if (test_doctor_registry_shim_and_session() != 0) return 1;
    if (test_host_services_cpu_window_and_device_proto() != 0) return 1;
    if (test_dbus_extras_upgrader_and_timing() != 0) return 1;
    if (test_manifest_hwc_audio_and_gamepad() != 0) return 1;
    if (test_dispatcher_sleep_netproto_and_bionic_dlopen() != 0) return 1;
    if (test_dns_server_binder_server_and_docker_coexist() != 0) return 1;
    if (test_dhcp_registrar_boot_compat_and_clipboard() != 0) return 1;
    if (test_snapshots_wifi_nested_ratelimit_and_sm() != 0) return 1;
    if (test_webui_api_actions() != 0) return 1;
    if (test_nvidia_support() != 0) return 1;
    if (test_control_server_unix_roundtrip() != 0) return 1;
    std::cout << "All tests passed (" << g_passed << " checks)\n";
    return 0;
}
