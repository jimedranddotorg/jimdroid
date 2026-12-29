#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct NestedContainerReport {
    bool running_in_container = false;
    std::string runtime_hint; // docker | podman | lxc | systemd-nspawn | host
    bool binder_or_minder_present = false;
    std::string binder_device;
    bool has_dri = false;
    bool has_net_admin_cap = false;
    bool has_sys_admin_cap = false;
    bool nested_ready = false;
    std::vector<std::string> findings;
    std::vector<std::string> recommended_docker_args;
    std::vector<std::string> recommended_podman_args;
};

// Detects when Jimdroid itself is running inside Docker/Podman/LXC and verifies
// whether the host passed binder/minder + required devices through.
class NestedContainer {
public:
    [[nodiscard]] static NestedContainerReport inspect();
    [[nodiscard]] static std::string format_text(const NestedContainerReport& r);
    [[nodiscard]] static std::string to_json(const NestedContainerReport& r);
    [[nodiscard]] static bool has_capability_bit(const std::string& status_text, std::uint32_t cap_bit) noexcept;
};

} // namespace jimdroid
