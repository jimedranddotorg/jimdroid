#include "jimdroid/adb_registrar.hpp"

#include <sstream>

namespace jimdroid {

std::vector<std::uint16_t> AdbRegistrar::used_ports() const {
    std::vector<std::uint16_t> out;
    out.reserve(entries_.size());
    for (const auto& [id, ep] : entries_) {
        (void)id;
        out.push_back(ep.port);
    }
    return out;
}

AdbEndpoint AdbRegistrar::register_instance(const std::string& instance_id,
                                            BackendKind kind,
                                            std::uint16_t requested_port) {
    if (const auto it = entries_.find(instance_id); it != entries_.end()) {
        if (requested_port == 0 || it->second.port == requested_port) {
            return it->second;
        }
    }
    AdbEndpoint ep = AdbBridge::default_for(kind, instance_id);
    if (requested_port != 0) {
        ep.port = requested_port;
    } else {
        ep.port = AdbBridge::allocate_port(kind, used_ports());
    }
    entries_[instance_id] = ep;
    return ep;
}

bool AdbRegistrar::unregister_instance(const std::string& instance_id) {
    return entries_.erase(instance_id) > 0;
}

bool AdbRegistrar::find(const std::string& instance_id, AdbEndpoint& out) const {
    const auto it = entries_.find(instance_id);
    if (it == entries_.end()) return false;
    out = it->second;
    return true;
}

OpResult AdbRegistrar::connect_all() const {
    std::size_t ok_count = 0;
    std::ostringstream errs;
    for (const auto& [id, ep] : entries_) {
        const auto res = AdbBridge::connect(ep);
        if (res.ok) {
            ++ok_count;
        } else {
            errs << id << ": " << res.message << "; ";
        }
    }
    if (!errs.str().empty()) {
        return {false, errs.str()};
    }
    return {true, "connected " + std::to_string(ok_count) + " ADB endpoint(s)"};
}

OpResult AdbRegistrar::disconnect_all() const {
    std::size_t ok_count = 0;
    for (const auto& [id, ep] : entries_) {
        (void)id;
        if (AdbBridge::disconnect(ep).ok) {
            ++ok_count;
        }
    }
    return {true, "disconnected " + std::to_string(ok_count) + " ADB endpoint(s)"};
}

} // namespace jimdroid
