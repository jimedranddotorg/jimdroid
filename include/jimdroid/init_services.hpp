#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <string>
#include <string_view>

namespace jimdroid {

class InitServices {
public:
    [[nodiscard]] static std::string render_systemd_unit();
    [[nodiscard]] static std::string render_openrc_script();
    [[nodiscard]] static std::string render_runit_run();
    [[nodiscard]] static std::string render_s6_run();
    [[nodiscard]] static std::string render_dinit_service();

    [[nodiscard]] static OpResult write_all(const std::string& packaging_dir);
};

} // namespace jimdroid
