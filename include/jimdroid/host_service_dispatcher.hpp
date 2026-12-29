#pragma once

#include "jimdroid/binder_parcel.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

namespace jimdroid {

struct HostServiceCallbacks {
    std::function<void(std::int32_t uid)> on_user_unlocked;
    std::function<void(std::int32_t mode, const std::string& pkg, std::int32_t uid)> on_package_changed;
    std::function<void(const std::string& text)> on_clipboard_set;
    std::function<std::string()> on_clipboard_get;
    std::function<void()> on_suspend;
    std::function<void()> on_reboot;
    std::function<void(const std::string& app_name, const std::string& summary, const std::string& body)> on_notify;
};

class HostServiceDispatcher {
public:
    explicit HostServiceDispatcher(HostServiceCallbacks callbacks = {});

    // Dispatches an incoming AIDL transaction matching Waydroid/lapis host services.
    // Returns true if the interface/code was handled and writes a standard AIDL reply header into `reply`.
    [[nodiscard]] bool dispatch(std::string_view interface_descriptor,
                                std::uint32_t code,
                                BinderParcel& data,
                                BinderParcel& reply) const;

private:
    HostServiceCallbacks cb_;
};

} // namespace jimdroid
