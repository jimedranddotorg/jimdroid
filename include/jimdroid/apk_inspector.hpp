#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct ApkReport {
    bool valid_zip = false;
    bool has_manifest = false;
    std::uint32_t entry_count = 0;
    std::uint32_t dex_count = 0;
    std::uint32_t native_lib_count = 0;
    std::vector<std::string> abis;       // e.g. arm64-v8a, armeabi-v7a, x86_64, x86
    std::string compat_hint;             // native-x86_64 | needs-arm-translation | pure-dex | invalid
    std::string error;
};

class ApkInspector {
public:
    // Pure C++20 ZIP Central Directory parser tailored for Android .apk files.
    [[nodiscard]] static ApkReport inspect_file(const std::string& apk_path,
                                                const std::string& host_arch = "x86_64");
};

} // namespace jimdroid
