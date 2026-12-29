#pragma once

#include "jimdroid/apk_inspector.hpp"
#include "jimdroid/compat_prefix.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct CompatLaunchPlan {
    bool valid = false;
    std::string package_id;
    std::string apk_path;
    std::string prefix_root;
    AbiTranslator translator = AbiTranslator::None;
    std::string dex_runtime;     // dalvikvm | art | java | none
    std::string display_backend; // wayland | x11 | headless-webrtc
    std::uint16_t adb_port = 5005;
    std::vector<std::string> env_vars;
    std::vector<std::string> warnings;
    std::string error;
};

class CompatRunner {
public:
    // Builds a verified execution plan for running an APK in compat mode.
    [[nodiscard]] static CompatLaunchPlan build_plan(const std::string& apk_path,
                                                     const std::string& prefix_root,
                                                     const std::string& host_arch = "x86_64",
                                                     std::uint16_t adb_port = 5005);

    // Executes a real Bionic symbol-resolution smoke check against our host shim runtime.
    [[nodiscard]] static OpResult verify_bionic_runtime();
};

} // namespace jimdroid
