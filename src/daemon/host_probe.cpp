#include "jimdroid/host_probe.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <sys/utsname.h>

namespace jimdroid {

namespace {

namespace fs = std::filesystem;

std::string read_trimmed_line(const fs::path& p) {
    std::ifstream in(p);
    if (!in.is_open()) return {};
    std::string line;
    std::getline(in, line);
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r' || line.back() == ' ')) {
        line.pop_back();
    }
    return line;
}

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

std::string vendor_name_for(const std::string& hex) {
    const auto v = to_lower(hex);
    if (v == "0x10de") return "nvidia";
    if (v == "0x1002" || v == "0x1022") return "amd";
    if (v == "0x8086") return "intel";
    if (v == "0x1af4") return "virtio";
    if (v == "0x15ad") return "vmware";
    if (v == "0x80ee") return "virtualbox";
    return "unknown";
}

bool command_exists(const std::string& name) {
    const char* path_env = std::getenv("PATH");
    std::string paths = path_env ? path_env : "/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin";
    std::istringstream iss(paths);
    std::string dir;
    std::error_code ec;
    while (std::getline(iss, dir, ':')) {
        if (dir.empty()) continue;
        if (fs::exists(fs::path(dir) / name, ec)) {
            return true;
        }
    }
    return false;
}

std::string detect_init_system() {
    std::error_code ec;
    if (fs::exists("/run/systemd/system", ec)) return "systemd";
    if (fs::exists("/run/openrc", ec)) return "openrc";
    if (fs::exists("/run/runit", ec) || fs::exists("/etc/runit", ec)) return "runit";
    if (fs::exists("/run/s6", ec) || fs::exists("/etc/s6", ec)) return "s6";
    if (fs::exists("/run/dinit", ec) || fs::exists("/etc/dinit.d", ec)) return "dinit";
    return "unknown";
}

} // namespace

HostProbeReport HostProbe::run() {
    HostProbeReport r;
    std::error_code ec;

    struct utsname uts {};
    if (::uname(&uts) == 0) {
        r.kernel_release = uts.release;
        r.arch = uts.machine;
    }

    r.init_system = detect_init_system();
    r.is_systemd = (r.init_system == "systemd");

    // VM / hypervisor detection via DMI
    const std::string sys_vendor = read_trimmed_line("/sys/class/dmi/id/sys_vendor");
    const std::string product = read_trimmed_line("/sys/class/dmi/id/product_name");
    const std::string combined = to_lower(sys_vendor + " " + product);
    for (const char* marker : {"qemu", "kvm", "vmware", "virtualbox", "innotek", "microsoft corporation", "xen", "bochs", "bhyve"}) {
        if (combined.find(marker) != std::string::npos) {
            r.is_vm = true;
            r.vm_vendor = sys_vendor.empty() ? product : sys_vendor;
            break;
        }
    }

    // DRM render nodes
    if (fs::is_directory("/dev/dri", ec)) {
        for (const auto& entry : fs::directory_iterator("/dev/dri", ec)) {
            const std::string name = entry.path().filename().string();
            if (name.rfind("renderD", 0) != 0) continue;
            GpuDevice gpu;
            gpu.render_node = entry.path().string();
            const fs::path sysfs = fs::path("/sys/class/drm") / name / "device";
            gpu.vendor_id = read_trimmed_line(sysfs / "vendor");
            gpu.device_id = read_trimmed_line(sysfs / "device");
            gpu.vendor_name = vendor_name_for(gpu.vendor_id);
            gpu.is_nvidia = (gpu.vendor_name == "nvidia");
            if (gpu.is_nvidia) r.has_nvidia = true;
            r.gpus.push_back(std::move(gpu));
        }
    }
    if (fs::exists("/proc/driver/nvidia/version", ec) || fs::exists("/dev/nvidia0", ec)) {
        r.has_nvidia = true;
    }

    // Software fallback on VM or when no GPU is present
    r.recommended_gpu_mode = (r.is_vm || r.gpus.empty()) ? "software" : "hardware";

    // Recommended runtime backend
    if (r.is_systemd && command_exists("lxc-start")) {
        r.recommended_backend = "lxc";
    } else if (r.is_systemd && command_exists("systemd-nspawn")) {
        r.recommended_backend = "nspawn";
    } else if (command_exists("lxc-start")) {
        r.recommended_backend = "lxc";
    } else {
        r.recommended_backend = "compat";
    }

    // V4L2 cameras
    if (fs::is_directory("/dev", ec)) {
        for (const auto& entry : fs::directory_iterator("/dev", ec)) {
            const std::string name = entry.path().filename().string();
            if (name.rfind("video", 0) == 0) {
                r.cameras.push_back(entry.path().string());
            }
        }
        std::sort(r.cameras.begin(), r.cameras.end());
    }

    // Wireless interfaces
    if (fs::is_directory("/sys/class/net", ec)) {
        for (const auto& entry : fs::directory_iterator("/sys/class/net", ec)) {
            if (fs::exists(entry.path() / "wireless", ec) || fs::exists(entry.path() / "phy80211", ec)) {
                r.wlan_ifaces.push_back(entry.path().filename().string());
            }
        }
        std::sort(r.wlan_ifaces.begin(), r.wlan_ifaces.end());
    }

    // Bluetooth adapters
    if (fs::is_directory("/sys/class/bluetooth", ec)) {
        for (const auto& entry : fs::directory_iterator("/sys/class/bluetooth", ec)) {
            r.bt_adapters.push_back(entry.path().filename().string());
        }
        std::sort(r.bt_adapters.begin(), r.bt_adapters.end());
    }

    // Display & audio session sockets
    const char* wayland_disp = std::getenv("WAYLAND_DISPLAY");
    const char* x11_disp = std::getenv("DISPLAY");
    const char* xdg_rt = std::getenv("XDG_RUNTIME_DIR");
    r.has_wayland = (wayland_disp && *wayland_disp);
    r.has_x11 = (x11_disp && *x11_disp);
    if (xdg_rt && *xdg_rt) {
        r.has_pipewire = fs::exists(fs::path(xdg_rt) / "pipewire-0", ec);
        r.has_pulseaudio = fs::exists(fs::path(xdg_rt) / "pulse" / "native", ec);
    }
    r.has_adb = command_exists("adb");

    return r;
}

std::string HostProbe::to_json(const HostProbeReport& r) {
    std::ostringstream o;
    o << "{"
      << "\"init_system\":\"" << json_escape(r.init_system) << "\","
      << "\"is_systemd\":" << (r.is_systemd ? "true" : "false") << ","
      << "\"is_vm\":" << (r.is_vm ? "true" : "false") << ","
      << "\"vm_vendor\":\"" << json_escape(r.vm_vendor) << "\","
      << "\"has_nvidia\":" << (r.has_nvidia ? "true" : "false") << ","
      << "\"recommended_gpu_mode\":\"" << json_escape(r.recommended_gpu_mode) << "\","
      << "\"recommended_backend\":\"" << json_escape(r.recommended_backend) << "\","
      << "\"kernel_release\":\"" << json_escape(r.kernel_release) << "\","
      << "\"arch\":\"" << json_escape(r.arch) << "\","
      << "\"has_wayland\":" << (r.has_wayland ? "true" : "false") << ","
      << "\"has_x11\":" << (r.has_x11 ? "true" : "false") << ","
      << "\"has_pipewire\":" << (r.has_pipewire ? "true" : "false") << ","
      << "\"has_pulseaudio\":" << (r.has_pulseaudio ? "true" : "false") << ","
      << "\"has_adb\":" << (r.has_adb ? "true" : "false") << ","
      << "\"gpus\":[";
    for (std::size_t i = 0; i < r.gpus.size(); ++i) {
        if (i) o << ',';
        const auto& g = r.gpus[i];
        o << "{\"render_node\":\"" << json_escape(g.render_node)
          << "\",\"vendor_id\":\"" << json_escape(g.vendor_id)
          << "\",\"device_id\":\"" << json_escape(g.device_id)
          << "\",\"vendor_name\":\"" << json_escape(g.vendor_name)
          << "\",\"is_nvidia\":" << (g.is_nvidia ? "true" : "false") << "}";
    }
    o << "],\"cameras\":[";
    for (std::size_t i = 0; i < r.cameras.size(); ++i) {
        if (i) o << ',';
        o << '"' << json_escape(r.cameras[i]) << '"';
    }
    o << "],\"wlan_ifaces\":[";
    for (std::size_t i = 0; i < r.wlan_ifaces.size(); ++i) {
        if (i) o << ',';
        o << '"' << json_escape(r.wlan_ifaces[i]) << '"';
    }
    o << "],\"bt_adapters\":[";
    for (std::size_t i = 0; i < r.bt_adapters.size(); ++i) {
        if (i) o << ',';
        o << '"' << json_escape(r.bt_adapters[i]) << '"';
    }
    o << "]}";
    return o.str();
}

} // namespace jimdroid
