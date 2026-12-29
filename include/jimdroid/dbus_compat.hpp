#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace jimdroid {

// Waydroid D-Bus compatibility layer (id.waydro.Container / org.jimdroid.Container).
class DbusCompat {
public:
    static constexpr std::string_view kWaydroidBusName = "id.waydro.Container";
    static constexpr std::string_view kWaydroidObjectPath = "/ContainerManager";
    static constexpr std::string_view kWaydroidInterface = "id.waydro.ContainerManager";
    static constexpr std::string_view kJimdroidBusName = "org.jimdroid.Container";
    static constexpr std::string_view kJimdroidObjectPath = "/org/jimdroid/Container";

    [[nodiscard]] static std::string render_dbus_policy();
    [[nodiscard]] static std::string render_dbus_service();
    [[nodiscard]] static std::string render_polkit_policy();

    // Checks whether libdbus-1 can connect to the system or session bus.
    [[nodiscard]] static bool system_bus_available();
    [[nodiscard]] static bool session_bus_available();
    [[nodiscard]] static OpResult write_compat_files(const std::string& dbus_dir);
};

} // namespace jimdroid
