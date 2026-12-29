#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

// Zero-dnsmasq RFC 1035 DNS packet parser/encoder and minimal DHCPv4 inspector for jimdroid0.
struct DnsQuestion {
    std::uint16_t tx_id = 0;
    std::string qname;
    std::uint16_t qtype = 0;  // 1 = A
    std::uint16_t qclass = 0; // 1 = IN
    std::size_t question_end_offset = 0;
};

enum class DhcpMsgType : std::uint8_t {
    Unknown = 0,
    Discover = 1,
    Offer = 2,
    Request = 3,
    Decline = 4,
    Ack = 5,
    Nak = 6,
    Release = 7,
};

struct DhcpPacketInfo {
    bool valid = false;
    std::uint32_t xid = 0;
    DhcpMsgType type = DhcpMsgType::Unknown;
    std::string mac_hex;
};

class NetProto {
public:
    [[nodiscard]] static bool parse_dns_question(const std::vector<std::uint8_t>& pkt,
                                                 DnsQuestion& out);
    [[nodiscard]] static std::vector<std::uint8_t> build_dns_a_response(
        const std::vector<std::uint8_t>& query,
        const DnsQuestion& q,
        std::uint32_t ipv4_host_order,
        std::uint32_t ttl_sec = 60);
    [[nodiscard]] static std::vector<std::uint8_t> build_dns_nxdomain(
        const std::vector<std::uint8_t>& query,
        const DnsQuestion& q);

    [[nodiscard]] static DhcpPacketInfo parse_dhcpv4(const std::vector<std::uint8_t>& pkt);

    // Builds an RFC 2131/2132 DHCPv4 OFFER or ACK packet using the client's XID and MAC.
    [[nodiscard]] static std::vector<std::uint8_t> build_dhcpv4_reply(
        const std::vector<std::uint8_t>& request,
        const DhcpPacketInfo& info,
        DhcpMsgType reply_type,
        std::uint32_t offered_ip_host_order,
        std::uint32_t server_ip_host_order,
        std::uint32_t mask_host_order = 0xFFFFFF00U,
        std::uint32_t lease_seconds = 3600U);
};

} // namespace jimdroid
