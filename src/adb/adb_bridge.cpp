#include "jimdroid/adb_bridge.hpp"

#include "jimdroid/proc.hpp"

#include <algorithm>
#include <sstream>

namespace jimdroid {

std::string AdbEndpoint::tcp_address() const {
    return host + ":" + std::to_string(port);
}

AdbEndpoint AdbBridge::default_for(BackendKind kind, const std::string& instance_id) {
    AdbEndpoint ep;
    ep.host = "127.0.0.1";
    ep.port = (kind == BackendKind::Compat)
                  ? AdbEndpoint::kDefaultCompatPort
                  : AdbEndpoint::kDefaultContainerPort;
    ep.unix_socket = "/run/jimdroid/adb-" + std::string(to_string(kind)) + "-" + instance_id + ".sock";
    ep.enabled_by_default = true;
    return ep;
}

std::uint16_t AdbBridge::allocate_port(BackendKind kind, const std::vector<std::uint16_t>& used_ports) {
    std::uint16_t base = (kind == BackendKind::Compat)
                             ? AdbEndpoint::kDefaultCompatPort
                             : AdbEndpoint::kDefaultContainerPort;
    for (std::uint16_t offset = 0; offset < 256; ++offset) {
        const auto candidate = static_cast<std::uint16_t>(base + offset);
        if (std::find(used_ports.begin(), used_ports.end(), candidate) == used_ports.end()) {
            return candidate;
        }
    }
    return base;
}

std::vector<AdbDevice> AdbBridge::parse_devices_output(const std::string& text) {
    std::vector<AdbDevice> out;
    std::istringstream iss(text);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (line.rfind("List of devices", 0) == 0 || line[0] == '*') continue;

        std::istringstream ls(line);
        AdbDevice dev;
        if (!(ls >> dev.serial >> dev.state)) continue;
        std::string rest;
        std::getline(ls, rest);
        while (!rest.empty() && (rest.front() == ' ' || rest.front() == '\t')) rest.erase(rest.begin());
        dev.details = std::move(rest);
        out.push_back(std::move(dev));
    }
    return out;
}

std::vector<AdbDevice> AdbBridge::list_devices() {
    if (Proc::find_in_path("adb").empty()) return {};
    const auto pr = Proc::run({"adb", "devices", "-l"});
    if (!pr.spawned || pr.exit_code != 0) return {};
    return parse_devices_output(pr.stdout_text);
}

OpResult AdbBridge::connect(const AdbEndpoint& ep) {
    if (Proc::find_in_path("adb").empty()) {
        return {false, "adb binary not found in PATH"};
    }
    const auto pr = Proc::run({"adb", "connect", ep.tcp_address()});
    if (!pr.spawned || pr.exit_code != 0) {
        return {false, "adb connect failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
    }
    return {true, pr.stdout_text};
}

OpResult AdbBridge::disconnect(const AdbEndpoint& ep) {
    if (Proc::find_in_path("adb").empty()) {
        return {false, "adb binary not found in PATH"};
    }
    const auto pr = Proc::run({"adb", "disconnect", ep.tcp_address()});
    if (!pr.spawned || pr.exit_code != 0) {
        return {false, "adb disconnect failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
    }
    return {true, pr.stdout_text};
}

} // namespace jimdroid
