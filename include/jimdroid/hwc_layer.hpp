#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace jimdroid {

// Parses hwcomposer layer names emitted by Waydroid/Lapis images ("TID:<task>#<rest>").
struct ParsedHwcLayer {
    bool is_app_layer = false;
    std::uint32_t task_id = 0;
    std::string rest;
    std::string raw_name;
};

class HwcLayerParser {
public:
    [[nodiscard]] static ParsedHwcLayer parse(std::string_view layer_name);
    [[nodiscard]] static std::string resolve_wayland_app_id(std::string_view layer_name,
                                                            std::string_view package_name);
};

} // namespace jimdroid
