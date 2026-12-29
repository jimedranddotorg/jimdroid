#pragma once

#include "jimdroid/config.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <string>
#include <vector>

namespace jimdroid {

enum class SessionState {
    Stopped,
    Starting,
    Running,
    Frozen,
};

struct SessionPlan {
    std::string instance_id;
    std::string wayland_socket;
    std::string audio_socket;
    std::string binder_device;
    std::uint16_t adb_port = 5505;
    std::vector<std::string> env_vars;
};

class SessionManager {
public:
    [[nodiscard]] static SessionPlan build_plan(const GlobalConfig& cfg,
                                                const ContainerInstance& inst);
    [[nodiscard]] static OpResult freeze_container(const std::string& instance_id, BackendKind backend);
    [[nodiscard]] static OpResult unfreeze_container(const std::string& instance_id, BackendKind backend);
    [[nodiscard]] static std::string to_string(SessionState s) noexcept;
};

} // namespace jimdroid
