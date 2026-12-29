#include "jimdroid/net_manager.hpp"

#include "jimdroid/proc.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <set>

namespace jimdroid {

namespace {

std::string trim(std::string s) {
    auto not_ws = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_ws));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_ws).base(), s.end());
    return s;
}

std::string extract_gateway_ip(const std::string& cidr) {
    const auto slash = cidr.find('/');
    return (slash == std::string::npos) ? cidr : cidr.substr(0, slash);
}

std::string extract_subnet_cidr(const std::string& gateway_cidr) {
    const std::string ip = extract_gateway_ip(gateway_cidr);
    const auto slash = gateway_cidr.find('/');
    const std::string prefix = (slash == std::string::npos) ? "24" : gateway_cidr.substr(slash + 1);
    const auto dot = ip.rfind('.');
    if (dot == std::string::npos) return ip + "/" + prefix;
    return ip.substr(0, dot) + ".0/" + prefix;
}

} // namespace

NetManager::NetManager(std::string lease_file_path)
    : lease_file_path_(std::move(lease_file_path)) {}

bool NetManager::load_leases(std::string& err) {
    std::ifstream in(lease_file_path_);
    if (!in.is_open()) {
        err = "cannot open lease file: " + lease_file_path_;
        return false;
    }
    leases_.clear();
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string id = trim(line.substr(0, eq));
        const std::string ip = trim(line.substr(eq + 1));
        if (!id.empty() && !ip.empty()) {
            leases_[id] = ip;
        }
    }
    return true;
}

bool NetManager::save_leases(std::string& err) const {
    namespace fs = std::filesystem;
    const fs::path p(lease_file_path_);
    if (p.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        if (ec) {
            err = "failed to create lease dir: " + ec.message();
            return false;
        }
    }
    std::ofstream out(p, std::ios::trunc);
    if (!out.is_open()) {
        err = "cannot write lease file: " + lease_file_path_;
        return false;
    }
    out << "# Jimdroid IPv4 DHCP/static leases\n";
    for (const auto& [id, ip] : leases_) {
        out << id << " = " << ip << '\n';
    }
    return out.good();
}

std::string NetManager::allocate_ip(const std::string& instance_id, const std::string& subnet_prefix) {
    if (const auto it = leases_.find(instance_id); it != leases_.end()) {
        return it->second;
    }
    std::set<std::string> used;
    for (const auto& [id, ip] : leases_) {
        (void)id;
        used.insert(ip);
    }
    for (int octet = 10; octet <= 250; ++octet) {
        const std::string candidate = subnet_prefix + "." + std::to_string(octet);
        if (used.find(candidate) == used.end()) {
            leases_[instance_id] = candidate;
            return candidate;
        }
    }
    return {};
}

bool NetManager::release_ip(const std::string& instance_id) {
    return leases_.erase(instance_id) > 0;
}

std::string NetManager::get_ip(const std::string& instance_id) const {
    const auto it = leases_.find(instance_id);
    return (it == leases_.end()) ? std::string{} : it->second;
}

NetBridgePlan NetManager::build_bridge_plan(const std::string& bridge_name,
                                            const std::string& gateway_cidr) {
    NetBridgePlan plan;
    plan.bridge_name = bridge_name;
    plan.gateway_cidr = gateway_cidr;
    plan.gateway_ip = extract_gateway_ip(gateway_cidr);
    plan.subnet_cidr = extract_subnet_cidr(gateway_cidr);

    plan.up_commands = {
        {"ip", "link", "add", "name", bridge_name, "type", "bridge"},
        {"ip", "addr", "add", gateway_cidr, "dev", bridge_name},
        {"ip", "link", "set", "dev", bridge_name, "up"},
        {"sysctl", "-w", "net.ipv4.ip_forward=1"},
    };
    plan.down_commands = {
        {"ip", "link", "set", "dev", bridge_name, "down"},
        {"ip", "link", "del", "dev", bridge_name},
    };
    return plan;
}

OpResult NetManager::apply_bridge_up(const NetBridgePlan& plan) {
    for (const auto& cmd : plan.up_commands) {
        const auto pr = Proc::run(cmd);
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "bridge up failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
    }
    return {true, "bridge " + plan.bridge_name + " up (" + plan.gateway_cidr + ")"};
}

OpResult NetManager::apply_bridge_down(const NetBridgePlan& plan) {
    for (const auto& cmd : plan.down_commands) {
        const auto pr = Proc::run(cmd);
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, "bridge down failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
        }
    }
    return {true, "bridge " + plan.bridge_name + " removed"};
}

} // namespace jimdroid
