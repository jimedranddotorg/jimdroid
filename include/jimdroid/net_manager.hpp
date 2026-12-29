#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace jimdroid {

struct NetBridgePlan {
    std::string bridge_name = "jimdroid0";
    std::string gateway_cidr = "192.168.240.1/24";
    std::string subnet_cidr = "192.168.240.0/24";
    std::string gateway_ip = "192.168.240.1";
    std::vector<std::vector<std::string>> up_commands;
    std::vector<std::vector<std::string>> down_commands;
};

class NetManager {
public:
    explicit NetManager(std::string lease_file_path);

    bool load_leases(std::string& err);
    bool save_leases(std::string& err) const;

    // Allocates or returns the existing deterministic IPv4 lease for instance_id
    // within the configured /24 subnet (gateway is .1, container leases start at .10).
    [[nodiscard]] std::string allocate_ip(const std::string& instance_id,
                                          const std::string& subnet_prefix = "192.168.240");
    bool release_ip(const std::string& instance_id);
    [[nodiscard]] std::string get_ip(const std::string& instance_id) const;
    [[nodiscard]] const std::map<std::string, std::string>& leases() const noexcept { return leases_; }

    // Builds real `ip` commands to bring up / tear down the jimdroid0 bridge.
    [[nodiscard]] static NetBridgePlan build_bridge_plan(const std::string& bridge_name = "jimdroid0",
                                                         const std::string& gateway_cidr = "192.168.240.1/24");
    [[nodiscard]] static OpResult apply_bridge_up(const NetBridgePlan& plan);
    [[nodiscard]] static OpResult apply_bridge_down(const NetBridgePlan& plan);

private:
    std::string lease_file_path_;
    std::map<std::string, std::string> leases_;
};

} // namespace jimdroid
