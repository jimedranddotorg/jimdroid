#include "jimdroid/nvidia_support.hpp"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace jimdroid {

namespace {

namespace fs = std::filesystem;

std::string read_text(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) return {};
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

bool read_modeset_enabled() {
    const std::string txt = read_text("/sys/module/nvidia_drm/parameters/modeset");
    return !txt.empty() && (txt[0] == 'Y' || txt[0] == 'y' || txt[0] == '1');
}

std::string json_esc(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

} // namespace

std::string_view NvidiaSupport::to_string(NvidiaDriverMode mode) noexcept {
    switch (mode) {
        case NvidiaDriverMode::Disabled: return "disabled";
        case NvidiaDriverMode::NvidiaProlapse: return "nvidia-prolapse";
        case NvidiaDriverMode::GlibcShim: return "glibc-shim";
        case NvidiaDriverMode::Venus: return "venus";
        case NvidiaDriverMode::Software: return "software";
    }
    return "disabled";
}

bool NvidiaSupport::parse_mode(std::string_view text, NvidiaDriverMode& out) noexcept {
    if (text == "disabled" || text == "off" || text == "none") {
        out = NvidiaDriverMode::Disabled;
        return true;
    }
    if (text == "nvidia-prolapse" || text == "prolapse") {
        out = NvidiaDriverMode::NvidiaProlapse;
        return true;
    }
    if (text == "glibc-shim" || text == "shim") {
        out = NvidiaDriverMode::GlibcShim;
        return true;
    }
    if (text == "venus") {
        out = NvidiaDriverMode::Venus;
        return true;
    }
    if (text == "software" || text == "swiftshader") {
        out = NvidiaDriverMode::Software;
        return true;
    }
    return false;
}

bool NvidiaSupport::parse_driver_version(const std::string& proc_text,
                                         std::string& version_out,
                                         int& branch_out) noexcept {
    version_out.clear();
    branch_out = 0;

    std::istringstream iss(proc_text);
    std::string line;
    while (std::getline(iss, line)) {
        if (line.rfind("NVRM version:", 0) != 0) continue;
        // Scan tokens for <digits>.<digits>[.<digits>]
        std::istringstream ls(line);
        std::string tok;
        while (ls >> tok) {
            int dots = 0;
            bool ok = !tok.empty() && std::isdigit(static_cast<unsigned char>(tok.front()));
            for (unsigned char c : tok) {
                if (c == '.') ++dots;
                else if (!std::isdigit(c)) { ok = false; break; }
            }
            if (ok && dots >= 1 && dots <= 2 && std::isdigit(static_cast<unsigned char>(tok.back()))) {
                version_out = tok;
                const auto dot = tok.find('.');
                try {
                    branch_out = std::stoi(tok.substr(0, dot));
                } catch (...) {
                    branch_out = 0;
                }
                return branch_out > 0;
            }
        }
    }
    return false;
}

bool NvidiaSupport::check_glibc_shim_branch(int branch, std::string& reason_out) {
    if (branch <= 0) {
        reason_out = "unknown NVIDIA driver branch";
        return false;
    }
    if (branch < kGlibcShimDmabufBranch) {
        reason_out = "driver branch " + std::to_string(branch) + " (< 535) lacks dma-buf and DRM format modifier support";
        return false;
    }
    if (branch < kGlibcShimMinBranch) {
        reason_out = "driver branch " + std::to_string(branch) + " (< 550) lacks sync_file fence import/export";
        return false;
    }
    reason_out = "driver branch " + std::to_string(branch) + " supports glibc-shim";
    return true;
}

std::int64_t NvidiaSupport::snap_window_ns(double refresh_hz) noexcept {
    if (refresh_hz <= 0.0 || refresh_hz > static_cast<double>(kMaxRefreshHz)) {
        return 0;
    }
    const auto half_period = static_cast<std::int64_t>(1'000'000'000.0 / refresh_hz) / 2;
    return (half_period < kSfSnapStockNs) ? half_period : 0;
}

std::string NvidiaSupport::find_render_node(const HostProbeReport& host) {
    for (const auto& g : host.gpus) {
        if (g.is_nvidia && !g.render_node.empty()) {
            return g.render_node;
        }
    }
    return {};
}

NvidiaStatus NvidiaSupport::inspect(const HostProbeReport& host,
                                    std::string_view requested_mode,
                                    bool native_gl) {
    NvidiaStatus st;
    std::error_code ec;
    st.gpu_present = host.has_nvidia;
    st.render_node = find_render_node(host);
    st.venus_socket_present = fs::exists(std::string(kVenusSocket), ec);
    st.drm_modeset_enabled = read_modeset_enabled();

    const std::string proc_txt = read_text("/proc/driver/nvidia/version");
    if (!proc_txt.empty()) {
        st.module_loaded = parse_driver_version(proc_txt, st.driver_version, st.driver_branch);
    }

    if (!st.gpu_present && !st.module_loaded) {
        st.selected_mode = NvidiaDriverMode::Disabled;
        st.findings.push_back("No NVIDIA GPU or kernel module detected.");
        return st;
    }

    // Enumerate NVIDIA device nodes to bind-mount into container.
    for (const char* dev : {"/dev/nvidiactl", "/dev/nvidia-modeset", "/dev/nvidia0"}) {
        if (fs::exists(dev, ec)) {
            st.device_nodes.emplace_back(dev);
        }
    }
    if (!st.render_node.empty()) {
        st.device_nodes.push_back(st.render_node);
    }

    NvidiaDriverMode explicit_mode = NvidiaDriverMode::Disabled;
    const bool has_explicit = (requested_mode != "auto" && !requested_mode.empty()) &&
                              parse_mode(requested_mode, explicit_mode);

    if (has_explicit) {
        st.selected_mode = explicit_mode;
    } else if (!st.module_loaded || !st.drm_modeset_enabled) {
        st.selected_mode = NvidiaDriverMode::Software;
        if (!st.module_loaded) st.findings.push_back("NVIDIA kernel module not loaded; falling back to software rendering.");
        if (!st.drm_modeset_enabled) st.findings.push_back("nvidia-drm.modeset=1 is required for hardware acceleration.");
    } else if (st.driver_branch > 0 && st.driver_branch < kGlibcShimDmabufBranch) {
        st.selected_mode = NvidiaDriverMode::Software;
        st.findings.push_back("NVIDIA driver branch " + std::to_string(st.driver_branch) +
                              " is too old (<= 470/535); falling back to software rendering.");
    } else {
        // Default matching waydroid-nvidia: nvidia-prolapse (widest support + Codec2 decode)
        st.selected_mode = NvidiaDriverMode::NvidiaProlapse;
        st.findings.push_back("NVIDIA driver " + st.driver_version +
                              " ready; defaulting to nvidia-prolapse (ANGLE GLES by default).");
    }

    // Venus has no native GL driver; clamp native_gl off there.
    st.native_gl = (st.selected_mode == NvidiaDriverMode::Venus) ? false : native_gl;
    if (native_gl && st.selected_mode == NvidiaDriverMode::Venus) {
        st.findings.push_back("native_gl is not supported in venus mode; using ANGLE.");
    }

    if (st.selected_mode == NvidiaDriverMode::GlibcShim && st.module_loaded) {
        std::string reason;
        if (!check_glibc_shim_branch(st.driver_branch, reason)) {
            st.findings.push_back(reason);
        }
    }

    if (st.selected_mode == NvidiaDriverMode::Venus && !st.venus_socket_present) {
        st.findings.push_back("Venus socket " + std::string(kVenusSocket) + " not present (start wd-venus service).");
    }

    // Build LXC bind entries matching waydroid-nvidia-0.4.0 conventions.
    if (st.selected_mode == NvidiaDriverMode::Venus) {
        const fs::path vdir = fs::path(std::string(kVenusSocket)).parent_path();
        st.lxc_mount_entries.push_back("lxc.mount.entry = " + vdir.string() + " dev/venus none rbind,create=dir 0 0");
    } else if (st.selected_mode == NvidiaDriverMode::NvidiaProlapse ||
               st.selected_mode == NvidiaDriverMode::GlibcShim) {
        for (const auto& d : st.device_nodes) {
            const std::string rel = d.size() > 1 && d[0] == '/' ? d.substr(1) : d;
            st.lxc_mount_entries.push_back("lxc.mount.entry = " + d + " " + rel + " none bind,create=file 0 0");
        }
    }

    return st;
}

std::vector<std::pair<std::string, std::string>> NvidiaSupport::mode_properties(
    NvidiaDriverMode mode,
    bool native_gl,
    double refresh_hz) {
    std::vector<std::pair<std::string, std::string>> props;
    switch (mode) {
        case NvidiaDriverMode::Disabled:
            return props;
        case NvidiaDriverMode::Software:
            props.emplace_back("ro.hardware.gralloc", "default");
            props.emplace_back("ro.hardware.egl", "swiftshader");
            break;
        case NvidiaDriverMode::Venus:
            props.emplace_back("ro.hardware.vulkan", "virtio");
            props.emplace_back("ro.hardware.egl", "angle");
            props.emplace_back("mesa.vn.debug", "vtest");
            props.emplace_back("mesa.vtest.socket.name", "/dev/venus/venus.sock");
            break;
        case NvidiaDriverMode::NvidiaProlapse:
            props.emplace_back("ro.hardware.vulkan", "nvidia");
            props.emplace_back("ro.hardware.egl", native_gl ? "nvrm" : "angle");
            props.emplace_back("ro.zygote.disable_gl_preload", "true");
            break;
        case NvidiaDriverMode::GlibcShim:
            props.emplace_back("ro.hardware.vulkan", "nvidia");
            props.emplace_back("ro.hardware.egl", native_gl ? "nvnative" : "angle");
            props.emplace_back("ro.zygote.disable_gl_preload", "true");
            break;
    }

    const auto snap = snap_window_ns(refresh_hz);
    if (snap > 0 && mode != NvidiaDriverMode::Software) {
        props.emplace_back("debug.sf.snap_to_same_vsync_within_ns", std::to_string(snap));
    }
    return props;
}

std::string NvidiaSupport::format_text(const NvidiaStatus& st) {
    std::ostringstream o;
    o << "NVIDIA Support (waydroid-nvidia reimplementation)\n"
      << "  gpu present   : " << (st.gpu_present ? "yes" : "no") << '\n'
      << "  module loaded : " << (st.module_loaded ? ("yes (" + st.driver_version + ")") : "no") << '\n'
      << "  drm modeset   : " << (st.drm_modeset_enabled ? "enabled" : "disabled") << '\n'
      << "  render node   : " << (st.render_node.empty() ? "(none)" : st.render_node) << '\n'
      << "  selected mode : " << to_string(st.selected_mode)
      << (st.native_gl ? " (native GL)" : " (ANGLE)") << '\n'
      << "  venus socket  : " << (st.venus_socket_present ? "present" : "absent") << '\n';
    for (const auto& f : st.findings) {
        o << "  - " << f << '\n';
    }
    if (!st.lxc_mount_entries.empty()) {
        o << "  LXC entries:\n";
        for (const auto& e : st.lxc_mount_entries) {
            o << "    " << e << '\n';
        }
    }
    return o.str();
}

std::string NvidiaSupport::to_json(const NvidiaStatus& st) {
    std::ostringstream o;
    o << "{\"gpu_present\":" << (st.gpu_present ? "true" : "false")
      << ",\"module_loaded\":" << (st.module_loaded ? "true" : "false")
      << ",\"drm_modeset_enabled\":" << (st.drm_modeset_enabled ? "true" : "false")
      << ",\"driver_version\":\"" << json_esc(st.driver_version)
      << "\",\"driver_branch\":" << st.driver_branch
      << ",\"render_node\":\"" << json_esc(st.render_node)
      << "\",\"selected_mode\":\"" << to_string(st.selected_mode)
      << "\",\"native_gl\":" << (st.native_gl ? "true" : "false")
      << ",\"venus_socket_present\":" << (st.venus_socket_present ? "true" : "false")
      << ",\"findings\":[";
    for (std::size_t i = 0; i < st.findings.size(); ++i) {
        if (i) o << ',';
        o << '"' << json_esc(st.findings[i]) << '"';
    }
    o << "]}";
    return o.str();
}

} // namespace jimdroid
