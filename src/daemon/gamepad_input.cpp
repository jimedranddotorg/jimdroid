#include "jimdroid/gamepad_input.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>

namespace jimdroid {

namespace {

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string read_line(const std::filesystem::path& p) {
    std::ifstream in(p);
    if (!in.is_open()) return {};
    std::string line;
    std::getline(in, line);
    return line;
}

} // namespace

float GamepadAxisEvent::normalized() const noexcept {
    return GamepadInput::normalize_axis(raw_value, min_value, max_value, deadzone);
}

float GamepadInput::normalize_axis(std::int32_t value,
                                   std::int32_t min_val,
                                   std::int32_t max_val,
                                   std::int32_t deadzone) noexcept {
    if (max_val <= min_val) return 0.0f;
    const double mid = (static_cast<double>(min_val) + static_cast<double>(max_val)) * 0.5;
    const double half = (static_cast<double>(max_val) - static_cast<double>(min_val)) * 0.5;
    const double centered = static_cast<double>(value) - mid;
    if (centered > -deadzone && centered < deadzone) return 0.0f;
    const double norm = centered / half;
    return static_cast<float>(std::clamp(norm, -1.0, 1.0));
}

std::vector<GamepadDevice> GamepadInput::list_input_devices() {
    namespace fs = std::filesystem;
    std::vector<GamepadDevice> out;
    std::error_code ec;
    if (!fs::is_directory("/sys/class/input", ec)) return out;

    for (const auto& entry : fs::directory_iterator("/sys/class/input", ec)) {
        const std::string fname = entry.path().filename().string();
        if (fname.rfind("event", 0) != 0) continue;
        const std::string name = read_line(entry.path() / "device" / "name");
        const std::string lower = to_lower(name);
        const bool is_pad = (lower.find("gamepad") != std::string::npos) ||
                            (lower.find("joystick") != std::string::npos) ||
                            (lower.find("controller") != std::string::npos) ||
                            (lower.find("xbox") != std::string::npos) ||
                            (lower.find("dualshock") != std::string::npos) ||
                            (lower.find("dualsense") != std::string::npos);
        out.push_back({
            .event_node = "/dev/input/" + fname,
            .name = name,
            .is_gamepad = is_pad,
        });
    }
    std::sort(out.begin(), out.end(),
              [](const GamepadDevice& a, const GamepadDevice& b) { return a.event_node < b.event_node; });
    return out;
}

} // namespace jimdroid
