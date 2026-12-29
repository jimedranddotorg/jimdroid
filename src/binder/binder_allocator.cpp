#include "jimdroid/binder_allocator.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

#if __has_include("minder_uapi.h")
#include "minder_uapi.h"
#define JIMDROID_HAS_MINDER_UAPI 1
#else
#define JIMDROID_HAS_MINDER_UAPI 0
#endif

#if __has_include(<linux/android/binderfs.h>)
#include <linux/android/binderfs.h>
#define JIMDROID_HAS_BINDERFS_HEADER 1
#else
#define JIMDROID_HAS_BINDERFS_HEADER 0
#endif

namespace jimdroid {

OpResult BinderAllocator::query_version(int device_fd, std::int32_t& version_out) {
#if JIMDROID_HAS_MINDER_UAPI
    struct minder_version ver {};
    if (::ioctl(device_fd, MINDER_LINUX_IOCTL_VERSION, &ver) != 0) {
        return {false, std::string("MINDER_LINUX_IOCTL_VERSION failed: ") + std::strerror(errno)};
    }
    version_out = ver.protocol_version;
    return {true, "binder protocol version " + std::to_string(version_out)};
#else
    (void)device_fd;
    (void)version_out;
    return {false, "minder_uapi.h not available at compile time"};
#endif
}

OpResult BinderAllocator::add_node(int control_fd,
                                   const std::string& node_name,
                                   std::uint32_t& major_out,
                                   std::uint32_t& minor_out) {
    if (node_name.empty() || node_name.size() > 255) {
        return {false, "binder node name must be 1..255 bytes"};
    }
#if JIMDROID_HAS_MINDER_UAPI
    struct minder_binderfs_device dev {};
    std::memcpy(dev.name, node_name.data(), node_name.size());
    dev.name[node_name.size()] = '\0';
    if (::ioctl(control_fd, MINDER_LINUX_IOCTL_CTL_ADD, &dev) != 0) {
        return {false, std::string("CTL_ADD failed for '") + node_name + "': " + std::strerror(errno)};
    }
    major_out = dev.major;
    minor_out = dev.minor;
    return {true, "allocated " + node_name + " (" + std::to_string(dev.major) + ":" + std::to_string(dev.minor) + ")"};
#elif JIMDROID_HAS_BINDERFS_HEADER
    struct binderfs_device dev {};
    std::memcpy(dev.name, node_name.data(), node_name.size());
    dev.name[node_name.size()] = '\0';
    if (::ioctl(control_fd, BINDER_CTL_ADD, &dev) != 0) {
        return {false, std::string("BINDER_CTL_ADD failed for '") + node_name + "': " + std::strerror(errno)};
    }
    major_out = dev.major;
    minor_out = dev.minor;
    return {true, "allocated " + node_name + " (" + std::to_string(dev.major) + ":" + std::to_string(dev.minor) + ")"};
#else
    (void)control_fd;
    (void)major_out;
    (void)minor_out;
    return {false, "No minder_uapi.h or binderfs.h available at compile time"};
#endif
}

OpResult BinderAllocator::allocate(const std::string& instance_id,
                                   BinderMode override_mode,
                                   BinderAllocation& out) {
    out = BinderAllocation{};
    out.mode = BinderDetector::detect(override_mode);
    out.nodes = BinderDetector::make_container_nodes(instance_id);
#if JIMDROID_HAS_MINDER_UAPI
    out.using_minder_uapi = true;
#endif

    if (out.mode == BinderMode::Minder) {
        out.control_device = "/dev/minder";
        const int fd = ::open(out.control_device.c_str(), O_RDWR | O_CLOEXEC);
        if (fd < 0) {
            return {false, std::string("Unable to open /dev/minder: ") + std::strerror(errno)};
        }
        out.device_accessible = true;
        const auto ver_res = query_version(fd, out.protocol_version);
        ::close(fd);
        if (!ver_res.ok) {
            return {true, "Minder device openable (" + ver_res.message + ")"};
        }
        return {true, "Minder ready at /dev/minder (" + ver_res.message + ")"};
    }

    if (out.mode == BinderMode::Binderfs) {
        out.control_device = "/dev/binderfs/binder-control";
        const int fd = ::open(out.control_device.c_str(), O_RDWR | O_CLOEXEC);
        if (fd < 0) {
            return {false, std::string("Unable to open ") + out.control_device + ": " + std::strerror(errno)};
        }
        out.device_accessible = true;
        ::close(fd);
        return {true, "binderfs control device accessible for '" + instance_id + "'"};
    }

    if (out.mode == BinderMode::Legacy) {
        out.control_device = "/dev/binder";
        const int fd = ::open(out.control_device.c_str(), O_RDWR | O_CLOEXEC);
        if (fd >= 0) {
            out.device_accessible = true;
            (void)query_version(fd, out.protocol_version);
            ::close(fd);
            return {true, "Legacy /dev/binder accessible (protocol " + std::to_string(out.protocol_version) + ")"};
        }
        return {false, std::string("Legacy /dev/binder present but unreadable: ") + std::strerror(errno)};
    }

    return {false, "No Minder, binderfs, or legacy binder device detected"};
}

} // namespace jimdroid
