#include "jimdroid/rate_limiter.hpp"

namespace jimdroid {

RateLimiter::RateLimiter(std::size_t max_requests, std::chrono::milliseconds window)
    : max_requests_(max_requests > 0 ? max_requests : 1),
      window_(window.count() > 0 ? window : std::chrono::milliseconds(1000)) {}

bool RateLimiter::allow(uid_t uid) {
    return allow_at(uid, std::chrono::steady_clock::now());
}

bool RateLimiter::allow_at(uid_t uid, std::chrono::steady_clock::time_point now) {
    std::lock_guard<std::mutex> lock(mu_);
    auto& q = hits_[uid];
    const auto cutoff = now - window_;
    while (!q.empty() && q.front() <= cutoff) {
        q.pop_front();
    }
    if (q.size() >= max_requests_) {
        return false;
    }
    q.push_back(now);
    return true;
}

void RateLimiter::reset() {
    std::lock_guard<std::mutex> lock(mu_);
    hits_.clear();
}

} // namespace jimdroid
