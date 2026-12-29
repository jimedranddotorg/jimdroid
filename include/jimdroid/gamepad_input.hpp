#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct GamepadDevice {
    std::string event_node; // e.g. /dev/input/event4
    std::string name;
    bool is_gamepad = false;
};

struct GamepadAxisEvent {
    std::uint16_t code = 0;  // EV_ABS code
    std::int32_t raw_value = 0;
    std::int32_t min_value = -32768;
    std::int32_t max_value = 32767;
    std::int32_t deadzone = 1024;

    [[nodiscard]] float normalized() const noexcept; // [-1.0, 1.0]
};

class GamepadInput {
public:
    [[nodiscard]] static std::vector<GamepadDevice> list_input_devices();
    [[nodiscard]] static float normalize_axis(std::int32_t value,
                                              std::int32_t min_val,
                                              std::int32_t max_val,
                                              std::int32_t deadzone) noexcept;
};

} // namespace jimdroid
