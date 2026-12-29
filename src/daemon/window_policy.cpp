#include "jimdroid/window_policy.hpp"

#include "jimdroid/host_services.hpp"

#include <algorithm>

namespace jimdroid {

bool LogicalSize::is_valid() const noexcept {
    return width > 0 && height > 0 && width <= kMaxDimension && height <= kMaxDimension;
}

LogicalSize LogicalSize::clamped_to(LogicalSize bounds) const noexcept {
    if (!bounds.is_valid()) return *this;
    return {
        .width = std::min(width, bounds.width),
        .height = std::min(height, bounds.height),
    };
}

LogicalSize WindowPolicy::default_for_form_factor(const std::string& form_factor) noexcept {
    if (form_factor == "wear") return {600, 600};
    if (form_factor == "xr") return {1280, 720};
    if (form_factor == "phone" || form_factor == "mobile") return {480, 800};
    if (form_factor == "tablet") return {1280, 800};
    if (form_factor == "tv") return {1920, 1080};
    if (form_factor == "automotive") return {1280, 720};
    return {1280, 720}; // pc default
}

std::uint32_t WindowPolicy::default_dpi_for_form_factor(const std::string& form_factor) noexcept {
    if (form_factor == "wear") return 320;
    if (form_factor == "xr") return 240;
    if (form_factor == "phone" || form_factor == "mobile") return 280;
    if (form_factor == "tv") return 240;
    return 160;
}

WindowPolicyDecision WindowPolicy::resolve(const std::string& form_factor,
                                           const std::string& package_name,
                                           LogicalSize output_bounds,
                                           LogicalSize requested) {
    WindowPolicyDecision d;
    d.dpi = default_dpi_for_form_factor(form_factor);
    d.app_id = package_name.empty() ? std::string(HostServices::kFullUiAppId)
                                    : HostServices::app_id(package_name);

    const bool fit = (form_factor == "mobile" || form_factor == "phone" || form_factor == "tv");
    d.mode = fit ? LaunchMode::FitOutput : LaunchMode::Windowed;

    const LogicalSize base = requested.is_valid() ? requested : default_for_form_factor(form_factor);
    d.size = fit && output_bounds.is_valid() ? output_bounds : base.clamped_to(output_bounds);
    return d;
}

} // namespace jimdroid
