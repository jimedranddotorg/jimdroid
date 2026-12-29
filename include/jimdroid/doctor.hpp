#pragma once

#include "jimdroid/config.hpp"

#include <string>
#include <vector>

namespace jimdroid {

enum class CheckLevel {
    Ok,
    Warn,
    Fail,
};

struct DoctorCheck {
    std::string name;
    CheckLevel level = CheckLevel::Ok;
    std::string detail;
    std::string hint;
};

struct DoctorReport {
    std::vector<DoctorCheck> checks;
    int ok_count = 0;
    int warn_count = 0;
    int fail_count = 0;
};

class Doctor {
public:
    [[nodiscard]] static DoctorReport run(const GlobalConfig& cfg);
    [[nodiscard]] static std::string format_text(const DoctorReport& report);
    [[nodiscard]] static std::string to_json(const DoctorReport& report);
};

} // namespace jimdroid
