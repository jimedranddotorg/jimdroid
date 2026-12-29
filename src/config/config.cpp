#include "jimdroid/config.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace jimdroid {

namespace {

namespace fs = std::filesystem;

std::string trim(std::string s) {
    auto not_space = [](unsigned char ch) { return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

bool parse_bool(const std::string& v, bool fallback) {
    if (v == "1" || v == "true" || v == "yes" || v == "on") return true;
    if (v == "0" || v == "false" || v == "no" || v == "off") return false;
    return fallback;
}

bool parse_u16(const std::string& v, std::uint16_t& out) {
    try {
        const unsigned long val = std::stoul(v);
        if (val > 65535UL) return false;
        out = static_cast<std::uint16_t>(val);
        return true;
    } catch (...) {
        return false;
    }
}

bool parse_u32(const std::string& v, std::uint32_t& out) {
    try {
        const unsigned long val = std::stoul(v);
        out = static_cast<std::uint32_t>(val);
        return true;
    } catch (...) {
        return false;
    }
}

BackendKind parse_backend(const std::string& v) {
    if (v == "nspawn") return BackendKind::Nspawn;
    if (v == "compat") return BackendKind::Compat;
    return BackendKind::Lxc;
}

BinderMode parse_binder(const std::string& v) {
    if (v == "minder") return BinderMode::Minder;
    if (v == "binderfs") return BinderMode::Binderfs;
    if (v == "legacy") return BinderMode::Legacy;
    if (v == "none") return BinderMode::None;
    return BinderMode::Auto;
}

FirewallBackend parse_fw(const std::string& v) {
    if (v == "nftables") return FirewallBackend::Nftables;
    if (v == "iptables") return FirewallBackend::Iptables;
    return FirewallBackend::Auto;
}

std::string fw_to_str(FirewallBackend fw) {
    switch (fw) {
        case FirewallBackend::Nftables: return "nftables";
        case FirewallBackend::Iptables: return "iptables";
        case FirewallBackend::Auto: return "auto";
    }
    return "auto";
}

} // namespace

std::string ConfigStore::default_global_config_path() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg) {
        return std::string(xdg) + "/jimdroid/jimdroid.conf";
    }
    if (const char* home = std::getenv("HOME"); home && *home) {
        return std::string(home) + "/.config/jimdroid/jimdroid.conf";
    }
    return "/etc/jimdroid/jimdroid.conf";
}

std::string ConfigStore::default_user_data_dir() {
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg) {
        return std::string(xdg) + "/jimdroid";
    }
    if (const char* home = std::getenv("HOME"); home && *home) {
        return std::string(home) + "/.local/share/jimdroid";
    }
    return "/var/lib/jimdroid";
}

bool ConfigStore::is_valid_instance_id(const std::string& id) noexcept {
    if (id.empty() || id.size() > 63) return false;
    for (unsigned char ch : id) {
        if (!(std::isalnum(ch) || ch == '-' || ch == '_')) {
            return false;
        }
    }
    return id[0] != '-' && id[0] != '_';
}

bool ConfigStore::load_global(const std::string& path, GlobalConfig& out, std::string& err) {
    std::ifstream in(path);
    if (!in.is_open()) {
        err = "cannot open config file: " + path;
        return false;
    }
    out = GlobalConfig{};
    out.user_data_dir = default_user_data_dir();

    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = trim(line.substr(0, eq));
        const std::string val = trim(line.substr(eq + 1));

        if (key == "system_data_dir") out.system_data_dir = val;
        else if (key == "user_data_dir") out.user_data_dir = val;
        else if (key == "default_backend") out.default_backend = parse_backend(val);
        else if (key == "binder_mode") out.binder_mode = parse_binder(val);
        else if (key == "firewall") out.firewall = parse_fw(val);
        else if (key == "bridge_name") out.bridge_name = val;
        else if (key == "bridge_cidr") out.bridge_cidr = val;
        else if (key == "adb_container_port") (void)parse_u16(val, out.adb_container_port);
        else if (key == "adb_compat_port") (void)parse_u16(val, out.adb_compat_port);
        else if (key == "adb_enabled") out.adb_enabled = parse_bool(val, out.adb_enabled);
        else if (key == "adb_expose_lan") out.adb_expose_lan = parse_bool(val, out.adb_expose_lan);
        else if (key == "overlayfs") out.overlayfs = parse_bool(val, out.overlayfs);
        else if (key == "gpu_mode") out.gpu_mode = val;
        else if (key == "nvidia_mode") out.nvidia_mode = val;
        else if (key == "nvidia_native_gl") out.nvidia_native_gl = parse_bool(val, out.nvidia_native_gl);
        else if (key == "refresh_rate_hz") (void)parse_u32(val, out.refresh_rate_hz);
        else if (key == "wifi_mode") out.wifi_mode = val;
        else if (key == "web_port") (void)parse_u16(val, out.web_port);
        else if (key == "web_bind") out.web_bind = val;
    }
    return true;
}

bool ConfigStore::save_global(const std::string& path, const GlobalConfig& cfg, std::string& err) {
    std::error_code ec;
    const fs::path p(path);
    if (p.has_parent_path()) {
        fs::create_directories(p.parent_path(), ec);
        if (ec) {
            err = "failed to create config directory: " + ec.message();
            return false;
        }
    }
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) {
        err = "cannot write config file: " + path;
        return false;
    }
    out << "# Jimdroid configuration\n"
        << "[jimdroid]\n"
        << "system_data_dir = " << cfg.system_data_dir << '\n'
        << "user_data_dir = " << (cfg.user_data_dir.empty() ? default_user_data_dir() : cfg.user_data_dir) << '\n'
        << "default_backend = " << to_string(cfg.default_backend) << '\n'
        << "binder_mode = " << to_string(cfg.binder_mode) << '\n'
        << "firewall = " << fw_to_str(cfg.firewall) << '\n'
        << "bridge_name = " << cfg.bridge_name << '\n'
        << "bridge_cidr = " << cfg.bridge_cidr << '\n'
        << "adb_container_port = " << cfg.adb_container_port << '\n'
        << "adb_compat_port = " << cfg.adb_compat_port << '\n'
        << "adb_enabled = " << (cfg.adb_enabled ? "true" : "false") << '\n'
        << "adb_expose_lan = " << (cfg.adb_expose_lan ? "true" : "false") << '\n'
        << "overlayfs = " << (cfg.overlayfs ? "true" : "false") << '\n'
        << "gpu_mode = " << cfg.gpu_mode << '\n'
        << "nvidia_mode = " << cfg.nvidia_mode << '\n'
        << "nvidia_native_gl = " << (cfg.nvidia_native_gl ? "true" : "false") << '\n'
        << "refresh_rate_hz = " << cfg.refresh_rate_hz << '\n'
        << "wifi_mode = " << cfg.wifi_mode << '\n'
        << "web_port = " << cfg.web_port << '\n'
        << "web_bind = " << cfg.web_bind << '\n';
    return out.good();
}

std::string ConfigStore::instances_dir(const std::string& root_dir) {
    return root_dir + "/containers";
}

bool ConfigStore::save_instance(const std::string& root_dir, const ContainerInstance& inst, std::string& err) {
    if (!is_valid_instance_id(inst.id)) {
        err = "invalid instance id: " + inst.id;
        return false;
    }
    std::error_code ec;
    const fs::path dir = fs::path(instances_dir(root_dir)) / inst.id;
    fs::create_directories(dir, ec);
    if (ec) {
        err = "failed to create instance dir: " + ec.message();
        return false;
    }
    const fs::path file = dir / "instance.conf";
    std::ofstream out(file, std::ios::trunc);
    if (!out.is_open()) {
        err = "cannot write instance config: " + file.string();
        return false;
    }
    out << "id = " << inst.id << '\n'
        << "backend = " << to_string(inst.backend) << '\n'
        << "image_provider = " << inst.image_provider << '\n'
        << "image_path = " << inst.image_path << '\n'
        << "ipv4 = " << inst.ipv4 << '\n'
        << "adb_port = " << inst.adb_port << '\n'
        << "use_overlayfs = " << (inst.use_overlayfs ? "true" : "false") << '\n'
        << "wifi_bridging = " << (inst.wifi_bridging ? "true" : "false") << '\n'
        << "form_factor = " << inst.form_factor << '\n'
        << "width = " << inst.width << '\n'
        << "height = " << inst.height << '\n'
        << "dpi = " << inst.dpi << '\n'
        << "flavor = " << inst.flavor << '\n'
        << "cpu_max = " << inst.limits.cpu_max << '\n'
        << "memory_max = " << inst.limits.memory_max << '\n'
        << "pids_max = " << inst.limits.pids_max << '\n';
    return out.good();
}

bool ConfigStore::load_instance(const std::string& root_dir, const std::string& id,
                                ContainerInstance& out, std::string& err) {
    if (!is_valid_instance_id(id)) {
        err = "invalid instance id: " + id;
        return false;
    }
    const fs::path file = fs::path(instances_dir(root_dir)) / id / "instance.conf";
    std::ifstream in(file);
    if (!in.is_open()) {
        err = "instance not found: " + id;
        return false;
    }
    out = ContainerInstance{};
    out.id = id;
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = trim(line.substr(0, eq));
        const std::string val = trim(line.substr(eq + 1));

        if (key == "id") out.id = val;
        else if (key == "backend") out.backend = parse_backend(val);
        else if (key == "image_provider") out.image_provider = val;
        else if (key == "image_path") out.image_path = val;
        else if (key == "ipv4") out.ipv4 = val;
        else if (key == "adb_port") (void)parse_u16(val, out.adb_port);
        else if (key == "use_overlayfs") out.use_overlayfs = parse_bool(val, out.use_overlayfs);
        else if (key == "wifi_bridging") out.wifi_bridging = parse_bool(val, out.wifi_bridging);
        else if (key == "form_factor") out.form_factor = val;
        else if (key == "width") (void)parse_u32(val, out.width);
        else if (key == "height") (void)parse_u32(val, out.height);
        else if (key == "dpi") (void)parse_u32(val, out.dpi);
        else if (key == "flavor") out.flavor = val;
        else if (key == "cpu_max") out.limits.cpu_max = val;
        else if (key == "memory_max") out.limits.memory_max = val;
        else if (key == "pids_max") out.limits.pids_max = val;
    }
    return true;
}

bool ConfigStore::remove_instance(const std::string& root_dir, const std::string& id, std::string& err) {
    if (!is_valid_instance_id(id)) {
        err = "invalid instance id: " + id;
        return false;
    }
    std::error_code ec;
    const fs::path dir = fs::path(instances_dir(root_dir)) / id;
    if (!fs::exists(dir, ec)) {
        err = "instance not found: " + id;
        return false;
    }
    fs::remove_all(dir, ec);
    if (ec) {
        err = "failed to remove instance: " + ec.message();
        return false;
    }
    return true;
}

std::vector<ContainerInstance> ConfigStore::list_instances(const std::string& root_dir) {
    std::vector<ContainerInstance> result;
    std::error_code ec;
    const fs::path dir(instances_dir(root_dir));
    if (!fs::is_directory(dir, ec)) {
        return result;
    }
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (!entry.is_directory(ec)) continue;
        const std::string id = entry.path().filename().string();
        ContainerInstance inst;
        std::string err;
        if (load_instance(root_dir, id, inst, err)) {
            result.push_back(std::move(inst));
        }
    }
    std::sort(result.begin(), result.end(),
              [](const ContainerInstance& a, const ContainerInstance& b) { return a.id < b.id; });
    return result;
}

std::string ConfigStore::to_lxc_config(const GlobalConfig& global,
                                       const ContainerInstance& inst,
                                       const BinderNodes& binder_nodes) {
    std::ostringstream oss;
    const std::string rootfs = global.system_data_dir + "/containers/" + inst.id + "/rootfs";
    oss << "# Generated by Jimdroid (GPL-2.0-or-later)\n"
        << "lxc.rootfs.path = " << rootfs << '\n'
        << "lxc.uts.name = jimdroid-" << inst.id << '\n'
        << "lxc.arch = linux64\n"
        << "lxc.autodev = 1\n"
        << "lxc.pty.max = 1024\n"
        << "lxc.tty.max = 0\n"
        << "lxc.include = /usr/share/lxc/config/common.conf\n"
        << "\n# Networking (Docker-coexisting bridge)\n"
        << "lxc.net.0.type = veth\n"
        << "lxc.net.0.flags = up\n"
        << "lxc.net.0.link = " << global.bridge_name << '\n'
        << "lxc.net.0.name = eth0\n";
    if (!inst.ipv4.empty()) {
        oss << "lxc.net.0.ipv4.address = " << inst.ipv4 << "/24\n";
    }
    oss << "\n# Binder / Minder nodes\n"
        << "lxc.mount.entry = /dev/" << binder_nodes.binder << " dev/binder none bind,create=file,optional 0 0\n"
        << "lxc.mount.entry = /dev/" << binder_nodes.hwbinder << " dev/hwbinder none bind,create=file,optional 0 0\n"
        << "lxc.mount.entry = /dev/" << binder_nodes.vndbinder << " dev/vndbinder none bind,create=file,optional 0 0\n"
        << "\n# GPU & Display passthrough\n"
        << "lxc.mount.entry = /dev/dri dev/dri none bind,create=dir,optional 0 0\n"
        << "lxc.mount.entry = tmpfs run/xdg tmpfs mode=0755,create=dir 0 0\n"
        << "\n# Security & cgroup v2 isolation (Docker-safe)\n"
        << "lxc.init.cmd = /init androidboot.hardware=waydroid\n"
        << "lxc.cgroup2.devices.allow = a\n";
    if (!inst.limits.cpu_max.empty()) {
        oss << "lxc.cgroup2.cpu.max = " << inst.limits.cpu_max << '\n';
    }
    if (!inst.limits.memory_max.empty()) {
        oss << "lxc.cgroup2.memory.max = " << inst.limits.memory_max << '\n';
    }
    if (!inst.limits.pids_max.empty()) {
        oss << "lxc.cgroup2.pids.max = " << inst.limits.pids_max << '\n';
    }
    return oss.str();
}

} // namespace jimdroid
