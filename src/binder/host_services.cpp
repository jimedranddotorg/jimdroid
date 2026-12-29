#include "jimdroid/host_services.hpp"

#include <algorithm>

namespace jimdroid {

bool AppInfo::launchable() const noexcept {
    return std::find(categories.begin(), categories.end(), "android.intent.category.LAUNCHER") != categories.end();
}

std::string HostServices::service_name(std::string_view short_name) {
    std::string out(kNamespace);
    out.append(short_name);
    return out;
}

std::string HostServices::interface_name(std::string_view short_name) {
    std::string out("lineageos.");
    out.append(kNamespace);
    out.push_back('.');
    out.append(short_name);
    return out;
}

std::string HostServices::app_id(std::string_view package_name) {
    std::string out(kNamespace);
    out.push_back('.');
    out.append(package_name);
    return out;
}

std::vector<HostServiceSpec> HostServices::all_host_services() {
    return {
        {"usermonitor", "waydroidusermonitor", "lineageos.waydroid.IUserMonitor"},
        {"clipboard", "waydroidclipboard", "lineageos.waydroid.IClipboard"},
        {"hardware", "waydroidhardware", "lineageos.waydroid.IHardware"},
        {"notifications", "waydroidnotifications", "lineageos.waydroid.INotifications"},
    };
}

BinderParcel HostServices::build_get_prop(std::string_view key, std::string_view def_val) {
    BinderParcel p;
    p.write_interface_token(interface_name("IPlatform"));
    p.write_string16(key);
    p.write_string16(def_val);
    return p;
}

BinderParcel HostServices::build_set_prop(std::string_view key, std::string_view val) {
    BinderParcel p;
    p.write_interface_token(interface_name("IPlatform"));
    p.write_string16(key);
    p.write_string16(val);
    return p;
}

BinderParcel HostServices::build_launch_app(std::string_view package_name) {
    BinderParcel p;
    p.write_interface_token(interface_name("IPlatform"));
    p.write_string16(package_name);
    return p;
}

BinderParcel HostServices::build_settings_put_string(std::int32_t ns_id,
                                                     std::string_view key,
                                                     std::string_view val) {
    BinderParcel p;
    p.write_interface_token(interface_name("IPlatform"));
    p.write_int32(ns_id);
    p.write_string16(key);
    p.write_string16(val);
    return p;
}

bool HostServices::read_app_info(BinderParcel& parcel, AppInfo& out) {
    std::int32_t present = 0;
    if (!parcel.read_int32(present) || present != 1) return false;
    if (!parcel.read_string16(out.name)) return false;
    if (!parcel.read_string16(out.package_name)) return false;
    if (!parcel.read_string16(out.action)) return false;
    if (!parcel.read_string16(out.launch_intent)) return false;
    if (!parcel.read_string16(out.component_pkg)) return false;
    if (!parcel.read_string16(out.component_cls)) return false;

    std::int32_t count = 0;
    if (!parcel.read_int32(count) || count < 0 || count > 256) return false;
    out.categories.clear();
    out.categories.reserve(static_cast<std::size_t>(count));
    for (std::int32_t i = 0; i < count; ++i) {
        std::string cat;
        if (!parcel.read_string16(cat)) return false;
        out.categories.push_back(std::move(cat));
    }
    return true;
}

} // namespace jimdroid
