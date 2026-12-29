#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace jimdroid {

// Android Binder wire-format Parcel serializer/deserializer (4-byte aligned, little-endian).
class BinderParcel {
public:
    BinderParcel() = default;
    explicit BinderParcel(std::vector<std::uint8_t> raw);

    void reset_read() noexcept { read_pos_ = 0; }
    void clear() noexcept {
        data_.clear();
        read_pos_ = 0;
    }

    void write_int32(std::int32_t value);
    void write_uint32(std::uint32_t value);
    void write_int64(std::int64_t value);
    void write_uint64(std::uint64_t value);
    void write_bool(bool value);
    void write_string16(std::string_view ascii_or_utf8);
    void write_interface_token(std::string_view descriptor,
                               std::int32_t strict_mode_policy = 0,
                               std::int32_t work_source_uid = -1,
                               bool include_aidl_header = true);

    [[nodiscard]] bool read_int32(std::int32_t& out);
    [[nodiscard]] bool read_uint32(std::uint32_t& out);
    [[nodiscard]] bool read_int64(std::int64_t& out);
    [[nodiscard]] bool read_uint64(std::uint64_t& out);
    [[nodiscard]] bool read_bool(bool& out);
    [[nodiscard]] bool read_string16(std::string& out);

    [[nodiscard]] const std::vector<std::uint8_t>& bytes() const noexcept { return data_; }
    [[nodiscard]] std::size_t size() const noexcept { return data_.size(); }
    [[nodiscard]] std::size_t read_pos() const noexcept { return read_pos_; }
    [[nodiscard]] std::size_t remaining() const noexcept {
        return read_pos_ <= data_.size() ? (data_.size() - read_pos_) : 0;
    }

private:
    void write_bytes_aligned(const void* ptr, std::size_t len);
    bool read_bytes_aligned(void* out, std::size_t len);

    std::vector<std::uint8_t> data_;
    std::size_t read_pos_ = 0;
};

} // namespace jimdroid
