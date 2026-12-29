#include "jimdroid/sleep_inhibitor.hpp"

#include <unistd.h>

#if defined(JIMDROID_HAS_DBUS) && JIMDROID_HAS_DBUS
#include <dbus/dbus.h>
#endif

namespace jimdroid {

SleepInhibitor::~SleepInhibitor() {
    release();
}

void SleepInhibitor::release() noexcept {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

OpResult SleepInhibitor::acquire(const std::string& reason) {
    release();
#if defined(JIMDROID_HAS_DBUS) && JIMDROID_HAS_DBUS
    DBusError err;
    dbus_error_init(&err);
    DBusConnection* conn = dbus_bus_get_private(DBUS_BUS_SYSTEM, &err);
    if (dbus_error_is_set(&err) || !conn) {
        const std::string msg = dbus_error_is_set(&err) ? err.message : "no system D-Bus connection";
        dbus_error_free(&err);
        return {false, "logind inhibitor unavailable: " + msg};
    }

    DBusMessage* msg = dbus_message_new_method_call(
        "org.freedesktop.login1",
        "/org/freedesktop/login1",
        "org.freedesktop.login1.Manager",
        "Inhibit");
    if (!msg) {
        dbus_connection_close(conn);
        dbus_connection_unref(conn);
        return {false, "failed to allocate D-Bus Inhibit call"};
    }

    const char* what = "sleep";
    const char* who = "Jimdroid";
    const char* why = reason.c_str();
    const char* mode = "delay";
    dbus_message_append_args(msg,
                             DBUS_TYPE_STRING, &what,
                             DBUS_TYPE_STRING, &who,
                             DBUS_TYPE_STRING, &why,
                             DBUS_TYPE_STRING, &mode,
                             DBUS_TYPE_INVALID);

    DBusMessage* reply = dbus_connection_send_with_reply_and_block(conn, msg, 2000, &err);
    dbus_message_unref(msg);
    if (dbus_error_is_set(&err) || !reply) {
        const std::string emsg = dbus_error_is_set(&err) ? err.message : "no reply from logind";
        dbus_error_free(&err);
        dbus_connection_close(conn);
        dbus_connection_unref(conn);
        return {false, "logind Inhibit failed: " + emsg};
    }

    int fd = -1;
    const bool ok = dbus_message_get_args(reply, &err, DBUS_TYPE_UNIX_FD, &fd, DBUS_TYPE_INVALID);
    dbus_message_unref(reply);
    dbus_connection_close(conn);
    dbus_connection_unref(conn);
    if (!ok || fd < 0) {
        const std::string emsg = dbus_error_is_set(&err) ? err.message : "invalid inhibitor fd";
        dbus_error_free(&err);
        return {false, "logind Inhibit fd error: " + emsg};
    }
    fd_ = fd;
    return {true, "acquired logind sleep delay inhibitor"};
#else
    (void)reason;
    return {false, "built without libdbus-1; sleep inhibitor disabled"};
#endif
}

void SleepInhibitor::handle_prepare_for_sleep(bool going_to_sleep,
                                              const std::function<void()>& on_freeze,
                                              const std::function<void()>& on_thaw) {
    if (going_to_sleep) {
        if (on_freeze) on_freeze();
    } else {
        if (on_thaw) on_thaw();
    }
}

} // namespace jimdroid
