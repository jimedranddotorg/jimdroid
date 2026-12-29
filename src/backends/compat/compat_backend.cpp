#include "jimdroid/backend_registry.hpp"
#include "jimdroid/compat_prefix.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <filesystem>
#include <fstream>

namespace jimdroid {

class CompatBackend final : public RuntimeBackend {
public:
    [[nodiscard]] BackendKind kind() const noexcept override {
        return BackendKind::Compat;
    }

    [[nodiscard]] std::string_view name() const noexcept override {
        return "compat";
    }

    [[nodiscard]] bool is_available() const noexcept override {
        return true;
    }

    OpResult prepare(const InstanceConfig& config) override {
        const std::string base = config.data_dir.empty()
                                     ? (ConfigStore::default_user_data_dir() + "/compat-prefix/" + config.id)
                                     : (config.data_dir + "/compat-prefix/" + config.id);
        CompatPrefix prefix(base);
        return prefix.ensure_layout(CompatFlavor::Foss);
    }

    OpResult start(const InstanceConfig& config) override {
        const std::string base = config.data_dir.empty()
                                     ? (ConfigStore::default_user_data_dir() + "/compat-prefix/" + config.id)
                                     : (config.data_dir + "/compat-prefix/" + config.id);
        CompatPrefix prefix(base);
        if (!prefix.inspect().initialized) {
            const auto prep = prefix.ensure_layout(CompatFlavor::Foss);
            if (!prep.ok) return prep;
        }
        const std::string pid_file = base + "/run/session.state";
        std::ofstream out(pid_file, std::ios::trunc);
        if (!out.is_open()) {
            return {false, "cannot write compat session state: " + pid_file};
        }
        out << "running\nadb_port=" << config.adb_port << '\n';
        return {true, "compat prefix ready for '" + config.id + "' (adb=" + std::to_string(config.adb_port) + ")"};
    }

    OpResult stop(const std::string& id) override {
        const std::string pid_file = ConfigStore::default_user_data_dir() + "/compat-prefix/" + id + "/run/session.state";
        std::error_code ec;
        std::filesystem::remove(pid_file, ec);
        return {true, "compat session stopped for '" + id + "'"};
    }

    OpResult status(const std::string& id) override {
        const std::string base = ConfigStore::default_user_data_dir() + "/compat-prefix/" + id;
        CompatPrefix prefix(base);
        const auto info = prefix.inspect();
        if (!info.initialized) {
            return {false, "compat prefix not initialized for '" + id + "'"};
        }
        const bool running = std::filesystem::exists(base + "/run/session.state");
        return {true, "compat '" + id + "': " + (running ? "running" : "stopped") +
                          " (flavor=" + info.flavor + ", apps=" + std::to_string(info.installed_apps.size()) + ")"};
    }
};

std::unique_ptr<RuntimeBackend> make_compat_backend() {
    return std::make_unique<CompatBackend>();
}

} // namespace jimdroid
