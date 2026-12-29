#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>

namespace jimdroid {

// Real org.freedesktop.Notifications bridge over libdbus-1.
class NotificationBridge {
public:
    [[nodiscard]] static OpResult send_notification(const std::string& app_name,
                                                    const std::string& summary,
                                                    const std::string& body,
                                                    std::int32_t timeout_ms = 5000);
};

} // namespace jimdroid
