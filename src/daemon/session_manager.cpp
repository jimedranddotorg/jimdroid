#include "jimdroid/session_manager.hpp"

#include "jimdroid/binder.hpp"
#include "jimdroid/proc.hpp"

#include <cstdlib>

namespace jimdroid {

std::string SessionManager::to_string(SessionState s) noexcept {
    switch (s) {
        case SessionState::Stopped: return "stopped";
        case SessionState::Starting: return "starting";
        case SessionState::Running: return "running";
        case SessionState::Frozen: return "frozen";
    }
    return "unknown";
}

SessionPlan SessionManager::build_plan(const GlobalConfig& cfg, const ContainerInstance& inst) {
    SessionPlan p;
    p.instance_id = inst.id;
    p.adb_port = inst.adb_port;

    const char* xdg_rt = std::getenv("XDG_RUNTIME_DIR");
    const char* wl_disp = std::getenv("WAYLAND_DISPLAY");
    if (xdg_rt && *xdg_rt) {
        if (wl_disp && *wl_disp) {
            p.wayland_socket = std::string(xdg_rt) + "/" + wl_disp;
        }
        p.audio_socket = std::string(xdg_rt) + "/pulse/native";
    }

    const auto bmode = BinderDetector::detect(cfg.binder_mode);
    p.binder_device = (bmode == BinderMode::Minder) ? "/dev/minder"
                      : (bmode == BinderMode::Binderfs) ? "/dev/binderfs/binder-control"
                      : (bmode == BinderMode::Legacy) ? "/dev/binder" : "";

    p.env_vars.push_back("JIMDROID_INSTANCE=" + inst.id);
    p.env_vars.push_back("JIMDROID_BACKEND=" + std::string(jimdroid::to_string(inst.backend)));
    p.env_vars.push_back("JIMDROID_ADB_PORT=" + std::to_string(inst.adb_port));
    p.env_vars.push_back("ANDROID_DATA=/data");
    p.env_vars.push_back("ANDROID_ROOT=/system");
    p.env_vars.push_back("DOWNLOAD_CACHE=/data/cache");
    if (!p.wayland_socket.empty()) {
        p.env_vars.push_back("WAYLAND_DISPLAY=wayland-0");
        p.env_vars.push_back("XDG_RUNTIME_DIR=/run/xdg");
    }
    return p;
}

OpResult SessionManager::freeze_container(const std::string& instance_id, BackendKind backend) {
    if (backend == BackendKind::Lxc) {
        if (Proc::find_in_path("lxc-freeze").empty()) {
            return {false, "lxc-freeze not found in PATH"};
        }
        const auto pr = Proc::run({"lxc-freeze", "-n", "jimdroid-" + instance_id});
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "lxc-freeze failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
        return {true, "frozen jimdroid-" + instance_id};
    }
    return {false, "freeze not supported for backend " + std::string(jimdroid::to_string(backend))};
}

OpResult SessionManager::unfreeze_container(const std::string& instance_id, BackendKind backend) {
    if (backend == BackendKind::Lxc) {
        if (Proc::find_in_path("lxc-unfreeze").empty()) {
            return {false, "lxc-unfreeze not found in PATH"};
        }
        const auto pr = Proc::run({"lxc-unfreeze", "-n", "jimdroid-" + instance_id});
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "lxc-unfreeze failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
        return {true, "unfrozen jimdroid-" + instance_id};
    }
    return {false, "unfreeze not supported for backend " + std::string(jimdroid::to_string(backend))};
}

} // namespace jimdroid
