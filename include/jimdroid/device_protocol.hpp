#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct VibratorStep {
    std::uint32_t ms = 0;
    std::uint8_t amplitude = 0;
};

struct SensorSample {
    std::string type; // accel | gyro | light | proximity | magnet
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    std::int64_t timestamp_ns = 0;
};

struct GpsCoordinate {
    double latitude = 0.0;
    double longitude = 0.0;
    double altitude_m = 0.0;
    float accuracy_m = 5.0f;
};

class DeviceProtocol {
public:
    static constexpr std::uint32_t kMaxVibratorPatternMs = 10000U;

    [[nodiscard]] static bool validate_vibrator_pattern(const std::vector<VibratorStep>& steps,
                                                        std::string& err);
    [[nodiscard]] static bool validate_gps(const GpsCoordinate& coord, std::string& err);
    [[nodiscard]] static bool validate_sensor(const SensorSample& sample, std::string& err);
    [[nodiscard]] static std::string to_json(const SensorSample& sample);
    [[nodiscard]] static std::string to_json(const GpsCoordinate& coord);
};

} // namespace jimdroid
