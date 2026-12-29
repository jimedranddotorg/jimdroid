#include "jimdroid/hwc_layer.hpp"

#include "jimdroid/host_services.hpp"

#include <cctype>

namespace jimdroid {

ParsedHwcLayer HwcLayerParser::parse(std::string_view layer_name) {
    ParsedHwcLayer out;
    out.raw_name = std::string(layer_name);
    if (layer_name.rfind("TID:", 0) != 0) {
        return out;
    }
    const auto hash = layer_name.find('#', 4);
    if (hash == std::string_view::npos || hash == 4) {
        return out;
    }
    std::uint32_t id = 0;
    for (std::size_t i = 4; i < hash; ++i) {
        const unsigned char c = static_cast<unsigned char>(layer_name[i]);
        if (!std::isdigit(c)) return out;
        id = id * 10U + static_cast<std::uint32_t>(c - '0');
    }
    out.is_app_layer = true;
    out.task_id = id;
    out.rest = std::string(layer_name.substr(hash + 1));
    return out;
}

std::string HwcLayerParser::resolve_wayland_app_id(std::string_view layer_name,
                                                   std::string_view package_name) {
    const auto parsed = parse(layer_name);
    if (parsed.is_app_layer && !package_name.empty()) {
        return HostServices::app_id(package_name);
    }
    return std::string(HostServices::kFullUiAppId);
}

} // namespace jimdroid
