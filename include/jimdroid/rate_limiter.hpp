#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <sys/types.h>
#include <unordered_map>

namespace jimdroid {

// Per-UID sliding-window rate limiter protecting ControlServer from request floods.
class RateLimiter {
public:
    RateLimiter(std::size_t max_requests = 60,
                std::chrono::milliseconds window = std::chrono::milliseconds(1000));

    [[nodiscard]] bool allow(uid_t uid);
    [[nodiscard]] bool allow_at(uid_t uid, std::chrono::steady_clock::time_point now);
    void reset();

private:
    std::size_t max_requests_;
    std::chrono::milliseconds window_;
    std::mutex mu_;
    std::unordered_map<uid_t, std::deque<std::chrono::steady_clock::time_point>> hits_;
};

} // namespace jimdroid
