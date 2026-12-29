#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct AdbEndpoint {
    static constexpr std::uint16_t kDefaultContainerPort = 5505;
    static constexpr std::uint16_t kDefaultCompatPort = 5005;

    std::string host = "127.0.0.1";
    std::uint16_t port = kDefaultContainerPort;
    std::string unix_socket;
    bool enabled_by_default = true;

    [[nodiscard]] std::string tcp_address() const;
};

struct AdbDevice {
    std::string serial;
    std::string state; // device | offline | unauthorized
    std::string details;
};

class AdbBridge {
public:
    [[nodiscard]] static AdbEndpoint default_for(BackendKind kind, const std::string& instance_id);
    [[nodiscard]] static std::uint16_t allocate_port(BackendKind kind,
                                                     const std::vector<std::uint16_t>& used_ports);

    [[nodiscard]] static std::vector<AdbDevice> parse_devices_output(const std::string& text);
    [[nodiscard]] static std::vector<AdbDevice> list_devices();
    [[nodiscard]] static OpResult connect(const AdbEndpoint& ep);
    [[nodiscard]] static OpResult disconnect(const AdbEndpoint& ep);
};

} // namespace jimdroid
