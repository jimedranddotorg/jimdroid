#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <functional>
#include <string>

namespace jimdroid {

// Integrates with org.freedesktop.login1 sleep delay inhibitor to freeze/thaw containers.
class SleepInhibitor {
public:
    SleepInhibitor() = default;
    ~SleepInhibitor();

    SleepInhibitor(const SleepInhibitor&) = delete;
    SleepInhibitor& operator=(const SleepInhibitor&) = delete;

    // Acquires a logind "sleep" delay inhibitor FD via libdbus-1 (graceful fallback on non-systemd).
    OpResult acquire(const std::string& reason = "Freeze Android containers before suspend");
    void release() noexcept;

    [[nodiscard]] bool is_active() const noexcept { return fd_ >= 0; }
    [[nodiscard]] int inhibitor_fd() const noexcept { return fd_; }

    // Drives freeze/thaw callbacks on PrepareForSleep(true/false).
    static void handle_prepare_for_sleep(bool going_to_sleep,
                                         const std::function<void()>& on_freeze,
                                         const std::function<void()>& on_thaw);

private:
    int fd_ = -1;
};

} // namespace jimdroid
