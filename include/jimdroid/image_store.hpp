#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace jimdroid {

struct ImageBundle {
    std::string provider;
    std::string system_img;
    std::string vendor_img;
    std::string system_sha256;
    std::string vendor_sha256;
    std::string manifest_path;
};

class Sha256 {
public:
    // Pure C++20 zero-dependency SHA-256 (FIPS 180-4).
    [[nodiscard]] static std::string hash_bytes(const std::uint8_t* data, std::size_t len);
    [[nodiscard]] static std::string hash_string(std::string_view text);
    [[nodiscard]] static bool hash_file(const std::string& path, std::string& hex_out, std::string& err);
};

class ImageStore {
public:
    // Validates local system.img + vendor.img and optional expected SHA-256 hashes.
    [[nodiscard]] static OpResult verify_bundle(const ImageBundle& bundle);

    // Builds the Waydroid/Lapis OTA JSON manifest URL for a given arch & channel type.
    [[nodiscard]] static std::string ota_manifest_url(std::string_view base_channel,
                                                      std::string_view device_codename,
                                                      std::string_view arch,
                                                      std::string_view flavor);
};

} // namespace jimdroid
