#pragma once

#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/hardware_bridges.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/net_manager.hpp"
#include "jimdroid/props_gen.hpp"
#include "jimdroid/rootfs_mount.hpp"

#include <string>
#include <vector>

namespace jimdroid {

struct BootStep {
    std::string phase;
    bool ok = false;
    std::string detail;
};

struct BootPlan {
    std::string instance_id;
    BackendKind backend = BackendKind::Lxc;
    BinderAllocation binder;
    DockerCoexistReport docker;
    NetBridgePlan bridge;
    HardwareBridgePlan bridges;
    PropsGenerator::PropList props;
    MountPlan mount;
    std::string assigned_ip;
    std::uint16_t adb_port = 5505;
    std::vector<BootStep> steps;
    std::string lxc_config;
};

class BootCoordinator {
public:
    [[nodiscard]] static BootPlan build_plan(const GlobalConfig& global,
                                             const ContainerInstance& inst,
                                             const std::string& system_img,
                                             const std::string& vendor_img,
                                             const HostProbeReport& host);
    [[nodiscard]] static std::string format_summary(const BootPlan& plan);
    [[nodiscard]] static std::string to_json(const BootPlan& plan);
};

} // namespace jimdroid
