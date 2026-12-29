#include "jimdroid/binder.hpp"

#include <filesystem>

namespace jimdroid {

BinderMode BinderDetector::detect(BinderMode override_mode) {
    if (override_mode != BinderMode::Auto) {
        return override_mode;
    }

    namespace fs = std::filesystem;
    std::error_code ec;

    // 1. Minder (jimedranddotorg/minder)
    if (fs::exists("/dev/minder", ec) || fs::exists("/dev/minder-control", ec)) {
        return BinderMode::Minder;
    }

    // 2. Kernel binderfs
    if (fs::exists("/dev/binderfs/binder-control", ec)) {
        return BinderMode::Binderfs;
    }

    // 3. Legacy /dev/binder*
    if (fs::exists("/dev/binder", ec) || fs::exists("/dev/hwbinder", ec)) {
        return BinderMode::Legacy;
    }

    return BinderMode::None;
}

BinderNodes BinderDetector::make_container_nodes(const std::string& container_id) {
    return BinderNodes{
        .binder = "binder-" + container_id,
        .hwbinder = "hwbinder-" + container_id,
        .vndbinder = "vndbinder-" + container_id,
    };
}

} // namespace jimdroid
