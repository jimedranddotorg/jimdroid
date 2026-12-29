#pragma once

#include "jimdroid/config.hpp"
#include "jimdroid/host_probe.hpp"

#include <string>
#include <vector>

namespace jimdroid {

struct BridgeStatus {
    std::string name;      // camera | wifi | bluetooth | mic | gps | sensors | clipboard | notifications | usb
    bool available = false;
    bool required = false;
    std::string backend;   // v4l2 | pipewire | bluez | geoclue2 | iio | host-wlan | ethernet | mock
    std::string detail;
    std::vector<std::string> device_nodes;
};

struct HardwareBridgePlan {
    std::vector<BridgeStatus> bridges;
    std::vector<std::string> lxc_mount_entries;
    std::vector<std::string> nspawn_bind_args;
};

class HardwareBridges {
public:
    [[nodiscard]] static HardwareBridgePlan plan(const HostProbeReport& host,
                                                 const ContainerInstance& inst);
    [[nodiscard]] static std::string to_json(const HardwareBridgePlan& plan);
};

} // namespace jimdroid
