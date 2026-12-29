#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace jimdroid {

// Real UDP DNS responder wrapping NetProto, bound strictly to a single IP/interface
// (default 192.168.240.1) so it never collides with systemd-resolved or Docker's 127.0.0.11:53.
class DnsServer {
public:
    DnsServer(std::string bind_ip = "127.0.0.1",
              std::uint16_t port = 0,
              std::string bind_iface = {});
    ~DnsServer();

    DnsServer(const DnsServer&) = delete;
    DnsServer& operator=(const DnsServer&) = delete;

    void set_record(const std::string& hostname, std::uint32_t ipv4_host_order);
    [[nodiscard]] bool lookup_record(const std::string& hostname, std::uint32_t& ipv4_out) const;

    bool serve(std::string& err);
    void stop() noexcept;

    [[nodiscard]] std::uint16_t bound_port() const noexcept { return bound_port_; }
    [[nodiscard]] static std::uint32_t parse_ipv4_host(const std::string& dotted);

private:
    std::string bind_ip_;
    std::uint16_t port_ = 0;
    std::string bind_iface_;
    int sock_fd_ = -1;
    std::uint16_t bound_port_ = 0;
    std::atomic<bool> stop_requested_{false};
    std::unordered_map<std::string, std::uint32_t> records_;
};

} // namespace jimdroid
