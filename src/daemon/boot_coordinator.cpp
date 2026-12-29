#include "jimdroid/boot_coordinator.hpp"

#include <filesystem>
#include <sstream>

namespace jimdroid {

BootPlan BootCoordinator::build_plan(const GlobalConfig& global,
                                     const ContainerInstance& inst,
                                     const std::string& system_img,
                                     const std::string& vendor_img,
                                     const HostProbeReport& host) {
    BootPlan p;
    p.instance_id = inst.id;
    p.backend = inst.backend;
    p.adb_port = inst.adb_port;

    // 1. Binder / Minder probe
    const auto bres = BinderAllocator::allocate(inst.id, global.binder_mode, p.binder);
    p.steps.push_back({"binder", bres.ok, bres.message});

    // 2. Docker + LXC coexistence inspection
    std::string subnet = "192.168.240.0/24";
    if (const auto dot = global.bridge_cidr.rfind('.'); dot != std::string::npos) {
        const auto slash = global.bridge_cidr.find('/', dot);
        const std::string prefix = (slash == std::string::npos) ? "24" : global.bridge_cidr.substr(slash + 1);
        subnet = global.bridge_cidr.substr(0, dot) + ".0/" + prefix;
    }
    p.docker = DockerCoexist::inspect(global.firewall, global.bridge_name, subnet);
    p.steps.push_back({"docker-coexist", !p.docker.subnet_conflict,
                       p.docker.docker_detected ? "Docker detected; DOCKER-USER rules prepared" : "No Docker conflict"});

    // 3. Bridge & IP lease allocation
    p.bridge = NetManager::build_bridge_plan(global.bridge_name, global.bridge_cidr);
    if (!inst.ipv4.empty()) {
        p.assigned_ip = inst.ipv4;
    } else {
        std::string lease_prefix = "192.168.240";
        if (const auto dot = p.bridge.gateway_ip.rfind('.'); dot != std::string::npos) {
            lease_prefix = p.bridge.gateway_ip.substr(0, dot);
        }
        NetManager nm(global.system_data_dir + "/leases.conf");
        std::string err;
        (void)nm.load_leases(err);
        p.assigned_ip = nm.allocate_ip(inst.id, lease_prefix);
    }
    p.steps.push_back({"network", !p.assigned_ip.empty(),
                       "bridge=" + p.bridge.bridge_name + " ip=" + p.assigned_ip});

    // 4. Hardware bridges
    p.bridges = HardwareBridges::plan(host, inst);
    p.steps.push_back({"hardware-bridges", true,
                       std::to_string(p.bridges.bridges.size()) + " bridge(s) planned"});

    // 5. Android properties
    const bool has_ashmem = std::filesystem::exists("/dev/ashmem");
    p.props = PropsGenerator::generate(global, inst, host, has_ashmem);
    p.steps.push_back({"properties", true,
                       std::to_string(p.props.size()) + " Android properties generated"});

    // 6. Rootfs mount plan
    const std::string cdir = ConfigStore::instances_dir(global.system_data_dir) + "/" + inst.id;
    p.mount = RootfsMount::build_plan(cdir, system_img, vendor_img, inst.use_overlayfs);
    p.steps.push_back({"mount", true,
                       std::to_string(p.mount.mount_commands.size()) + " mount steps (" +
                           (inst.use_overlayfs ? "overlayfs" : "loop-ro") + ")"});

    // 7. LXC config generation
    ContainerInstance effective = inst;
    effective.ipv4 = p.assigned_ip;
    p.lxc_config = ConfigStore::to_lxc_config(global, effective, p.binder.nodes);
    p.steps.push_back({"backend-config", true, "generated " + std::string(to_string(inst.backend)) + " config"});

    return p;
}

std::string BootCoordinator::format_summary(const BootPlan& p) {
    std::ostringstream o;
    o << "Boot plan for '" << p.instance_id << "' (backend=" << to_string(p.backend)
      << ", ip=" << p.assigned_ip << ", adb=" << p.adb_port << ")\n";
    for (std::size_t i = 0; i < p.steps.size(); ++i) {
        const auto& s = p.steps[i];
        o << "  " << (i + 1) << ". [" << (s.ok ? "ok" : "warn") << "] "
          << s.phase << ": " << s.detail << '\n';
    }
    return o.str();
}

std::string BootCoordinator::to_json(const BootPlan& p) {
    std::ostringstream o;
    o << "{\"instance_id\":\"" << p.instance_id
      << "\",\"backend\":\"" << to_string(p.backend)
      << "\",\"assigned_ip\":\"" << p.assigned_ip
      << "\",\"adb_port\":" << p.adb_port
      << ",\"docker_detected\":" << (p.docker.docker_detected ? "true" : "false")
      << ",\"subnet_conflict\":" << (p.docker.subnet_conflict ? "true" : "false")
      << ",\"steps\":[";
    for (std::size_t i = 0; i < p.steps.size(); ++i) {
        if (i) o << ',';
        const auto& s = p.steps[i];
        o << "{\"phase\":\"" << s.phase << "\",\"ok\":" << (s.ok ? "true" : "false") << "}";
    }
    o << "]}";
    return o.str();
}

} // namespace jimdroid
