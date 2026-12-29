#pragma once

#include "jimdroid/binder.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct CgroupLimits {
    std::string cpu_max;    // e.g. "200000 100000" (2 cores), empty = unlimited
    std::string memory_max; // e.g. "4G", empty = unlimited
    std::string pids_max;   // e.g. "4096", empty = unlimited
};

struct GlobalConfig {
    std::string system_data_dir = "/var/lib/jimdroid";
    std::string user_data_dir; // defaults to $HOME/.local/share/jimdroid at runtime
    BackendKind default_backend = BackendKind::Lxc;
    BinderMode binder_mode = BinderMode::Auto;
    FirewallBackend firewall = FirewallBackend::Auto;
    std::string bridge_name = "jimdroid0";
    std::string bridge_cidr = "192.168.240.1/24";
    std::uint16_t adb_container_port = 5505;
    std::uint16_t adb_compat_port = 5005;
    bool adb_enabled = true;
    bool adb_expose_lan = false;
    bool overlayfs = true;
    std::string gpu_mode = "auto"; // auto | hardware | software
    std::string nvidia_mode = "auto"; // auto | nvidia-prolapse | glibc-shim | venus | software | disabled
    bool nvidia_native_gl = false;    // false = ANGLE (default), true = nvrm / nvnative
    std::uint32_t refresh_rate_hz = 0; // 0 = auto, >166.7 triggers SurfaceFlinger snap window tuning
    std::string wifi_mode = "ethernet"; // ethernet | wlan-bridge
    std::uint16_t web_port = 7780;
    std::string web_bind = "127.0.0.1";
};

struct ContainerInstance {
    std::string id;
    BackendKind backend = BackendKind::Lxc;
    std::string image_provider = "waydroid";
    std::string image_path;
    std::string ipv4;
    std::uint16_t adb_port = 5505;
    bool use_overlayfs = true;
    bool wifi_bridging = false;
    std::string form_factor = "pc"; // pc | phone | tablet | tv | automotive | wear | xr
    std::uint32_t width = 1280;
    std::uint32_t height = 720;
    std::uint32_t dpi = 160;
    std::string flavor = "vanilla-foss"; // vanilla-foss | microg | gapps
    CgroupLimits limits;
};

class ConfigStore {
public:
    static std::string default_global_config_path();
    static std::string default_user_data_dir();

    static bool load_global(const std::string& path, GlobalConfig& out, std::string& err);
    static bool save_global(const std::string& path, const GlobalConfig& cfg, std::string& err);

    static std::string instances_dir(const std::string& root_dir);
    static bool save_instance(const std::string& root_dir, const ContainerInstance& inst, std::string& err);
    static bool load_instance(const std::string& root_dir, const std::string& id, ContainerInstance& out, std::string& err);
    static bool remove_instance(const std::string& root_dir, const std::string& id, std::string& err);
    static std::vector<ContainerInstance> list_instances(const std::string& root_dir);

    static bool is_valid_instance_id(const std::string& id) noexcept;
    static std::string to_lxc_config(const GlobalConfig& global, const ContainerInstance& inst,
                                     const BinderNodes& binder_nodes);
};

} // namespace jimdroid
