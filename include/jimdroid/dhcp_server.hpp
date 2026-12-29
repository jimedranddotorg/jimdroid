#pragma once

#include "jimdroid/net_manager.hpp"

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

// Lightweight zero-dnsmasq DHCPv4 responder scoped strictly to jimdroid0.
class DhcpServer {
public:
    DhcpServer(NetManager& net_manager,
               std::string server_ip = "192.168.240.1",
               std::uint16_t port = 67,
               std::string bind_iface = {});
    ~DhcpServer();

    DhcpServer(const DhcpServer&) = delete;
    DhcpServer& operator=(const DhcpServer&) = delete;

    // Handles a single DHCPv4 packet offline (returns empty vector if ignored).
    [[nodiscard]] std::vector<std::uint8_t> handle_packet(const std::vector<std::uint8_t>& req);

    bool serve(std::string& err);
    void stop() noexcept;
    [[nodiscard]] std::uint16_t bound_port() const noexcept { return bound_port_; }

private:
    NetManager& net_manager_;
    std::string server_ip_;
    std::uint16_t port_ = 67;
    std::string bind_iface_;
    int sock_fd_ = -1;
    std::uint16_t bound_port_ = 0;
    std::atomic<bool> stop_requested_{false};
};

} // namespace jimdroid
