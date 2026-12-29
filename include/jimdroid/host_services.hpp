#pragma once

#include "jimdroid/binder_parcel.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace jimdroid {

// Matches Waydroid/lapis Android-side AIDL contract (lapis-0.7.0/internal/compat + hostsvc).
struct HostServiceSpec {
    std::string_view key;
    std::string_view service_name;
    std::string_view interface_descriptor;
};

struct AppInfo {
    std::string name;
    std::string package_name;
    std::string action;
    std::string launch_intent;
    std::string component_pkg;
    std::string component_cls;
    std::vector<std::string> categories;

    [[nodiscard]] bool launchable() const noexcept;
};

class HostServices {
public:
    static constexpr std::string_view kNamespace = "waydroid";
    static constexpr std::string_view kPropFile = "/vendor/waydroid.prop";
    static constexpr std::string_view kFullUiAppId = "Waydroid";
    static constexpr std::string_view kToolsVersion = "1.6.3";

    // IPlatform transaction codes (matching lapis-0.7.0/internal/hostsvc/platform.go).
    static constexpr std::uint32_t kPlatformTxGetProp = 1;
    static constexpr std::uint32_t kPlatformTxSetProp = 2;
    static constexpr std::uint32_t kPlatformTxGetAppsInfo = 3;
    static constexpr std::uint32_t kPlatformTxGetAppInfo = 4;
    static constexpr std::uint32_t kPlatformTxLaunchApp = 7;
    static constexpr std::uint32_t kPlatformTxSettingsPutString = 9;
    static constexpr std::uint32_t kPlatformTxLaunchIntent = 13;
    static constexpr std::int32_t kSettingsGlobal = 2;

    // IUserMonitor package change modes.
    static constexpr std::int32_t kPackageAdded = 0;
    static constexpr std::int32_t kPackageRemoved = 1;
    static constexpr std::int32_t kPackageUpdated = 2;

    [[nodiscard]] static std::string service_name(std::string_view short_name);
    [[nodiscard]] static std::string interface_name(std::string_view short_name);
    [[nodiscard]] static std::string app_id(std::string_view package_name);
    [[nodiscard]] static std::vector<HostServiceSpec> all_host_services();

    // Parcel builders for IPlatform calls.
    [[nodiscard]] static BinderParcel build_get_prop(std::string_view key, std::string_view def_val);
    [[nodiscard]] static BinderParcel build_set_prop(std::string_view key, std::string_view val);
    [[nodiscard]] static BinderParcel build_launch_app(std::string_view package_name);
    [[nodiscard]] static BinderParcel build_settings_put_string(std::int32_t ns_id,
                                                                std::string_view key,
                                                                std::string_view val);
    [[nodiscard]] static bool read_app_info(BinderParcel& parcel, AppInfo& out);
};

} // namespace jimdroid
