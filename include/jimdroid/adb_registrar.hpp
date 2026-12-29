#pragma once

#include "jimdroid/adb_bridge.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <map>
#include <string>
#include <vector>

namespace jimdroid {

// Tracks active container (5505+) and compat (5005+) ADB endpoints and syncs host `adb`.
class AdbRegistrar {
public:
    AdbEndpoint register_instance(const std::string& instance_id, BackendKind kind,
                                  std::uint16_t requested_port = 0);
    bool unregister_instance(const std::string& instance_id);
    [[nodiscard]] bool find(const std::string& instance_id, AdbEndpoint& out) const;
    [[nodiscard]] std::vector<std::uint16_t> used_ports() const;
    [[nodiscard]] const std::map<std::string, AdbEndpoint>& entries() const noexcept { return entries_; }

    OpResult connect_all() const;
    OpResult disconnect_all() const;

private:
    std::map<std::string, AdbEndpoint> entries_;
};

} // namespace jimdroid
