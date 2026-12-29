#include "jimdroid/elf_scanner.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <elf.h>
#include <fstream>

namespace jimdroid {

namespace {

std::string arch_name(std::uint16_t machine) {
    switch (machine) {
        case EM_X86_64: return "x86_64";
        case EM_386: return "x86";
        case EM_AARCH64: return "arm64";
        case EM_ARM: return "arm";
        default: return "unknown";
    }
}

void classify_libc(ElfReport& r) {
    bool has_bionic = false;
    bool has_glibc = false;
    bool has_musl = false;
    for (const auto& n : r.needed) {
        if (n == "libc.so" || n == "liblog.so" || n == "libandroid.so") has_bionic = true;
        if (n == "libc.so.6" || n.rfind("ld-linux", 0) == 0) has_glibc = true;
        if (n.rfind("libc.musl", 0) == 0) has_musl = true;
    }
    if (has_glibc) r.libc_kind = "glibc";
    else if (has_musl) r.libc_kind = "musl";
    else if (has_bionic) r.libc_kind = "bionic";
    else r.libc_kind = "static-or-none";
}

} // namespace

ElfReport ElfScanner::scan_bytes(const std::vector<std::uint8_t>& b) {
    ElfReport r;
    if (b.size() < EI_NIDENT || b[0] != ELFMAG0 || b[1] != ELFMAG1 || b[2] != ELFMAG2 || b[3] != ELFMAG3) {
        r.error = "not an ELF file";
        return r;
    }
    const std::uint8_t elf_class = b[EI_CLASS];
    const std::uint8_t elf_data = b[EI_DATA];
    r.is_64bit = (elf_class == ELFCLASS64);
    r.is_little_endian = (elf_data == ELFDATA2LSB);
    if (!r.is_little_endian || (elf_class != ELFCLASS64 && elf_class != ELFCLASS32)) {
        r.error = "unsupported ELF class or endianness";
        return r;
    }

    if (r.is_64bit) {
        if (b.size() < sizeof(Elf64_Ehdr)) {
            r.error = "truncated ELF64 header";
            return r;
        }
        Elf64_Ehdr eh{};
        std::memcpy(&eh, b.data(), sizeof(eh));
        r.valid = true;
        r.machine = eh.e_machine;
        r.arch = arch_name(eh.e_machine);

        // Locate PT_DYNAMIC program header and map virtual addresses to file offsets via PT_LOAD.
        std::vector<Elf64_Phdr> loads;
        const Elf64_Phdr* dyn_ph = nullptr;
        std::vector<Elf64_Phdr> phdrs(eh.e_phnum);
        if (eh.e_phoff + static_cast<std::uint64_t>(eh.e_phnum) * sizeof(Elf64_Phdr) <= b.size()) {
            for (std::uint16_t i = 0; i < eh.e_phnum; ++i) {
                std::memcpy(&phdrs[i], b.data() + eh.e_phoff + i * sizeof(Elf64_Phdr), sizeof(Elf64_Phdr));
                if (phdrs[i].p_type == PT_LOAD) loads.push_back(phdrs[i]);
                if (phdrs[i].p_type == PT_DYNAMIC) dyn_ph = &phdrs[i];
            }
        }

        auto vaddr_to_off = [&](std::uint64_t va, std::uint64_t& off_out) -> bool {
            for (const auto& lp : loads) {
                if (va >= lp.p_vaddr && va < lp.p_vaddr + lp.p_filesz) {
                    off_out = lp.p_offset + (va - lp.p_vaddr);
                    return true;
                }
            }
            return false;
        };

        if (dyn_ph && dyn_ph->p_offset + dyn_ph->p_filesz <= b.size()) {
            std::uint64_t strtab_va = 0;
            std::uint64_t strsz = 0;
            std::vector<std::uint64_t> needed_offs;

            for (std::uint64_t off = 0; off + sizeof(Elf64_Dyn) <= dyn_ph->p_filesz; off += sizeof(Elf64_Dyn)) {
                Elf64_Dyn d{};
                std::memcpy(&d, b.data() + dyn_ph->p_offset + off, sizeof(d));
                if (d.d_tag == DT_NULL) break;
                if (d.d_tag == DT_STRTAB) strtab_va = d.d_un.d_ptr;
                else if (d.d_tag == DT_STRSZ) strsz = d.d_un.d_val;
                else if (d.d_tag == DT_NEEDED) needed_offs.push_back(d.d_un.d_val);
            }

            std::uint64_t strtab_off = 0;
            if (strtab_va != 0 && vaddr_to_off(strtab_va, strtab_off) && strtab_off < b.size()) {
                const std::uint64_t max_len = (strsz > 0) ? std::min<std::uint64_t>(strsz, b.size() - strtab_off)
                                                          : (b.size() - strtab_off);
                for (std::uint64_t noff : needed_offs) {
                    if (noff >= max_len) continue;
                    const char* s = reinterpret_cast<const char*>(b.data() + strtab_off + noff);
                    const std::size_t n = ::strnlen(s, static_cast<std::size_t>(max_len - noff));
                    r.needed.emplace_back(s, n);
                }
            }
        }
    } else {
        if (b.size() < sizeof(Elf32_Ehdr)) {
            r.error = "truncated ELF32 header";
            return r;
        }
        Elf32_Ehdr eh{};
        std::memcpy(&eh, b.data(), sizeof(eh));
        r.valid = true;
        r.machine = eh.e_machine;
        r.arch = arch_name(eh.e_machine);
    }

    classify_libc(r);
    return r;
}

ElfReport ElfScanner::scan_file(const std::string& path) {
    ElfReport r;
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in.is_open()) {
        r.error = "cannot open ELF file: " + path;
        return r;
    }
    const auto sz = static_cast<std::size_t>(in.tellg());
    std::vector<std::uint8_t> bytes(sz);
    in.seekg(0, std::ios::beg);
    if (sz > 0) {
        in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(sz));
    }
    return scan_bytes(bytes);
}

} // namespace jimdroid
