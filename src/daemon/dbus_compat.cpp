#include "jimdroid/dbus_compat.hpp"

#include <filesystem>
#include <fstream>

#if defined(JIMDROID_HAS_DBUS) && JIMDROID_HAS_DBUS
#include <dbus/dbus.h>
#endif

namespace jimdroid {

std::string DbusCompat::render_dbus_policy() {
    return R"XML(<!DOCTYPE busconfig PUBLIC
 "-//freedesktop//DTD D-BUS Bus Configuration 1.0//EN"
 "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">
<busconfig>
    <policy user="root">
        <allow own="id.waydro.Container"/>
        <allow own="org.jimdroid.Container"/>
    </policy>
    <policy context="default">
        <allow send_destination="id.waydro.Container"/>
        <allow receive_sender="id.waydro.Container"/>
        <allow send_destination="org.jimdroid.Container"/>
        <allow receive_sender="org.jimdroid.Container"/>
    </policy>
</busconfig>
)XML";
}

std::string DbusCompat::render_dbus_service() {
    return R"INI([D-BUS Service]
Name=org.jimdroid.Container
Exec=/usr/bin/jimdroidd --socket /run/jimdroid/control.sock
User=root
SystemdService=jimdroidd.service
)INI";
}

std::string DbusCompat::render_polkit_policy() {
    return R"XML(<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE policyconfig PUBLIC
 "-//freedesktop//DTD PolicyKit Policy Configuration 1.0//EN"
 "http://www.freedesktop.org/standards/PolicyKit/1/policyconfig.dtd">
<policyconfig>
  <action id="org.jimdroid.container.manage">
    <description>Manage Jimdroid Android containers</description>
    <message>Authentication is required to manage Android containers</message>
    <defaults>
      <allow_any>auth_admin</allow_any>
      <allow_inactive>auth_admin</allow_inactive>
      <allow_active>auth_admin_keep</allow_active>
    </defaults>
  </action>
</policyconfig>
)XML";
}

bool DbusCompat::system_bus_available() {
#if defined(JIMDROID_HAS_DBUS) && JIMDROID_HAS_DBUS
    DBusError err;
    dbus_error_init(&err);
    DBusConnection* conn = dbus_bus_get_private(DBUS_BUS_SYSTEM, &err);
    if (dbus_error_is_set(&err) || !conn) {
        dbus_error_free(&err);
        return false;
    }
    dbus_connection_close(conn);
    dbus_connection_unref(conn);
    return true;
#else
    return std::filesystem::exists("/run/dbus/system_bus_socket");
#endif
}

bool DbusCompat::session_bus_available() {
#if defined(JIMDROID_HAS_DBUS) && JIMDROID_HAS_DBUS
    DBusError err;
    dbus_error_init(&err);
    DBusConnection* conn = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err) || !conn) {
        dbus_error_free(&err);
        return false;
    }
    dbus_connection_close(conn);
    dbus_connection_unref(conn);
    return true;
#else
    const char* addr = std::getenv("DBUS_SESSION_BUS_ADDRESS");
    return addr && *addr;
#endif
}

OpResult DbusCompat::write_compat_files(const std::string& dbus_dir) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::create_directories(dbus_dir, ec);
    if (ec) return {false, "mkdir failed: " + ec.message()};

    auto write_one = [&](const std::string& name, const std::string& content) -> bool {
        std::ofstream out(fs::path(dbus_dir) / name, std::ios::trunc);
        if (!out.is_open()) return false;
        out << content;
        return out.good();
    };

    if (!write_one("org.jimdroid.Container.conf", render_dbus_policy())) {
        return {false, "failed writing D-Bus policy"};
    }
    if (!write_one("org.jimdroid.Container.service", render_dbus_service())) {
        return {false, "failed writing D-Bus service"};
    }
    if (!write_one("org.jimdroid.Container.policy", render_polkit_policy())) {
        return {false, "failed writing Polkit policy"};
    }
    return {true, "wrote D-Bus & Polkit compat files under " + dbus_dir};
}

} // namespace jimdroid
