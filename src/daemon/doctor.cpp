#include "jimdroid/doctor.hpp"

#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/nvidia_support.hpp"
#include "jimdroid/proc.hpp"

#include <sstream>

namespace jimdroid {

namespace {

void add_check(DoctorReport& r, std::string name, CheckLevel lvl, std::string detail, std::string hint = {}) {
    if (lvl == CheckLevel::Ok) ++r.ok_count;
    else if (lvl == CheckLevel::Warn) ++r.warn_count;
    else ++r.fail_count;
    r.checks.push_back({std::move(name), lvl, std::move(detail), std::move(hint)});
}

std::string_view level_str(CheckLevel l) {
    switch (l) {
        case CheckLevel::Ok: return "ok";
        case CheckLevel::Warn: return "warn";
        case CheckLevel::Fail: return "fail";
    }
    return "ok";
}

std::string json_esc(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else out.push_back(c);
    }
    return out;
}

} // namespace

DoctorReport Doctor::run(const GlobalConfig& cfg) {
    DoctorReport r;
    const auto host = HostProbe::run();
    const auto docker = DockerCoexist::inspect(cfg.firewall, cfg.bridge_name);

    // 1. Binder / Minder
    BinderAllocation alloc;
    const auto bres = BinderAllocator::allocate("default", cfg.binder_mode, alloc);
    if (alloc.mode != BinderMode::None && bres.ok) {
        add_check(r, "binder", CheckLevel::Ok,
                  std::string(to_string(alloc.mode)) + " (proto=" + std::to_string(alloc.protocol_version) + ")");
    } else if (alloc.mode != BinderMode::None) {
        add_check(r, "binder", CheckLevel::Warn, bres.message, "Check /dev/minder or /dev/binderfs permissions");
    } else {
        add_check(r, "binder", CheckLevel::Fail, "no Minder, binderfs, or legacy binder found",
                  "Install Minder or enable binderfs in kernel; compat mode can still run non-binder apps");
    }

    // 2. Init & Container runtimes
    const bool has_lxc = !Proc::find_in_path("lxc-start").empty();
    const bool has_nspawn = host.is_systemd && !Proc::find_in_path("systemd-nspawn").empty();
    if (has_lxc) {
        add_check(r, "runtime.lxc", CheckLevel::Ok, "lxc-start available");
    } else {
        add_check(r, "runtime.lxc", CheckLevel::Warn, "lxc-start not found", "Install lxc package for LXC backend");
    }
    if (!host.is_systemd) {
        add_check(r, "runtime.nspawn", CheckLevel::Ok, "disabled on non-systemd init (" + host.init_system + ")");
    } else if (has_nspawn) {
        add_check(r, "runtime.nspawn", CheckLevel::Ok, "systemd-nspawn available");
    } else {
        add_check(r, "runtime.nspawn", CheckLevel::Warn, "systemd-nspawn not found", "Install systemd-container / systemd");
    }

    // 3. Docker coexistence & firewall tools
    if (docker.docker_detected) {
        add_check(r, "docker", CheckLevel::Warn, "Docker daemon detected",
                  "Apply `jimdroid docker-rules` (DOCKER-USER / nftables forward hook)");
    } else {
        add_check(r, "docker", CheckLevel::Ok, "Docker not detected (no firewall conflicts)");
    }

    if (!docker.nft_path.empty() || !docker.iptables_path.empty()) {
        add_check(r, "firewall", CheckLevel::Ok,
                  !docker.nft_path.empty() ? ("nft at " + docker.nft_path) : ("iptables at " + docker.iptables_path));
    } else {
        add_check(r, "firewall", CheckLevel::Warn, "neither nft nor iptables found in PATH",
                  "Install nftables (preferred) or iptables for NAT/bridge rules");
    }

    // 4. cgroup v2
    add_check(r, "cgroup_v2", docker.cgroup_v2 ? CheckLevel::Ok : CheckLevel::Warn,
              docker.cgroup_v2 ? "unified cgroup v2 active" : "cgroup v2 not detected",
              docker.cgroup_v2 ? "" : "Resource limits require cgroup v2");

    // 5. GPU / VM / NVIDIA check
    if (host.is_vm) {
        add_check(r, "gpu", CheckLevel::Warn, "VM detected (" + host.vm_vendor + "); software rendering recommended");
    } else if (host.gpus.empty()) {
        add_check(r, "gpu", CheckLevel::Warn, "no /dev/dri/renderD* node; software rendering fallback");
    } else if (host.has_nvidia) {
        const auto nv = NvidiaSupport::inspect(host, cfg.nvidia_mode, cfg.nvidia_native_gl);
        const bool ok_nv = (nv.selected_mode == NvidiaDriverMode::NvidiaProlapse ||
                            nv.selected_mode == NvidiaDriverMode::GlibcShim) &&
                           nv.drm_modeset_enabled;
        add_check(r, "gpu.nvidia", ok_nv ? CheckLevel::Ok : CheckLevel::Warn,
                  "mode=" + std::string(NvidiaSupport::to_string(nv.selected_mode)) +
                      (nv.driver_version.empty() ? "" : (" driver=" + nv.driver_version)) +
                      (nv.drm_modeset_enabled ? " modeset=1" : " modeset=0"),
                  nv.drm_modeset_enabled ? "" : "Enable nvidia-drm.modeset=1 or use software rendering");
    } else {
        add_check(r, "gpu", CheckLevel::Ok, std::to_string(host.gpus.size()) + " render node(s) (hardware GLES/Vulkan)");
    }

    // 6. Display & audio
    if (host.has_wayland) add_check(r, "display", CheckLevel::Ok, "Wayland session active");
    else if (host.has_x11) add_check(r, "display", CheckLevel::Warn, "X11 only (Cage/nested Wayland recommended)");
    else add_check(r, "display", CheckLevel::Warn, "headless (no Wayland/X11); WebUI/WebRTC mode ready");

    if (host.has_pipewire) add_check(r, "audio", CheckLevel::Ok, "PipeWire socket active");
    else if (host.has_pulseaudio) add_check(r, "audio", CheckLevel::Ok, "PulseAudio socket active (fallback)");
    else add_check(r, "audio", CheckLevel::Warn, "no PipeWire/PulseAudio socket found");

    // 7. Hardware bridges (Camera, WLAN, Bluetooth) & ADB
    add_check(r, "camera", !host.cameras.empty() ? CheckLevel::Ok : CheckLevel::Warn,
              !host.cameras.empty() ? (std::to_string(host.cameras.size()) + " V4L2 device(s)") : "none (mock fallback)");
    add_check(r, "wlan", !host.wlan_ifaces.empty() ? CheckLevel::Ok : CheckLevel::Warn,
              !host.wlan_ifaces.empty() ? (std::to_string(host.wlan_ifaces.size()) + " WLAN iface(s)") : "Ethernet only");
    add_check(r, "adb", host.has_adb ? CheckLevel::Ok : CheckLevel::Warn,
              host.has_adb ? "adb available (default ports 5505/5005)" : "adb not found in PATH",
              host.has_adb ? "" : "Install android-tools / platform-tools for IDE/ADE debugging");

    return r;
}

std::string Doctor::format_text(const DoctorReport& r) {
    std::ostringstream o;
    o << "Jimdroid Doctor\n";
    for (const auto& c : r.checks) {
        o << "  [" << level_str(c.level) << "] " << c.name << ": " << c.detail << '\n';
        if (!c.hint.empty()) {
            o << "         hint: " << c.hint << '\n';
        }
    }
    o << "Summary: " << r.ok_count << " ok, " << r.warn_count << " warn, " << r.fail_count << " fail\n";
    return o.str();
}

std::string Doctor::to_json(const DoctorReport& r) {
    std::ostringstream o;
    o << "{\"ok\":" << r.ok_count << ",\"warn\":" << r.warn_count << ",\"fail\":" << r.fail_count << ",\"checks\":[";
    for (std::size_t i = 0; i < r.checks.size(); ++i) {
        if (i) o << ',';
        const auto& c = r.checks[i];
        o << "{\"name\":\"" << json_esc(c.name)
          << "\",\"level\":\"" << level_str(c.level)
          << "\",\"detail\":\"" << json_esc(c.detail)
          << "\",\"hint\":\"" << json_esc(c.hint) << "\"}";
    }
    o << "]}";
    return o.str();
}

} // namespace jimdroid
