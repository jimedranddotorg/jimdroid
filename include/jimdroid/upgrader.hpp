#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace jimdroid {

struct VersionTuple {
    int major = 0;
    int minor = 0;
    int patch = 0;

    auto operator<=>(const VersionTuple&) const noexcept = default;
    [[nodiscard]] static bool parse(std::string_view text, VersionTuple& out);
};

struct UpgradePlan {
    bool needs_permission_tighten = false;
    bool disable_auto_adb = false;
    bool fetch_images = true;
    std::vector<std::string> steps;
};

class Upgrader {
public:
    [[nodiscard]] static UpgradePlan build_plan(std::string_view old_tools_version,
                                                bool offline,
                                                bool preinstalled_image,
                                                bool was_running);
};

} // namespace jimdroid
