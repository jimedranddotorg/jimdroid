#include "jimdroid/backend_registry.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/proc.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <filesystem>

namespace jimdroid {

class NspawnBackend final : public RuntimeBackend {
public:
    [[nodiscard]] BackendKind kind() const noexcept override {
        return BackendKind::Nspawn;
    }

    [[nodiscard]] std::string_view name() const noexcept override {
        return "nspawn";
    }

    [[nodiscard]] bool is_available() const noexcept override {
        std::error_code ec;
        return std::filesystem::exists("/run/systemd/system", ec) &&
               !Proc::find_in_path("systemd-nspawn").empty();
    }

    OpResult prepare(const InstanceConfig& config) override {
        if (!is_available()) {
            return {false, "systemd-nspawn is only supported on systemd hosts"};
        }
        std::error_code ec;
        const std::string base = config.data_dir.empty()
                                     ? (ConfigStore::default_user_data_dir() + "/containers/" + config.id)
                                     : (config.data_dir + "/containers/" + config.id);
        std::filesystem::create_directories(base + "/rootfs", ec);
        if (ec) {
            return {false, "failed to create nspawn rootfs dir: " + ec.message()};
        }
        return {true, "nspawn rootfs ready at " + base + "/rootfs"};
    }

    OpResult start(const InstanceConfig& config) override {
        if (!is_available()) {
            return {false, "systemd-nspawn is only supported on systemd hosts"};
        }
        const std::string base = config.data_dir.empty()
                                     ? (ConfigStore::default_user_data_dir() + "/containers/" + config.id)
                                     : (config.data_dir + "/containers/" + config.id);
        const std::string rootfs = base + "/rootfs";
        const auto pr = Proc::run({
            "systemd-nspawn",
            "--machine=jimdroid-" + config.id,
            "--directory=" + rootfs,
            "--network-bridge=jimdroid0",
            "--drop-capability=CAP_SYS_MODULE,CAP_SYS_RAWIO",
            "--bind=/dev/minder:/dev/binder",
            "/init",
        });
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "systemd-nspawn failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
        return {true, "nspawn exited cleanly for jimdroid-" + config.id};
    }

    OpResult stop(const std::string& id) override {
        if (!is_available()) {
            return {false, "systemd-nspawn is only supported on systemd hosts"};
        }
        const auto pr = Proc::run({"machinectl", "terminate", "jimdroid-" + id});
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "machinectl terminate failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
        return {true, "terminated jimdroid-" + id};
    }

    OpResult status(const std::string& id) override {
        if (!is_available()) {
            return {false, "nspawn unavailable (non-systemd host)"};
        }
        const auto pr = Proc::run({"machinectl", "status", "jimdroid-" + id});
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "machinectl status failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
        return {true, pr.stdout_text};
    }
};

std::unique_ptr<RuntimeBackend> make_nspawn_backend() {
    return std::make_unique<NspawnBackend>();
}

} // namespace jimdroid
