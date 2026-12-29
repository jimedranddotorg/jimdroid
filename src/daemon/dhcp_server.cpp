#include "jimdroid/dhcp_server.hpp"

#include "jimdroid/dns_server.hpp"
#include "jimdroid/net_proto.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace jimdroid {

DhcpServer::DhcpServer(NetManager& net_manager,
                       std::string server_ip,
                       std::uint16_t port,
                       std::string bind_iface)
    : net_manager_(net_manager),
      server_ip_(std::move(server_ip)),
      port_(port),
      bind_iface_(std::move(bind_iface)) {}

DhcpServer::~DhcpServer() {
    stop();
}

std::vector<std::uint8_t> DhcpServer::handle_packet(const std::vector<std::uint8_t>& req) {
    const auto info = NetProto::parse_dhcpv4(req);
    if (!info.valid) {
        return {};
    }
    if (info.type == DhcpMsgType::Release) {
        (void)net_manager_.release_ip(info.mac_hex);
        return {};
    }
    if (info.type != DhcpMsgType::Discover && info.type != DhcpMsgType::Request) {
        return {};
    }

    // Derive /24 prefix from server_ip_ (e.g. "192.168.240.1" -> "192.168.240")
    std::string prefix = "192.168.240";
    if (const auto dot = server_ip_.rfind('.'); dot != std::string::npos) {
        prefix = server_ip_.substr(0, dot);
    }

    const std::string offered_str = net_manager_.allocate_ip(info.mac_hex, prefix);
    const std::uint32_t offered_ip = DnsServer::parse_ipv4_host(offered_str);
    const std::uint32_t srv_ip = DnsServer::parse_ipv4_host(server_ip_);
    if (offered_ip == 0 || srv_ip == 0) {
        return NetProto::build_dhcpv4_reply(req, info, DhcpMsgType::Nak, 0, srv_ip);
    }

    const DhcpMsgType reply_type = (info.type == DhcpMsgType::Discover)
                                       ? DhcpMsgType::Offer
                                       : DhcpMsgType::Ack;
    return NetProto::build_dhcpv4_reply(req, info, reply_type, offered_ip, srv_ip);
}

bool DhcpServer::serve(std::string& err) {
    stop_requested_ = false;
    sock_fd_ = ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (sock_fd_ < 0) {
        err = std::string("socket(AF_DGRAM) failed: ") + std::strerror(errno);
        return false;
    }

    int opt = 1;
    (void)::setsockopt(sock_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    (void)::setsockopt(sock_fd_, SOL_SOCKET, SO_BROADCAST, &opt, sizeof(opt));

    if (!bind_iface_.empty()) {
        if (::setsockopt(sock_fd_, SOL_SOCKET, SO_BINDTODEVICE,
                         bind_iface_.c_str(), static_cast<socklen_t>(bind_iface_.size() + 1)) != 0) {
            err = std::string("SO_BINDTODEVICE failed: ") + std::strerror(errno);
            ::close(sock_fd_);
            sock_fd_ = -1;
            return false;
        }
    }

    struct sockaddr_in addr {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(sock_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        err = std::string("bind(dhcp:") + std::to_string(port_) + ") failed: " + std::strerror(errno);
        ::close(sock_fd_);
        sock_fd_ = -1;
        return false;
    }

    socklen_t alen = sizeof(addr);
    if (::getsockname(sock_fd_, reinterpret_cast<struct sockaddr*>(&addr), &alen) == 0) {
        bound_port_ = ntohs(addr.sin_port);
    }

    std::uint8_t buf[1500];
    while (!stop_requested_) {
        struct sockaddr_in peer {};
        socklen_t plen = sizeof(peer);
        const ssize_t n = ::recvfrom(sock_fd_, buf, sizeof(buf), 0,
                                     reinterpret_cast<struct sockaddr*>(&peer), &plen);
        if (n < 0) {
            if (stop_requested_ || errno == EBADF || errno == EINVAL) break;
            if (errno == EINTR) continue;
            err = std::string("recvfrom failed: ") + std::strerror(errno);
            break;
        }

        std::vector<std::uint8_t> req(buf, buf + n);
        const auto resp = handle_packet(req);
        if (resp.empty()) continue;

        // If the client has no IP yet (0.0.0.0), send to broadcast 255.255.255.255:68.
        struct sockaddr_in dst = peer;
        if (peer.sin_addr.s_addr == htonl(INADDR_ANY)) {
            dst.sin_addr.s_addr = htonl(INADDR_BROADCAST);
            dst.sin_port = htons(68);
        }
        (void)::sendto(sock_fd_, resp.data(), resp.size(), 0,
                       reinterpret_cast<const struct sockaddr*>(&dst), sizeof(dst));
    }

    if (sock_fd_ >= 0) {
        ::close(sock_fd_);
        sock_fd_ = -1;
    }
    return true;
}

void DhcpServer::stop() noexcept {
    stop_requested_ = true;
    if (sock_fd_ >= 0) {
        ::shutdown(sock_fd_, SHUT_RDWR);
        ::close(sock_fd_);
        sock_fd_ = -1;
    }
}

} // namespace jimdroid
