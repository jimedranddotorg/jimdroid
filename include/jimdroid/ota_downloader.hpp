#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct OtaEntry {
    std::string filename;
    std::string url;
    std::string sha256;
    std::string version;
    std::int64_t datetime = 0;
};

class OtaDownloader {
public:
    // Parses a Waydroid/Lapis OTA JSON payload ("response": [{...}]).
    [[nodiscard]] static std::vector<OtaEntry> parse_manifest_json(const std::string& json);

    // Fetches a URL to dest_path using curl with resume (-C -) and retries.
    [[nodiscard]] static OpResult download_file(const std::string& url,
                                                const std::string& dest_path,
                                                const std::string& expected_sha256 = {});
};

} // namespace jimdroid
