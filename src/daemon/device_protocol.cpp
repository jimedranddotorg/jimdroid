#include "jimdroid/device_protocol.hpp"

#include <cmath>
#include <sstream>

namespace jimdroid {

bool DeviceProtocol::validate_vibrator_pattern(const std::vector<VibratorStep>& steps, std::string& err) {
    if (steps.empty()) {
        err = "vibrator pattern must not be empty";
        return false;
    }
    std::uint32_t total = 0;
    for (const auto& s : steps) {
        if (s.ms == 0) {
            err = "vibrator step duration must be > 0 ms";
            return false;
        }
        if (s.ms > kMaxVibratorPatternMs || total > kMaxVibratorPatternMs - s.ms) {
            err = "vibrator pattern exceeds max duration (10000 ms)";
            return false;
        }
        total += s.ms;
    }
    return true;
}

bool DeviceProtocol::validate_gps(const GpsCoordinate& coord, std::string& err) {
    if (!std::isfinite(coord.latitude) || coord.latitude < -90.0 || coord.latitude > 90.0) {
        err = "latitude must be in [-90, 90]";
        return false;
    }
    if (!std::isfinite(coord.longitude) || coord.longitude < -180.0 || coord.longitude > 180.0) {
        err = "longitude must be in [-180, 180]";
        return false;
    }
    if (!std::isfinite(coord.altitude_m) || !std::isfinite(coord.accuracy_m) || coord.accuracy_m < 0.0f) {
        err = "invalid altitude or accuracy";
        return false;
    }
    return true;
}

bool DeviceProtocol::validate_sensor(const SensorSample& sample, std::string& err) {
    if (sample.type != "accel" && sample.type != "gyro" && sample.type != "light" &&
        sample.type != "proximity" && sample.type != "magnet") {
        err = "unsupported sensor type: " + sample.type;
        return false;
    }
    if (!std::isfinite(sample.x) || !std::isfinite(sample.y) || !std::isfinite(sample.z)) {
        err = "sensor values must be finite";
        return false;
    }
    return true;
}

std::string DeviceProtocol::to_json(const SensorSample& s) {
    std::ostringstream o;
    o << "{\"type\":\"" << s.type << "\",\"x\":" << s.x << ",\"y\":" << s.y
      << ",\"z\":" << s.z << ",\"timestamp_ns\":" << s.timestamp_ns << "}";
    return o.str();
}

std::string DeviceProtocol::to_json(const GpsCoordinate& c) {
    std::ostringstream o;
    o << "{\"latitude\":" << c.latitude << ",\"longitude\":" << c.longitude
      << ",\"altitude_m\":" << c.altitude_m << ",\"accuracy_m\":" << c.accuracy_m << "}";
    return o.str();
}

} // namespace jimdroid
