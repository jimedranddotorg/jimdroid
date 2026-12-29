#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace jimdroid {

struct ExtraSource {
    std::string android_major; // "11" | "13"
    std::string url;
    std::string md5;
    std::string archive_prefix;
};

struct ExtraSpec {
    std::string id; // libndk | libhoudini
    std::string description;
    std::vector<ExtraSource> sources;
    std::map<std::string, std::string> props;
    std::string init_rc;
};

class ExtrasManager {
public:
    [[nodiscard]] static std::vector<ExtraSpec> catalog();
    [[nodiscard]] static bool find(std::string_view id, ExtraSpec& out);
    [[nodiscard]] static bool find_source(const ExtraSpec& spec,
                                          std::string_view android_major,
                                          ExtraSource& out);
    [[nodiscard]] static std::string format_props(const ExtraSpec& spec);
};

} // namespace jimdroid
