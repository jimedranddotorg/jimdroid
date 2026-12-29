#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <string>
#include <vector>

namespace jimdroid {

struct MountPlan {
    std::vector<std::vector<std::string>> mount_commands;
    std::vector<std::vector<std::string>> umount_commands;
};

class RootfsMount {
public:
    // Builds real mount/umount argv plans for system.img + vendor.img with optional OverlayFS.
    [[nodiscard]] static MountPlan build_plan(const std::string& container_dir,
                                              const std::string& system_img,
                                              const std::string& vendor_img,
                                              bool use_overlayfs);

    // Executes the mount plan (requires root / CAP_SYS_ADMIN).
    [[nodiscard]] static OpResult apply(const MountPlan& plan);
    [[nodiscard]] static OpResult teardown(const MountPlan& plan);
};

} // namespace jimdroid
