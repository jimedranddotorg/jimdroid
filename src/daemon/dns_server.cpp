#include "jimdroid/dns_server.hpp"

#include "jimdroid/net_proto.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <cctype>
#include <cerrno>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

namespace jimdroid {

namespace {

std::string normalize_name(std::string s) {
    while (!s.empty() && s.back() == '.') s.pop_back();
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

} // namespace

DnsServer::DnsServer(std::string bind_ip, std::uint16_t port, std::string bind_iface)
    : bind_ip_(std::move(bind_ip)),
      port_(port),
      bind_iface_(std::move(bind_iface)) {}

DnsServer::~DnsServer() {
    stop();
}

std::uint32_t DnsServer::parse_ipv4_host(const std::string& dotted) {
    struct in_addr addr {};
    if (::inet_pton(AF_INET, dotted.c_str(), &addr) != 1) {
        return 0;
    }
    return ntohl(addr.s_addr);
}

void DnsServer::set_record(const std::string& hostname, std::uint32_t ipv4_host_order) {
    records_[normalize_name(hostname)] = ipv4_host_order;
}

bool DnsServer::lookup_record(const std::string& hostname, std::uint32_t& ipv4_out) const {
    const auto it = records_.find(normalize_name(hostname));
    if (it == records_.end()) return false;
    ipv4_out = it->second;
    return true;
}

bool DnsServer::serve(std::string& err) {
    stop_requested_ = false;
    sock_fd_ = ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (sock_fd_ < 0) {
        err = std::string("socket(AF_DGRAM) failed: ") + std::strerror(errno);
        return false;
    }

    int opt = 1;
    (void)::setsockopt(sock_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (!bind_iface_.empty()) {
        // Strict interface binding avoids conflicts with Docker/systemd-resolved on :53.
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
    if (::inet_pton(AF_INET, bind_ip_.c_str(), &addr.sin_addr) != 1) {
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    }

    if (::bind(sock_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        err = std::string("bind(") + bind_ip_ + ":" + std::to_string(port_) + ") failed: " + std::strerror(errno);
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

        std::vector<std::uint8_t> query(buf, buf + n);
        DnsQuestion q;
        if (!NetProto::parse_dns_question(query, q)) {
            continue;
        }

        std::uint32_t ip = 0;
        std::vector<std::uint8_t> resp;
        if (q.qtype == 1 && lookup_record(q.qname, ip)) {
            resp = NetProto::build_dns_a_response(query, q, ip, 60);
        } else {
            resp = NetProto::build_dns_nxdomain(query, q);
        }
        if (!resp.empty()) {
            (void)::sendto(sock_fd_, resp.data(), resp.size(), 0,
                           reinterpret_cast<const struct sockaddr*>(&peer), plen);
        }
    }

    if (sock_fd_ >= 0) {
        ::close(sock_fd_);
        sock_fd_ = -1;
    }
    return true;
}

void DnsServer::stop() noexcept {
    stop_requested_ = true;
    if (sock_fd_ >= 0) {
        ::shutdown(sock_fd_, SHUT_RDWR);
        ::close(sock_fd_);
        sock_fd_ = -1;
    }
}

} // namespace jimdroid
