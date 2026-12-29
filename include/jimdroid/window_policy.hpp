#pragma once

#include <cstdint>
#include <string>

namespace jimdroid {

// Clean-room C++20 port of droidloom-window-policy logical geometry & form-factor resolver.
struct LogicalSize {
    static constexpr std::uint32_t kMaxDimension = 16384;

    std::uint32_t width = 480;
    std::uint32_t height = 800;

    [[nodiscard]] bool is_valid() const noexcept;
    [[nodiscard]] LogicalSize clamped_to(LogicalSize bounds) const noexcept;
    bool operator==(const LogicalSize&) const noexcept = default;
};

enum class LaunchMode {
    FitOutput,
    Windowed,
};

struct WindowPolicyDecision {
    LaunchMode mode = LaunchMode::Windowed;
    LogicalSize size{1280, 720};
    std::uint32_t dpi = 160;
    std::string app_id;
};

class WindowPolicy {
public:
    [[nodiscard]] static LogicalSize default_for_form_factor(const std::string& form_factor) noexcept;
    [[nodiscard]] static std::uint32_t default_dpi_for_form_factor(const std::string& form_factor) noexcept;
    [[nodiscard]] static WindowPolicyDecision resolve(const std::string& form_factor,
                                                      const std::string& package_name,
                                                      LogicalSize output_bounds,
                                                      LogicalSize requested = {0, 0});
};

} // namespace jimdroid
