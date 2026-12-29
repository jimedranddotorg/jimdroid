#pragma once

#include <string>
#include <vector>

namespace jimdroid {

struct WifiBridgePlan {
    bool hwsim_available = false;
    bool iw_available = false;
    std::string mode; // host-wlan | hwsim | virtual-wifi | ethernet
    std::string iface_or_phy;
    std::vector<std::string> phys;
    std::vector<std::vector<std::string>> setup_commands;
    std::vector<std::vector<std::string>> teardown_commands;
    std::string notes;
};

class WifiBridge {
public:
    [[nodiscard]] static bool hwsim_module_present();
    [[nodiscard]] static std::vector<std::string> list_phys();
    [[nodiscard]] static WifiBridgePlan build_plan(const std::string& container_netns_pid,
                                                   const std::string& preferred_wlan = {},
                                                   bool mandatory_wifi = false);
};

} // namespace jimdroid
