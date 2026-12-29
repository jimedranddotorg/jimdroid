#include "jimdroid/host_service_dispatcher.hpp"

#include <utility>

namespace jimdroid {

HostServiceDispatcher::HostServiceDispatcher(HostServiceCallbacks callbacks)
    : cb_(std::move(callbacks)) {}

bool HostServiceDispatcher::dispatch(std::string_view iface,
                                     std::uint32_t code,
                                     BinderParcel& data,
                                     BinderParcel& reply) const {
    if (iface == "lineageos.waydroid.IUserMonitor") {
        if (code == 1) { // userUnlocked(int uid)
            std::int32_t uid = 0;
            if (!data.read_int32(uid)) return false;
            if (cb_.on_user_unlocked) cb_.on_user_unlocked(uid);
            reply.write_int32(0); // no exception
            return true;
        }
        if (code == 2) { // packageStateChanged(int mode, String pkg, int uid)
            std::int32_t mode = 0;
            std::string pkg;
            std::int32_t uid = 0;
            if (!data.read_int32(mode) || !data.read_string16(pkg) || !data.read_int32(uid)) return false;
            if (cb_.on_package_changed) cb_.on_package_changed(mode, pkg, uid);
            reply.write_int32(0);
            return true;
        }
        return false;
    }

    if (iface == "lineageos.waydroid.IClipboard") {
        if (code == 1) { // sendClipboardData(String text)
            std::string text;
            if (!data.read_string16(text)) return false;
            if (cb_.on_clipboard_set) cb_.on_clipboard_set(text);
            reply.write_int32(0);
            return true;
        }
        if (code == 2) { // getClipboardData() -> String
            reply.write_int32(0);
            reply.write_string16(cb_.on_clipboard_get ? cb_.on_clipboard_get() : std::string{});
            return true;
        }
        return false;
    }

    if (iface == "lineageos.waydroid.IHardware") {
        if (code == 3) { // suspend()
            if (cb_.on_suspend) cb_.on_suspend();
            reply.write_int32(0);
            return true;
        }
        if (code == 4) { // reboot()
            if (cb_.on_reboot) cb_.on_reboot();
            reply.write_int32(0);
            return true;
        }
        return false;
    }

    if (iface == "lineageos.waydroid.INotifications") {
        if (code == 1) { // notify(app_name, summary, body)
            std::string app_name, summary, body;
            if (!data.read_string16(app_name) || !data.read_string16(summary) || !data.read_string16(body)) {
                return false;
            }
            if (cb_.on_notify) cb_.on_notify(app_name, summary, body);
            reply.write_int32(0);
            return true;
        }
        return false;
    }

    return false;
}

} // namespace jimdroid
