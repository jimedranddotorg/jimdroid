#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace jimdroid {

struct ImageProviderInfo {
    std::string id;
    bool has_live_ota = false;
    std::string system_ota;
    std::string vendor_ota;
    std::string notes;
};

class ImageProviders {
public:
    [[nodiscard]] static std::vector<ImageProviderInfo> all();
    [[nodiscard]] static bool find(std::string_view id, ImageProviderInfo& out);
};

} // namespace jimdroid
