#pragma once

#include <cstdint>
#include <string>

namespace jimdroid {

// Unified jimdroid-image.toml manifest contract shared with jimedranddotorg/uas.
struct ImageManifest {
    std::string provider = "jimdroid"; // waydroid | lapis | droidloom | jimdroid | local-custom
    int api_level = 34;
    std::string arch = "x86_64";
    std::string flavor = "vanilla-foss"; // vanilla-foss | microg | gapps-ready
    std::string form_factor = "pc";      // pc | phone | tablet | tv | automotive | wear | xr
    std::string version;                 // e.g. api34-261229-abc123
    std::string system_img = "system.img";
    std::string vendor_img = "vendor.img";
    std::string system_sha256;
    std::string vendor_sha256;
    std::string binder_mode = "auto"; // auto | minder | binderfs | legacy
};

class ImageManifestCodec {
public:
    [[nodiscard]] static std::string serialize_toml(const ImageManifest& m);
    [[nodiscard]] static bool parse_toml(const std::string& toml, ImageManifest& out, std::string& err);
    [[nodiscard]] static bool save_file(const std::string& path, const ImageManifest& m, std::string& err);
    [[nodiscard]] static bool load_file(const std::string& path, ImageManifest& out, std::string& err);
};

} // namespace jimdroid
