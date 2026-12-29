#include "jimdroid/audio_protocol.hpp"

namespace jimdroid {

bool AudioStreamConfig::validate(std::string& err) const {
    if (sample_rate < 8000 || sample_rate > 192000) {
        err = "sample_rate must be in 8000..192000 Hz";
        return false;
    }
    if (channels == 0 || channels > 8) {
        err = "channels must be in 1..8";
        return false;
    }
    if (buffer_frames == 0 || buffer_frames > 65536) {
        err = "buffer_frames must be in 1..65536";
        return false;
    }
    return true;
}

std::size_t AudioStreamConfig::bytes_per_sample() const noexcept {
    switch (format) {
        case PcmFormat::S16LE: return 2;
        case PcmFormat::S24LE: return 3;
        case PcmFormat::S32LE: return 4;
        case PcmFormat::F32LE: return 4;
    }
    return 2;
}

std::size_t AudioStreamConfig::bytes_per_frame() const noexcept {
    return bytes_per_sample() * static_cast<std::size_t>(channels);
}

std::size_t AudioStreamConfig::buffer_bytes() const noexcept {
    return bytes_per_frame() * static_cast<std::size_t>(buffer_frames);
}

double AudioStreamConfig::latency_ms() const noexcept {
    if (sample_rate == 0) return 0.0;
    return (static_cast<double>(buffer_frames) * 1000.0) / static_cast<double>(sample_rate);
}

} // namespace jimdroid
