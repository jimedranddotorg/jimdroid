#include "jimdroid/frame_timing.hpp"

#include <algorithm>
#include <numeric>

namespace jimdroid {

FrameTiming::FrameTiming(double target_fps, std::size_t max_samples)
    : target_fps_(target_fps > 0.0 ? target_fps : 60.0),
      budget_ms_(1000.0 / (target_fps > 0.0 ? target_fps : 60.0)),
      max_samples_(max_samples > 0 ? max_samples : 240) {}

void FrameTiming::record_frame_ns(std::uint64_t frame_duration_ns) {
    const double ms = static_cast<double>(frame_duration_ns) / 1'000'000.0;
    if (ms > budget_ms_ * 1.5) {
        ++dropped_;
    }
    if (samples_ms_.size() >= max_samples_) {
        samples_ms_.erase(samples_ms_.begin());
    }
    samples_ms_.push_back(ms);
}

void FrameTiming::reset() noexcept {
    samples_ms_.clear();
    dropped_ = 0;
}

FrameTimingStats FrameTiming::stats() const {
    FrameTimingStats s;
    s.sample_count = samples_ms_.size();
    s.dropped_frames = dropped_;
    if (samples_ms_.empty()) return s;

    const double sum = std::accumulate(samples_ms_.begin(), samples_ms_.end(), 0.0);
    s.mean_ms = sum / static_cast<double>(samples_ms_.size());
    s.effective_fps = s.mean_ms > 0.0 ? (1000.0 / s.mean_ms) : 0.0;

    std::vector<double> sorted = samples_ms_;
    std::sort(sorted.begin(), sorted.end());
    auto pct = [&sorted](double q) -> double {
        const std::size_t idx = static_cast<std::size_t>(q * static_cast<double>(sorted.size() - 1));
        return sorted[idx];
    };
    s.p50_ms = pct(0.50);
    s.p95_ms = pct(0.95);
    s.p99_ms = pct(0.99);
    return s;
}

} // namespace jimdroid
