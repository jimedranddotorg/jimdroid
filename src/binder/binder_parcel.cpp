#include "jimdroid/binder_parcel.hpp"

#include <cstring>

namespace jimdroid {

namespace {

constexpr std::size_t align4(std::size_t n) noexcept {
    return (n + 3U) & ~std::size_t{3U};
}

} // namespace

BinderParcel::BinderParcel(std::vector<std::uint8_t> raw)
    : data_(std::move(raw)) {}

void BinderParcel::write_bytes_aligned(const void* ptr, std::size_t len) {
    const std::size_t padded = align4(len);
    const std::size_t start = data_.size();
    data_.resize(start + padded, 0);
    if (len > 0) {
        std::memcpy(data_.data() + start, ptr, len);
    }
}

bool BinderParcel::read_bytes_aligned(void* out, std::size_t len) {
    const std::size_t padded = align4(len);
    if (read_pos_ + padded > data_.size()) {
        return false;
    }
    if (len > 0) {
        std::memcpy(out, data_.data() + read_pos_, len);
    }
    read_pos_ += padded;
    return true;
}

void BinderParcel::write_int32(std::int32_t value) {
    write_bytes_aligned(&value, sizeof(value));
}

void BinderParcel::write_uint32(std::uint32_t value) {
    write_bytes_aligned(&value, sizeof(value));
}

void BinderParcel::write_int64(std::int64_t value) {
    write_bytes_aligned(&value, sizeof(value));
}

void BinderParcel::write_uint64(std::uint64_t value) {
    write_bytes_aligned(&value, sizeof(value));
}

void BinderParcel::write_bool(bool value) {
    write_int32(value ? 1 : 0);
}

void BinderParcel::write_string16(std::string_view s) {
    // Minimal UTF-8 -> UTF-16LE encoding (BMP + surrogate pairs for supplementary plane).
    std::vector<std::uint16_t> utf16;
    utf16.reserve(s.size() + 1);

    std::size_t i = 0;
    while (i < s.size()) {
        const auto c0 = static_cast<unsigned char>(s[i]);
        std::uint32_t cp = 0;
        if (c0 < 0x80U) {
            cp = c0;
            i += 1;
        } else if ((c0 & 0xE0U) == 0xC0U && i + 1 < s.size()) {
            cp = ((c0 & 0x1FU) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3FU);
            i += 2;
        } else if ((c0 & 0xF0U) == 0xE0U && i + 2 < s.size()) {
            cp = ((c0 & 0x0FU) << 12) |
                 ((static_cast<unsigned char>(s[i + 1]) & 0x3FU) << 6) |
                 (static_cast<unsigned char>(s[i + 2]) & 0x3FU);
            i += 3;
        } else if ((c0 & 0xF8U) == 0xF0U && i + 3 < s.size()) {
            cp = ((c0 & 0x07U) << 18) |
                 ((static_cast<unsigned char>(s[i + 1]) & 0x3FU) << 12) |
                 ((static_cast<unsigned char>(s[i + 2]) & 0x3FU) << 6) |
                 (static_cast<unsigned char>(s[i + 3]) & 0x3FU);
            i += 4;
        } else {
            cp = '?';
            i += 1;
        }

        if (cp <= 0xFFFFU) {
            utf16.push_back(static_cast<std::uint16_t>(cp));
        } else {
            cp -= 0x10000U;
            utf16.push_back(static_cast<std::uint16_t>(0xD800U | (cp >> 10)));
            utf16.push_back(static_cast<std::uint16_t>(0xDC00U | (cp & 0x3FFU)));
        }
    }

    const auto len = static_cast<std::int32_t>(utf16.size());
    write_int32(len);
    utf16.push_back(0); // null terminator
    write_bytes_aligned(utf16.data(), utf16.size() * sizeof(std::uint16_t));
}

void BinderParcel::write_interface_token(std::string_view descriptor,
                                         std::int32_t strict_mode_policy,
                                         std::int32_t work_source_uid,
                                         bool include_aidl_header) {
    write_int32(strict_mode_policy);
    write_int32(work_source_uid);
    if (include_aidl_header) {
        // Android 10+ 'S','Y','S','T' stability/header magic = 0x53595354
        write_uint32(0x53595354U);
    }
    write_string16(descriptor);
}

bool BinderParcel::read_int32(std::int32_t& out) {
    return read_bytes_aligned(&out, sizeof(out));
}

bool BinderParcel::read_uint32(std::uint32_t& out) {
    return read_bytes_aligned(&out, sizeof(out));
}

bool BinderParcel::read_int64(std::int64_t& out) {
    return read_bytes_aligned(&out, sizeof(out));
}

bool BinderParcel::read_uint64(std::uint64_t& out) {
    return read_bytes_aligned(&out, sizeof(out));
}

bool BinderParcel::read_bool(bool& out) {
    std::int32_t v = 0;
    if (!read_int32(v)) {
        return false;
    }
    out = (v != 0);
    return true;
}

bool BinderParcel::read_string16(std::string& out) {
    std::int32_t len = 0;
    if (!read_int32(len)) {
        return false;
    }
    if (len < 0) {
        out.clear();
        return true;
    }
    const std::size_t units = static_cast<std::size_t>(len) + 1U;
    std::vector<std::uint16_t> utf16(units, 0);
    if (!read_bytes_aligned(utf16.data(), units * sizeof(std::uint16_t))) {
        return false;
    }

    out.clear();
    out.reserve(static_cast<std::size_t>(len));
    for (std::int32_t i = 0; i < len; ++i) {
        std::uint32_t cp = utf16[static_cast<std::size_t>(i)];
        if (cp >= 0xD800U && cp <= 0xDBFFU && i + 1 < len) {
            const std::uint32_t lo = utf16[static_cast<std::size_t>(i + 1)];
            if (lo >= 0xDC00U && lo <= 0xDFFFU) {
                cp = 0x10000U + (((cp - 0xD800U) << 10) | (lo - 0xDC00U));
                ++i;
            }
        }
        if (cp < 0x80U) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800U) {
            out.push_back(static_cast<char>(0xC0U | (cp >> 6)));
            out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
        } else if (cp < 0x10000U) {
            out.push_back(static_cast<char>(0xE0U | (cp >> 12)));
            out.push_back(static_cast<char>(0x80U | ((cp >> 6) & 0x3FU)));
            out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
        } else {
            out.push_back(static_cast<char>(0xF0U | (cp >> 18)));
            out.push_back(static_cast<char>(0x80U | ((cp >> 12) & 0x3FU)));
            out.push_back(static_cast<char>(0x80U | ((cp >> 6) & 0x3FU)));
            out.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
        }
    }
    return true;
}

} // namespace jimdroid
