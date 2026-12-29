#include "jimdroid/wifi_bridge.hpp"

#include "jimdroid/proc.hpp"

#include <algorithm>
#include <filesystem>

namespace jimdroid {

bool WifiBridge::hwsim_module_present() {
    std::error_code ec;
    return std::filesystem::exists("/sys/module/mac80211_hwsim", ec) ||
           std::filesystem::exists("/sys/class/mac80211_hwsim", ec);
}

std::vector<std::string> WifiBridge::list_phys() {
    namespace fs = std::filesystem;
    std::vector<std::string> out;
    std::error_code ec;
    if (!fs::is_directory("/sys/class/ieee80211", ec)) return out;
    for (const auto& e : fs::directory_iterator("/sys/class/ieee80211", ec)) {
        out.push_back(e.path().filename().string());
    }
    std::sort(out.begin(), out.end());
    return out;
}

WifiBridgePlan WifiBridge::build_plan(const std::string& container_netns_pid,
                                      const std::string& preferred_wlan,
                                      bool mandatory_wifi) {
    WifiBridgePlan p;
    p.hwsim_available = hwsim_module_present();
    p.iw_available = !Proc::find_in_path("iw").empty();
    p.phys = list_phys();

    if (!preferred_wlan.empty() && p.iw_available && !p.phys.empty()) {
        p.mode = "host-wlan";
        p.iface_or_phy = p.phys.front();
        p.setup_commands = {
            {"iw", "phy", p.iface_or_phy, "set", "netns", container_netns_pid},
        };
        p.teardown_commands = {
            {"nsenter", "-t", container_netns_pid, "-n", "iw", "phy", p.iface_or_phy, "set", "netns", "1"},
        };
        p.notes = "Moves physical WLAN phy into container netns; host loses Wi-Fi until teardown.";
        return p;
    }

    if (p.hwsim_available && p.iw_available) {
        p.mode = "hwsim";
        p.iface_or_phy = "hwsim0";
        p.setup_commands = {
            {"iw", "phy", "phy0", "set", "netns", container_netns_pid},
        };
        p.teardown_commands = {
            {"nsenter", "-t", container_netns_pid, "-n", "iw", "phy", "phy0", "set", "netns", "1"},
        };
        p.notes = "Uses virtual mac80211_hwsim radio (host keeps real Wi-Fi intact).";
        return p;
    }

    if (mandatory_wifi) {
        p.mode = "virtual-wifi";
        p.iface_or_phy = "wlan0";
        p.notes = "Mandatory Wi-Fi bridge enabled for compat mode (virtual Wi-Fi state stub backed by host network).";
        return p;
    }

    p.mode = "ethernet";
    p.iface_or_phy = "jimdroid0";
    p.notes = "Default Ethernet bridge on jimdroid0; load mac80211_hwsim or pass --wlan for real Wi-Fi.";
    return p;
}

} // namespace jimdroid
