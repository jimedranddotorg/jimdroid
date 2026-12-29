#include "jimdroid/rootfs_mount.hpp"

#include "jimdroid/proc.hpp"

#include <algorithm>
#include <filesystem>

namespace jimdroid {

MountPlan RootfsMount::build_plan(const std::string& container_dir,
                                  const std::string& system_img,
                                  const std::string& vendor_img,
                                  bool use_overlayfs) {
    MountPlan plan;
    const std::string rootfs = container_dir + "/rootfs";
    const std::string vendor_target = rootfs + "/vendor";

    if (!use_overlayfs) {
        plan.mount_commands.push_back({"mount", "-o", "loop,ro", system_img, rootfs});
        plan.mount_commands.push_back({"mount", "-o", "loop,ro", vendor_img, vendor_target});
        plan.umount_commands.push_back({"umount", vendor_target});
        plan.umount_commands.push_back({"umount", rootfs});
        return plan;
    }

    const std::string sys_lower = container_dir + "/lower/system";
    const std::string ven_lower = container_dir + "/lower/vendor";
    const std::string sys_upper = container_dir + "/overlay/system/upper";
    const std::string sys_work = container_dir + "/overlay/system/work";
    const std::string ven_upper = container_dir + "/overlay/vendor/upper";
    const std::string ven_work = container_dir + "/overlay/vendor/work";

    plan.mount_commands.push_back({"mount", "-o", "loop,ro", system_img, sys_lower});
    plan.mount_commands.push_back({
        "mount", "-t", "overlay", "overlay",
        "-o", "lowerdir=" + sys_lower + ",upperdir=" + sys_upper + ",workdir=" + sys_work,
        rootfs,
    });
    plan.mount_commands.push_back({"mount", "-o", "loop,ro", vendor_img, ven_lower});
    plan.mount_commands.push_back({
        "mount", "-t", "overlay", "overlay",
        "-o", "lowerdir=" + ven_lower + ",upperdir=" + ven_upper + ",workdir=" + ven_work,
        vendor_target,
    });

    plan.umount_commands.push_back({"umount", vendor_target});
    plan.umount_commands.push_back({"umount", ven_lower});
    plan.umount_commands.push_back({"umount", rootfs});
    plan.umount_commands.push_back({"umount", sys_lower});
    return plan;
}

OpResult RootfsMount::apply(const MountPlan& plan) {
    std::error_code ec;
    for (const auto& cmd : plan.mount_commands) {
        if (!cmd.empty()) {
            std::filesystem::create_directories(cmd.back(), ec);
        }
        const auto pr = Proc::run(cmd);
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "mount failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
    }
    return {true, "mount plan applied (" + std::to_string(plan.mount_commands.size()) + " steps)"};
}

OpResult RootfsMount::teardown(const MountPlan& plan) {
    for (const auto& cmd : plan.umount_commands) {
        const auto pr = Proc::run(cmd);
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "umount failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
    }
    return {true, "unmount plan completed (" + std::to_string(plan.umount_commands.size()) + " steps)"};
}

} // namespace jimdroid
