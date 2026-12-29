#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct ElfReport {
    bool valid = false;
    bool is_64bit = false;
    bool is_little_endian = true;
    std::uint16_t machine = 0;
    std::string arch;        // x86_64 | x86 | arm64 | arm | unknown
    std::string libc_kind;   // bionic | glibc | musl | static-or-none
    std::vector<std::string> needed;
    std::string error;
};

class ElfScanner {
public:
    // Pure C++20 ELF32/ELF64 dynamic dependency scanner (DT_NEEDED).
    [[nodiscard]] static ElfReport scan_file(const std::string& path);
    [[nodiscard]] static ElfReport scan_bytes(const std::vector<std::uint8_t>& bytes);
};

} // namespace jimdroid
