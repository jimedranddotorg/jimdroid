#include "jimdroid/notification_bridge.hpp"

#if defined(JIMDROID_HAS_DBUS) && JIMDROID_HAS_DBUS
#include <dbus/dbus.h>
#endif

namespace jimdroid {

OpResult NotificationBridge::send_notification(const std::string& app_name,
                                               const std::string& summary,
                                               const std::string& body,
                                               std::int32_t timeout_ms) {
#if defined(JIMDROID_HAS_DBUS) && JIMDROID_HAS_DBUS
    DBusError err;
    dbus_error_init(&err);
    DBusConnection* conn = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
    if (dbus_error_is_set(&err) || !conn) {
        const std::string emsg = dbus_error_is_set(&err) ? err.message : "no session D-Bus";
        dbus_error_free(&err);
        return {false, "notification bus unavailable: " + emsg};
    }

    DBusMessage* msg = dbus_message_new_method_call(
        "org.freedesktop.Notifications",
        "/org/freedesktop/Notifications",
        "org.freedesktop.Notifications",
        "Notify");
    if (!msg) {
        dbus_connection_close(conn);
        dbus_connection_unref(conn);
        return {false, "failed to allocate Notify message"};
    }

    DBusMessageIter iter;
    dbus_message_iter_init_append(msg, &iter);

    const char* c_app = app_name.c_str();
    dbus_uint32_t replaces_id = 0;
    const char* c_icon = "android";
    const char* c_summary = summary.c_str();
    const char* c_body = body.c_str();

    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &c_app);
    dbus_message_iter_append_basic(&iter, DBUS_TYPE_UINT32, &replaces_id);
    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &c_icon);
    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &c_summary);
    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &c_body);

    // actions: as (empty)
    DBusMessageIter actions_iter;
    dbus_message_iter_open_container(&iter, DBUS_TYPE_ARRAY, "s", &actions_iter);
    dbus_message_iter_close_container(&iter, &actions_iter);

    // hints: a{sv} (empty)
    DBusMessageIter hints_iter;
    dbus_message_iter_open_container(&iter, DBUS_TYPE_ARRAY, "{sv}", &hints_iter);
    dbus_message_iter_close_container(&iter, &hints_iter);

    dbus_int32_t c_timeout = timeout_ms;
    dbus_message_iter_append_basic(&iter, DBUS_TYPE_INT32, &c_timeout);

    DBusMessage* reply = dbus_connection_send_with_reply_and_block(conn, msg, 2000, &err);
    dbus_message_unref(msg);
    if (dbus_error_is_set(&err) || !reply) {
        const std::string emsg = dbus_error_is_set(&err) ? err.message : "no reply";
        dbus_error_free(&err);
        dbus_connection_close(conn);
        dbus_connection_unref(conn);
        return {false, "Notify failed: " + emsg};
    }

    dbus_uint32_t notif_id = 0;
    (void)dbus_message_get_args(reply, &err, DBUS_TYPE_UINT32, &notif_id, DBUS_TYPE_INVALID);
    dbus_error_free(&err);
    dbus_message_unref(reply);
    dbus_connection_close(conn);
    dbus_connection_unref(conn);
    return {true, "notification sent (id=" + std::to_string(notif_id) + ")"};
#else
    (void)app_name;
    (void)summary;
    (void)body;
    (void)timeout_ms;
    return {false, "built without libdbus-1; notifications disabled"};
#endif
}

} // namespace jimdroid
