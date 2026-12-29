#pragma once

#include "jimdroid/host_probe.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jimdroid {

// Clean-room C++20 reimplementation of waydroid-nvidia-0.4.0 driver mode & property rules.
enum class NvidiaDriverMode : std::uint8_t {
    Disabled,
    NvidiaProlapse, // Open-source NVK + Rust RM backend running inside guest
    GlibcShim,      // Host NVIDIA userspace driver (>= 550) via glibc-compat shims
    Venus,          // Vulkan over Unix socket (/run/waydroid-venus/venus.sock)
    Software,       // SwiftShader fallback (legacy Kepler/Fermi, <= 470, or missing modeset)
};

struct NvidiaStatus {
    bool gpu_present = false;
    bool module_loaded = false;
    bool drm_modeset_enabled = false;
    bool venus_socket_present = false;
    std::string driver_version; // e.g. "570.124.04"
    int driver_branch = 0;      // e.g. 570
    std::string render_node;    // selected by PCI vendor 0x10de
    NvidiaDriverMode selected_mode = NvidiaDriverMode::Disabled;
    bool native_gl = false;     // false = ANGLE (default), true = nvrm / nvnative
    std::vector<std::string> device_nodes;
    std::vector<std::string> lxc_mount_entries;
    std::vector<std::string> findings;
};

class NvidiaSupport {
public:
    static constexpr int kGlibcShimMinBranch = 550;
    static constexpr int kGlibcShimDmabufBranch = 535;
    static constexpr std::int64_t kSfSnapStockNs = 3'000'000;
    static constexpr std::uint32_t kMaxRefreshHz = 1000;
    static constexpr std::string_view kVenusSocket = "/run/waydroid-venus/venus.sock";

    [[nodiscard]] static std::string_view to_string(NvidiaDriverMode mode) noexcept;
    [[nodiscard]] static bool parse_mode(std::string_view text, NvidiaDriverMode& out) noexcept;

    // Parses "NVRM version: ... <x.y.z> " from /proc/driver/nvidia/version text.
    [[nodiscard]] static bool parse_driver_version(const std::string& proc_text,
                                                   std::string& version_out,
                                                   int& branch_out) noexcept;

    // Validates whether glibc-shim can run on the given driver branch.
    [[nodiscard]] static bool check_glibc_shim_branch(int branch, std::string& reason_out);

    // Computes SurfaceFlinger debug.sf.snap_to_same_vsync_within_ns for high-refresh (>166.7 Hz)
    // displays. Returns 0 when stock 3 ms window is sufficient (<= 166.7 Hz).
    [[nodiscard]] static std::int64_t snap_window_ns(double refresh_hz) noexcept;

    // Selects the NVIDIA render node strictly by PCI vendor ID (0x10de).
    [[nodiscard]] static std::string find_render_node(const HostProbeReport& host);

    // Inspects the live host and resolves the recommended/requested NVIDIA driver mode.
    [[nodiscard]] static NvidiaStatus inspect(const HostProbeReport& host,
                                              std::string_view requested_mode = "auto",
                                              bool native_gl = false);

    // Generates mode-derived Android properties (empty value = property must be absent).
    [[nodiscard]] static std::vector<std::pair<std::string, std::string>> mode_properties(
        NvidiaDriverMode mode,
        bool native_gl,
        double refresh_hz = 0.0);

    [[nodiscard]] static std::string format_text(const NvidiaStatus& st);
    [[nodiscard]] static std::string to_json(const NvidiaStatus& st);
};

} // namespace jimdroid
