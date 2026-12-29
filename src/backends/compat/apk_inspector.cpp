#include "jimdroid/apk_inspector.hpp"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <vector>

namespace jimdroid {

namespace {

std::uint16_t read_u16_le(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>(p[0]) |
           static_cast<std::uint16_t>(static_cast<std::uint16_t>(p[1]) << 8);
}

std::uint32_t read_u32_le(const std::uint8_t* p) noexcept {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}

void add_unique(std::vector<std::string>& v, const std::string& item) {
    if (std::find(v.begin(), v.end(), item) == v.end()) {
        v.push_back(item);
    }
}

} // namespace

ApkReport ApkInspector::inspect_file(const std::string& apk_path, const std::string& host_arch) {
    ApkReport r;
    r.compat_hint = "invalid";

    std::ifstream in(apk_path, std::ios::binary | std::ios::ate);
    if (!in.is_open()) {
        r.error = "cannot open APK: " + apk_path;
        return r;
    }

    const auto file_size = static_cast<std::uint64_t>(in.tellg());
    if (file_size < 22) {
        r.error = "file too small to be a ZIP/APK";
        return r;
    }

    // Search backwards (up to 64 KiB + 22) for End-of-Central-Directory signature (0x06054b50).
    const std::size_t tail_len = static_cast<std::size_t>(std::min<std::uint64_t>(file_size, 65557ULL));
    std::vector<std::uint8_t> tail(tail_len);
    in.seekg(static_cast<std::streamoff>(file_size - tail_len), std::ios::beg);
    in.read(reinterpret_cast<char*>(tail.data()), static_cast<std::streamsize>(tail_len));

    std::size_t eocd_pos = std::string::npos;
    for (std::size_t i = tail_len - 22 + 1; i > 0; --i) {
        const std::size_t idx = i - 1;
        if (read_u32_le(tail.data() + idx) == 0x06054b50U) {
            eocd_pos = idx;
            break;
        }
    }
    if (eocd_pos == std::string::npos) {
        r.error = "ZIP EOCD signature not found";
        return r;
    }

    r.valid_zip = true;
    const std::uint16_t total_entries = read_u16_le(tail.data() + eocd_pos + 10);
    const std::uint32_t cd_size = read_u32_le(tail.data() + eocd_pos + 12);
    const std::uint32_t cd_offset = read_u32_le(tail.data() + eocd_pos + 16);
    if (static_cast<std::uint64_t>(cd_offset) + cd_size > file_size) {
        r.error = "corrupt central directory offset/size";
        r.valid_zip = false;
        return r;
    }

    std::vector<std::uint8_t> cd(cd_size);
    in.seekg(static_cast<std::streamoff>(cd_offset), std::ios::beg);
    in.read(reinterpret_cast<char*>(cd.data()), static_cast<std::streamsize>(cd_size));

    std::size_t off = 0;
    for (std::uint16_t i = 0; i < total_entries && off + 46 <= cd.size(); ++i) {
        if (read_u32_le(cd.data() + off) != 0x02014b50U) {
            break;
        }
        const std::uint16_t name_len = read_u16_le(cd.data() + off + 28);
        const std::uint16_t extra_len = read_u16_le(cd.data() + off + 30);
        const std::uint16_t comment_len = read_u16_le(cd.data() + off + 32);
        if (off + 46 + name_len > cd.size()) break;

        const std::string name(reinterpret_cast<const char*>(cd.data() + off + 46), name_len);
        ++r.entry_count;

        if (name == "AndroidManifest.xml") {
            r.has_manifest = true;
        } else if (name.rfind("classes", 0) == 0 && name.size() >= 4 &&
                   name.compare(name.size() - 4, 4, ".dex") == 0) {
            ++r.dex_count;
        } else if (name.rfind("lib/", 0) == 0 && name.size() > 7 &&
                   name.compare(name.size() - 3, 3, ".so") == 0) {
            ++r.native_lib_count;
            const auto slash2 = name.find('/', 4);
            if (slash2 != std::string::npos) {
                add_unique(r.abis, name.substr(4, slash2 - 4));
            }
        }
        off += 46U + name_len + extra_len + comment_len;
    }

    std::sort(r.abis.begin(), r.abis.end());

    if (!r.has_manifest) {
        r.compat_hint = "invalid";
        r.error = "missing AndroidManifest.xml";
    } else if (r.abis.empty()) {
        r.compat_hint = "pure-dex";
    } else if (std::find(r.abis.begin(), r.abis.end(), host_arch) != r.abis.end()) {
        r.compat_hint = "native-" + host_arch;
    } else if (host_arch == "x86_64" && std::find(r.abis.begin(), r.abis.end(), "x86") != r.abis.end()) {
        r.compat_hint = "native-x86-32bit";
    } else {
        r.compat_hint = "needs-arm-translation";
    }

    return r;
}

} // namespace jimdroid
