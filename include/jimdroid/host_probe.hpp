#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct GpuDevice {
    std::string render_node; // e.g. /dev/dri/renderD128
    std::string vendor_id;   // e.g. 0x10de, 0x1002, 0x8086
    std::string device_id;
    std::string vendor_name; // nvidia | amd | intel | virtio | unknown
    bool is_nvidia = false;
};

struct HostProbeReport {
    std::string init_system;      // systemd | openrc | runit | s6 | dinit | unknown
    bool is_systemd = false;
    bool is_vm = false;
    std::string vm_vendor;        // e.g. QEMU, VMware, VirtualBox
    bool has_nvidia = false;
    std::string recommended_gpu_mode; // hardware | software
    std::string recommended_backend;  // lxc | nspawn | compat
    std::vector<GpuDevice> gpus;
    std::vector<std::string> cameras;     // /dev/video*
    std::vector<std::string> wlan_ifaces; // wireless network interfaces
    std::vector<std::string> bt_adapters; // hci*
    bool has_wayland = false;
    bool has_x11 = false;
    bool has_pipewire = false;
    bool has_pulseaudio = false;
    bool has_adb = false;
    std::string kernel_release;
    std::string arch;
};

class HostProbe {
public:
    [[nodiscard]] static HostProbeReport run();
    [[nodiscard]] static std::string to_json(const HostProbeReport& report);
};

} // namespace jimdroid
