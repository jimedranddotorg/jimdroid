#pragma once

#include <string>
#include <string_view>

namespace jimdroid {

enum class BinderMode {
    Auto,
    Minder,
    Binderfs,
    Legacy,
    None,
};

constexpr std::string_view to_string(BinderMode mode) noexcept {
    switch (mode) {
        case BinderMode::Auto:
            return "auto";
        case BinderMode::Minder:
            return "minder";
        case BinderMode::Binderfs:
            return "binderfs";
        case BinderMode::Legacy:
            return "legacy";
        case BinderMode::None:
            return "none";
    }
    return "unknown";
}

struct BinderNodes {
    std::string binder;
    std::string hwbinder;
    std::string vndbinder;
};

class BinderDetector {
public:
    // Priority: Minder -> binderfs -> legacy /dev/binder*
    [[nodiscard]] static BinderMode detect(BinderMode override_mode = BinderMode::Auto);
    [[nodiscard]] static BinderNodes make_container_nodes(const std::string& container_id);
};

} // namespace jimdroid
