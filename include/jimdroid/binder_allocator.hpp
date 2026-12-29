#pragma once

#include "jimdroid/binder.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>

namespace jimdroid {

struct BinderAllocation {
    BinderMode mode = BinderMode::None;
    BinderNodes nodes;
    std::string control_device;
    std::int32_t protocol_version = -1;
    bool using_minder_uapi = false;
    bool device_accessible = false;
};

class BinderAllocator {
public:
    // Allocates or prepares per-instance binder nodes and probes the real kernel protocol version.
    [[nodiscard]] static OpResult allocate(const std::string& instance_id,
                                           BinderMode override_mode,
                                           BinderAllocation& out);

    // Invokes BINDER_CTL_ADD / MINDER_LINUX_IOCTL_CTL_ADD on a binderfs/minder control fd.
    [[nodiscard]] static OpResult add_node(int control_fd,
                                           const std::string& node_name,
                                           std::uint32_t& major_out,
                                           std::uint32_t& minor_out);

    // Queries BINDER_VERSION / MINDER_LINUX_IOCTL_VERSION from an open binder device fd.
    [[nodiscard]] static OpResult query_version(int device_fd, std::int32_t& version_out);
};

} // namespace jimdroid
