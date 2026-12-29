#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace jimdroid {

struct FrameTimingStats {
    std::size_t sample_count = 0;
    std::uint64_t dropped_frames = 0;
    double mean_ms = 0.0;
    double p50_ms = 0.0;
    double p95_ms = 0.0;
    double p99_ms = 0.0;
    double effective_fps = 0.0;
};

class FrameTiming {
public:
    explicit FrameTiming(double target_fps = 60.0, std::size_t max_samples = 240);

    void record_frame_ns(std::uint64_t frame_duration_ns);
    void reset() noexcept;

    [[nodiscard]] double target_fps() const noexcept { return target_fps_; }
    [[nodiscard]] double budget_ms() const noexcept { return budget_ms_; }
    [[nodiscard]] FrameTimingStats stats() const;

private:
    double target_fps_ = 60.0;
    double budget_ms_ = 16.6667;
    std::size_t max_samples_ = 240;
    std::vector<double> samples_ms_;
    std::uint64_t dropped_ = 0;
};

} // namespace jimdroid
