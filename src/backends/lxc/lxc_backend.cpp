#include "jimdroid/backend_registry.hpp"
#include "jimdroid/binder.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/proc.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <filesystem>
#include <fstream>

namespace jimdroid {

class LxcBackend final : public RuntimeBackend {
public:
    [[nodiscard]] BackendKind kind() const noexcept override {
        return BackendKind::Lxc;
    }

    [[nodiscard]] std::string_view name() const noexcept override {
        return "lxc";
    }

    [[nodiscard]] bool is_available() const noexcept override {
        return !Proc::find_in_path("lxc-start").empty();
    }

    OpResult prepare(const InstanceConfig& config) override {
        namespace fs = std::filesystem;
        std::error_code ec;
        const std::string base = config.data_dir.empty()
                                     ? (ConfigStore::default_user_data_dir() + "/containers/" + config.id)
                                     : (config.data_dir + "/containers/" + config.id);
        fs::create_directories(base + "/rootfs", ec);
        if (ec) {
            return {false, "failed to create rootfs dir: " + ec.message()};
        }
        if (config.use_overlayfs) {
            fs::create_directories(base + "/overlay/upper", ec);
            fs::create_directories(base + "/overlay/work", ec);
            if (ec) {
                return {false, "failed to create overlay dirs: " + ec.message()};
            }
        }

        GlobalConfig gcfg;
        gcfg.system_data_dir = config.data_dir.empty() ? ConfigStore::default_user_data_dir() : config.data_dir;
        ContainerInstance inst;
        inst.id = config.id;
        inst.backend = BackendKind::Lxc;
        inst.image_provider = config.image_provider;
        inst.adb_port = config.adb_port;
        inst.use_overlayfs = config.use_overlayfs;
        inst.wifi_bridging = config.wifi_bridging;

        const std::string cfg_path = base + "/lxc.conf";
        std::ofstream out(cfg_path, std::ios::trunc);
        if (!out.is_open()) {
            return {false, "cannot write LXC config: " + cfg_path};
        }
        out << ConfigStore::to_lxc_config(gcfg, inst, BinderDetector::make_container_nodes(config.id));
        if (!out.good()) {
            return {false, "failed writing LXC config: " + cfg_path};
        }
        return {true, "prepared LXC config at " + cfg_path};
    }

    OpResult start(const InstanceConfig& config) override {
        if (!is_available()) {
            return {false, "lxc-start not found in PATH"};
        }
        const std::string base = config.data_dir.empty()
                                     ? (ConfigStore::default_user_data_dir() + "/containers/" + config.id)
                                     : (config.data_dir + "/containers/" + config.id);
        const std::string cfg_path = base + "/lxc.conf";
        if (!std::filesystem::exists(cfg_path)) {
            const auto prep = prepare(config);
            if (!prep.ok) return prep;
        }
        const auto pr = Proc::run({"lxc-start", "-n", "jimdroid-" + config.id, "-f", cfg_path, "-d"});
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "lxc-start failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
        return {true, "started jimdroid-" + config.id};
    }

    OpResult stop(const std::string& id) override {
        if (Proc::find_in_path("lxc-stop").empty()) {
            return {false, "lxc-stop not found in PATH"};
        }
        const auto pr = Proc::run({"lxc-stop", "-n", "jimdroid-" + id});
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "lxc-stop failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
        return {true, "stopped jimdroid-" + id};
    }

    OpResult status(const std::string& id) override {
        if (Proc::find_in_path("lxc-info").empty()) {
            return {false, "lxc-info not found in PATH"};
        }
        const auto pr = Proc::run({"lxc-info", "-n", "jimdroid-" + id, "-s"});
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "lxc-info failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
        return {true, pr.stdout_text};
    }
};

std::unique_ptr<RuntimeBackend> make_lxc_backend() {
    return std::make_unique<LxcBackend>();
}

} // namespace jimdroid
