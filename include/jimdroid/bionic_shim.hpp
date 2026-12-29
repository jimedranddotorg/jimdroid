#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace jimdroid {

struct BionicSymbolEntry {
    std::string_view bionic_name;
    std::string_view host_target;
    std::string_view category; // libc | pthread | log | linker | property
    bool implemented = false;
};

class BionicShim {
public:
    // Clean-room table of Bionic symbols mapped to host glibc/musl equivalents.
    [[nodiscard]] static std::vector<BionicSymbolEntry> table();
    [[nodiscard]] static bool lookup(std::string_view symbol, BionicSymbolEntry& out);
    [[nodiscard]] static std::size_t implemented_count();
};

} // namespace jimdroid
