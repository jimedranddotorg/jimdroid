#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace jimdroid {

enum class PcmFormat : std::uint8_t {
    S16LE,
    S24LE,
    S32LE,
    F32LE,
};

struct AudioStreamConfig {
    std::uint32_t sample_rate = 48000;
    std::uint16_t channels = 2;
    PcmFormat format = PcmFormat::S16LE;
    std::uint32_t buffer_frames = 480; // 10ms @ 48kHz

    [[nodiscard]] bool validate(std::string& err) const;
    [[nodiscard]] std::size_t bytes_per_sample() const noexcept;
    [[nodiscard]] std::size_t bytes_per_frame() const noexcept;
    [[nodiscard]] std::size_t buffer_bytes() const noexcept;
    [[nodiscard]] double latency_ms() const noexcept;
};

} // namespace jimdroid
