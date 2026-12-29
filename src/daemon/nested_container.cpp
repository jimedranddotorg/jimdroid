#include "jimdroid/nested_container.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace jimdroid {

namespace {

namespace fs = std::filesystem;

std::string read_file_text(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) return {};
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

} // namespace

bool NestedContainer::has_capability_bit(const std::string& status_text, std::uint32_t cap_bit) noexcept {
    const std::string key = "CapEff:";
    const auto pos = status_text.find(key);
    if (pos == std::string::npos) return false;
    std::size_t i = pos + key.size();
    while (i < status_text.size() && (status_text[i] == ' ' || status_text[i] == '\t')) ++i;
    std::size_t end = status_text.find('\n', i);
    const std::string hex = status_text.substr(i, end == std::string::npos ? std::string::npos : end - i);
    try {
        const unsigned long long mask = std::stoull(hex, nullptr, 16);
        return (mask & (1ULL << cap_bit)) != 0ULL;
    } catch (...) {
        return false;
    }
}

NestedContainerReport NestedContainer::inspect() {
    NestedContainerReport r;
    std::error_code ec;

    const std::string cgroup = read_file_text("/proc/1/cgroup");
    if (fs::exists("/.dockerenv", ec)) {
        r.running_in_container = true;
        r.runtime_hint = "docker";
    } else if (fs::exists("/run/.containerenv", ec)) {
        r.running_in_container = true;
        r.runtime_hint = "podman";
    } else if (cgroup.find("docker") != std::string::npos) {
        r.running_in_container = true;
        r.runtime_hint = "docker";
    } else if (cgroup.find("libpod") != std::string::npos || cgroup.find("podman") != std::string::npos) {
        r.running_in_container = true;
        r.runtime_hint = "podman";
    } else if (cgroup.find("/lxc/") != std::string::npos || std::getenv("container") != nullptr) {
        const char* cv = std::getenv("container");
        r.running_in_container = true;
        r.runtime_hint = (cv && std::string(cv) == "systemd-nspawn") ? "systemd-nspawn" : "lxc";
    } else {
        r.runtime_hint = "host";
    }

    // Binder / Minder check (works inside nested container as long as host passes device)
    if (fs::exists("/dev/minder", ec)) {
        r.binder_or_minder_present = true;
        r.binder_device = "/dev/minder";
    } else if (fs::exists("/dev/binderfs/binder-control", ec)) {
        r.binder_or_minder_present = true;
        r.binder_device = "/dev/binderfs/binder-control";
    } else if (fs::exists("/dev/binder", ec)) {
        r.binder_or_minder_present = true;
        r.binder_device = "/dev/binder";
    }

    r.has_dri = fs::is_directory("/dev/dri", ec);

    const std::string status_txt = read_file_text("/proc/self/status");
    r.has_net_admin_cap = has_capability_bit(status_txt, 12); // CAP_NET_ADMIN
    r.has_sys_admin_cap = has_capability_bit(status_txt, 21); // CAP_SYS_ADMIN

    r.nested_ready = r.binder_or_minder_present && (r.has_sys_admin_cap || !r.running_in_container);

    if (r.running_in_container) {
        r.findings.push_back("Running inside container runtime: " + r.runtime_hint);
    } else {
        r.findings.push_back("Running directly on host (not nested).");
    }
    if (r.binder_or_minder_present) {
        r.findings.push_back("Host binder/minder passed through: " + r.binder_device);
    } else {
        r.findings.push_back("Missing /dev/minder or /dev/binderfs — pass from host to run Android inside container.");
    }
    if (r.running_in_container && !r.has_sys_admin_cap) {
        r.findings.push_back("Missing CAP_SYS_ADMIN (needed for nested OverlayFS/LXC mounts).");
    }
    if (!r.has_dri) {
        r.findings.push_back("/dev/dri absent — software rendering (SwiftShader/llvmpipe) will be used.");
    }

    const std::string binder_arg = r.binder_device.empty() ? "/dev/minder:/dev/minder"
                                                           : (r.binder_device + ":" + r.binder_device);
    r.recommended_docker_args = {
        "--cap-add=SYS_ADMIN",
        "--cap-add=NET_ADMIN",
        "--device=" + binder_arg,
        "--device=/dev/dri:/dev/dri",
        "-v", "/run/user/1000/wayland-0:/run/xdg/wayland-0",
        "-v", "/run/user/1000/pipewire-0:/run/xdg/pipewire-0",
        "--security-opt", "seccomp=unconfined",
    };
    r.recommended_podman_args = r.recommended_docker_args;
    r.recommended_podman_args.push_back("--security-opt");
    r.recommended_podman_args.push_back("label=disable");

    return r;
}

std::string NestedContainer::format_text(const NestedContainerReport& r) {
    std::ostringstream o;
    o << "Nested container check\n"
      << "  in container : " << (r.running_in_container ? ("yes (" + r.runtime_hint + ")") : "no (host)") << '\n'
      << "  binder/minder: " << (r.binder_or_minder_present ? r.binder_device : "MISSING") << '\n'
      << "  /dev/dri     : " << (r.has_dri ? "present" : "missing (software fallback)") << '\n'
      << "  caps         : NET_ADMIN=" << (r.has_net_admin_cap ? "yes" : "no")
      << " SYS_ADMIN=" << (r.has_sys_admin_cap ? "yes" : "no") << '\n'
      << "  nested ready : " << (r.nested_ready ? "yes" : "no") << '\n';
    for (const auto& f : r.findings) {
        o << "  - " << f << '\n';
    }
    o << "Recommended docker run flags:\n  docker run";
    for (const auto& a : r.recommended_docker_args) o << ' ' << a;
    o << " <image>\n";
    return o.str();
}

std::string NestedContainer::to_json(const NestedContainerReport& r) {
    std::ostringstream o;
    o << "{\"running_in_container\":" << (r.running_in_container ? "true" : "false")
      << ",\"runtime_hint\":\"" << r.runtime_hint
      << "\",\"binder_or_minder_present\":" << (r.binder_or_minder_present ? "true" : "false")
      << ",\"binder_device\":\"" << r.binder_device
      << "\",\"has_dri\":" << (r.has_dri ? "true" : "false")
      << ",\"has_net_admin_cap\":" << (r.has_net_admin_cap ? "true" : "false")
      << ",\"has_sys_admin_cap\":" << (r.has_sys_admin_cap ? "true" : "false")
      << ",\"nested_ready\":" << (r.nested_ready ? "true" : "false") << "}";
    return o.str();
}

} // namespace jimdroid
