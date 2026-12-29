#include "jimdroid/hardware_bridges.hpp"

#include <sstream>

namespace jimdroid {

namespace {

std::string json_esc(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else out.push_back(c);
    }
    return out;
}

} // namespace

HardwareBridgePlan HardwareBridges::plan(const HostProbeReport& host, const ContainerInstance& inst) {
    HardwareBridgePlan p;

    // 1. Camera (V4L2 / PipeWire)
    BridgeStatus cam;
    cam.name = "camera";
    cam.available = !host.cameras.empty();
    cam.backend = cam.available ? "v4l2" : "mock";
    cam.detail = cam.available ? (std::to_string(host.cameras.size()) + " V4L2 device(s)") : "no V4L2 device; virtual camera fallback";
    cam.device_nodes = host.cameras;
    if (cam.available) {
        p.lxc_mount_entries.push_back("lxc.mount.entry = " + host.cameras.front() + " dev/video0 none bind,create=file,optional 0 0");
        p.nspawn_bind_args.push_back("--bind=" + host.cameras.front() + ":/dev/video0");
    }
    p.bridges.push_back(std::move(cam));

    // 2. Wi-Fi / Network (mandatory in compat, optional WLAN borrowing in containers)
    const bool is_compat = (inst.backend == BackendKind::Compat);
    BridgeStatus wifi;
    wifi.name = "wifi";
    wifi.required = is_compat;
    if (is_compat) {
        wifi.available = true;
        wifi.backend = host.wlan_ifaces.empty() ? "virtual-wifi" : "host-wlan";
        wifi.detail = "mandatory Wi-Fi bridge in compat mode";
    } else if (inst.wifi_bridging && !host.wlan_ifaces.empty()) {
        wifi.available = true;
        wifi.backend = "host-wlan";
        wifi.detail = "borrowing host WLAN interface " + host.wlan_ifaces.front();
        wifi.device_nodes = host.wlan_ifaces;
    } else {
        wifi.available = true;
        wifi.backend = "ethernet";
        wifi.detail = "Ethernet via shared jimdroid0 bridge";
    }
    p.bridges.push_back(std::move(wifi));

    // 3. Bluetooth (BlueZ / HCI)
    BridgeStatus bt;
    bt.name = "bluetooth";
    bt.available = !host.bt_adapters.empty();
    bt.backend = bt.available ? "bluez" : "stub";
    bt.detail = bt.available ? (std::to_string(host.bt_adapters.size()) + " adapter(s)") : "no Bluetooth adapter; stubbed";
    bt.device_nodes = host.bt_adapters;
    p.bridges.push_back(std::move(bt));

    // 4. Microphone / Audio (PipeWire default, PulseAudio fallback)
    BridgeStatus mic;
    mic.name = "microphone";
    mic.available = host.has_pipewire || host.has_pulseaudio;
    mic.backend = host.has_pipewire ? "pipewire" : (host.has_pulseaudio ? "pulseaudio" : "none");
    mic.detail = mic.available ? "audio capture bridged via " + mic.backend : "no audio server socket detected";
    p.bridges.push_back(std::move(mic));

    // 5. GPS / Location
    p.bridges.push_back({
        .name = "gps",
        .available = true,
        .required = false,
        .backend = "geoclue2+mock",
        .detail = "GeoClue2 integration with developer mock coordinates",
        .device_nodes = {},
    });

    // 6. Sensors (IIO / mock sliders)
    p.bridges.push_back({
        .name = "sensors",
        .available = true,
        .required = false,
        .backend = "iio+mock",
        .detail = "IIO sensor forwarding with mock sliders fallback",
        .device_nodes = {},
    });

    // 7. Clipboard & Drag-and-Drop
    p.bridges.push_back({
        .name = "clipboard",
        .available = host.has_wayland || host.has_x11,
        .required = false,
        .backend = host.has_wayland ? "wayland" : (host.has_x11 ? "x11" : "none"),
        .detail = "bidirectional clipboard and file drag-and-drop bridge",
        .device_nodes = {},
    });

    // 8. Notifications
    p.bridges.push_back({
        .name = "notifications",
        .available = true,
        .required = false,
        .backend = "dbus-fdo",
        .detail = "org.freedesktop.Notifications bridge",
        .device_nodes = {},
    });

    // 9. USB / Gamepad passthrough
    p.bridges.push_back({
        .name = "usb-gamepad",
        .available = true,
        .required = false,
        .backend = "evdev",
        .detail = "hotplug evdev/gamepad forwarding",
        .device_nodes = {},
    });

    return p;
}

std::string HardwareBridges::to_json(const HardwareBridgePlan& plan) {
    std::ostringstream o;
    o << "{\"bridges\":[";
    for (std::size_t i = 0; i < plan.bridges.size(); ++i) {
        if (i) o << ',';
        const auto& b = plan.bridges[i];
        o << "{\"name\":\"" << json_esc(b.name)
          << "\",\"available\":" << (b.available ? "true" : "false")
          << ",\"required\":" << (b.required ? "true" : "false")
          << ",\"backend\":\"" << json_esc(b.backend)
          << "\",\"detail\":\"" << json_esc(b.detail) << "\"}";
    }
    o << "]}";
    return o.str();
}

} // namespace jimdroid
