#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

enum class FirewallBackend {
    Auto,
    Nftables,
    Iptables,
};

struct DockerCoexistReport {
    bool docker_detected = false;
    bool cgroup_v2 = false;
    bool br_netfilter_loaded = false;
    bool bridge_nf_call_iptables = false;
    bool ip_forward_enabled = false;
    bool dns_port53_busy = false;
    bool subnet_conflict = false;
    std::vector<std::string> docker_bridges; // docker0, br-*
    std::string cgroup_isolation_slice = "jimdroid.slice";
    std::uint32_t recommended_mtu = 1500;
    FirewallBackend firewall = FirewallBackend::Auto;
    std::string nft_path;
    std::string iptables_path;
    std::vector<std::string> findings;
    std::vector<std::string> recommended_rules;
    std::string nftables_ruleset;
    std::vector<std::string> iptables_commands;
    std::vector<std::string> teardown_commands;
    std::string lxc_coexist_snippet;
};

class DockerCoexist {
public:
    [[nodiscard]] static DockerCoexistReport inspect(
        FirewallBackend preferred = FirewallBackend::Auto,
        const std::string& bridge_name = "jimdroid0",
        const std::string& bridge_subnet = "192.168.240.0/24");

    [[nodiscard]] static std::string build_nftables_ruleset(
        const std::string& bridge_name,
        const std::string& bridge_subnet,
        bool docker_present);

    [[nodiscard]] static std::vector<std::string> build_iptables_commands(
        const std::string& bridge_name,
        const std::string& bridge_subnet,
        bool docker_present);

    [[nodiscard]] static std::vector<std::string> build_teardown_commands(
        const std::string& bridge_name,
        const std::string& bridge_subnet,
        bool docker_present);

    [[nodiscard]] static std::string build_lxc_coexist_snippet(
        const std::string& bridge_name,
        std::uint32_t mtu,
        bool cgroup_v2,
        bool br_netfilter_active);

    [[nodiscard]] static bool subnets_overlap(const std::string& a_cidr, const std::string& b_cidr) noexcept;
    [[nodiscard]] static bool parse_cidr(const std::string& cidr,
                                         std::uint32_t& network_out,
                                         std::uint32_t& mask_out) noexcept;
};

} // namespace jimdroid
