#include "jimdroid/net_proto.hpp"

#include <iomanip>
#include <sstream>

namespace jimdroid {

namespace {

std::uint16_t read_u16_be(const std::vector<std::uint8_t>& b, std::size_t off) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(b[off]) << 8) | b[off + 1]);
}

std::uint32_t read_u32_be(const std::vector<std::uint8_t>& b, std::size_t off) noexcept {
    return (static_cast<std::uint32_t>(b[off]) << 24) |
           (static_cast<std::uint32_t>(b[off + 1]) << 16) |
           (static_cast<std::uint32_t>(b[off + 2]) << 8) |
           static_cast<std::uint32_t>(b[off + 3]);
}

void push_u16_be(std::vector<std::uint8_t>& b, std::uint16_t v) {
    b.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFU));
    b.push_back(static_cast<std::uint8_t>(v & 0xFFU));
}

void push_u32_be(std::vector<std::uint8_t>& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFFU));
    b.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFFU));
    b.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFU));
    b.push_back(static_cast<std::uint8_t>(v & 0xFFU));
}

} // namespace

bool NetProto::parse_dns_question(const std::vector<std::uint8_t>& pkt, DnsQuestion& out) {
    if (pkt.size() < 12) return false;
    const std::uint16_t qdcount = read_u16_be(pkt, 4);
    if (qdcount == 0) return false;

    std::size_t off = 12;
    std::string name;
    while (off < pkt.size()) {
        const std::uint8_t len = pkt[off++];
        if (len == 0) break;
        if ((len & 0xC0U) != 0 || off + len > pkt.size()) return false;
        if (!name.empty()) name.push_back('.');
        name.append(reinterpret_cast<const char*>(pkt.data() + off), len);
        off += len;
    }
    if (off + 4 > pkt.size()) return false;

    out.tx_id = read_u16_be(pkt, 0);
    out.qname = std::move(name);
    out.qtype = read_u16_be(pkt, off);
    out.qclass = read_u16_be(pkt, off + 2);
    out.question_end_offset = off + 4;
    return true;
}

std::vector<std::uint8_t> NetProto::build_dns_a_response(const std::vector<std::uint8_t>& query,
                                                         const DnsQuestion& q,
                                                         std::uint32_t ipv4_host_order,
                                                         std::uint32_t ttl_sec) {
    std::vector<std::uint8_t> resp;
    if (q.question_end_offset > query.size() || q.question_end_offset < 12) return resp;

    resp.reserve(q.question_end_offset + 16);
    push_u16_be(resp, q.tx_id);
    push_u16_be(resp, 0x8180U); // QR=1, RD=1, RA=1, NOERROR
    push_u16_be(resp, 1);       // QDCOUNT
    push_u16_be(resp, 1);       // ANCOUNT
    push_u16_be(resp, 0);       // NSCOUNT
    push_u16_be(resp, 0);       // ARCOUNT

    // Echo original question section
    resp.insert(resp.end(), query.begin() + 12, query.begin() + static_cast<std::ptrdiff_t>(q.question_end_offset));

    // Answer: compression pointer to QNAME (0xC00C), TYPE A, CLASS IN, TTL, RDLENGTH=4, IPv4
    push_u16_be(resp, 0xC00CU);
    push_u16_be(resp, 1);
    push_u16_be(resp, 1);
    push_u32_be(resp, ttl_sec);
    push_u16_be(resp, 4);
    push_u32_be(resp, ipv4_host_order);
    return resp;
}

std::vector<std::uint8_t> NetProto::build_dns_nxdomain(const std::vector<std::uint8_t>& query,
                                                       const DnsQuestion& q) {
    std::vector<std::uint8_t> resp;
    if (q.question_end_offset > query.size() || q.question_end_offset < 12) return resp;

    push_u16_be(resp, q.tx_id);
    push_u16_be(resp, 0x8183U); // QR=1, RD=1, RA=1, NXDOMAIN
    push_u16_be(resp, 1);
    push_u16_be(resp, 0);
    push_u16_be(resp, 0);
    push_u16_be(resp, 0);
    resp.insert(resp.end(), query.begin() + 12, query.begin() + static_cast<std::ptrdiff_t>(q.question_end_offset));
    return resp;
}

DhcpPacketInfo NetProto::parse_dhcpv4(const std::vector<std::uint8_t>& pkt) {
    DhcpPacketInfo info;
    if (pkt.size() < 240) return info;
    // RFC 2132 DHCP magic cookie at offset 236: 99.130.83.99 (0x63825363)
    if (read_u32_be(pkt, 236) != 0x63825363U) return info;

    info.valid = true;
    info.xid = read_u32_be(pkt, 4);

    std::ostringstream mac;
    mac << std::hex << std::setfill('0');
    for (int i = 0; i < 6; ++i) {
        if (i) mac << ':';
        mac << std::setw(2) << static_cast<int>(pkt[28 + i]);
    }
    info.mac_hex = mac.str();

    std::size_t off = 240;
    while (off < pkt.size()) {
        const std::uint8_t opt = pkt[off++];
        if (opt == 255) break; // End
        if (opt == 0) continue; // Pad
        if (off >= pkt.size()) break;
        const std::uint8_t len = pkt[off++];
        if (off + len > pkt.size()) break;
        if (opt == 53 && len == 1) {
            info.type = static_cast<DhcpMsgType>(pkt[off]);
        }
        off += len;
    }
    return info;
}

std::vector<std::uint8_t> NetProto::build_dhcpv4_reply(const std::vector<std::uint8_t>& request,
                                                       const DhcpPacketInfo& info,
                                                       DhcpMsgType reply_type,
                                                       std::uint32_t offered_ip_host_order,
                                                       std::uint32_t server_ip_host_order,
                                                       std::uint32_t mask_host_order,
                                                       std::uint32_t lease_seconds) {
    if (!info.valid || request.size() < 240) {
        return {};
    }
    if (reply_type != DhcpMsgType::Offer && reply_type != DhcpMsgType::Ack && reply_type != DhcpMsgType::Nak) {
        return {};
    }

    // Standard BOOTP/DHCPv4 fixed header is 236 bytes + 4-byte magic cookie.
    std::vector<std::uint8_t> pkt(240, 0);
    pkt[0] = 2; // BOOTREPLY
    pkt[1] = request[1]; // htype (1 = Ethernet)
    pkt[2] = request[2]; // hlen (6)
    pkt[3] = 0;          // hops

    // XID (offset 4)
    pkt[4] = request[4];
    pkt[5] = request[5];
    pkt[6] = request[6];
    pkt[7] = request[7];

    // Flags (offset 10..11) — preserve client's broadcast flag
    pkt[10] = request[10];
    pkt[11] = request[11];

    auto write_u32 = [&pkt](std::size_t off, std::uint32_t v) {
        pkt[off] = static_cast<std::uint8_t>((v >> 24) & 0xFFU);
        pkt[off + 1] = static_cast<std::uint8_t>((v >> 16) & 0xFFU);
        pkt[off + 2] = static_cast<std::uint8_t>((v >> 8) & 0xFFU);
        pkt[off + 3] = static_cast<std::uint8_t>(v & 0xFFU);
    };

    if (reply_type != DhcpMsgType::Nak) {
        write_u32(16, offered_ip_host_order); // yiaddr
    }
    write_u32(20, server_ip_host_order); // siaddr

    // chaddr (offset 28..43)
    for (std::size_t i = 0; i < 16; ++i) {
        pkt[28 + i] = request[28 + i];
    }

    // Magic cookie (offset 236..239)
    pkt[236] = 99;
    pkt[237] = 130;
    pkt[238] = 83;
    pkt[239] = 99;

    // Option 53: DHCP Message Type
    pkt.push_back(53);
    pkt.push_back(1);
    pkt.push_back(static_cast<std::uint8_t>(reply_type));

    // Option 54: Server Identifier
    pkt.push_back(54);
    pkt.push_back(4);
    push_u32_be(pkt, server_ip_host_order);

    if (reply_type != DhcpMsgType::Nak) {
        // Option 51: IP Address Lease Time
        pkt.push_back(51);
        pkt.push_back(4);
        push_u32_be(pkt, lease_seconds);

        // Option 1: Subnet Mask
        pkt.push_back(1);
        pkt.push_back(4);
        push_u32_be(pkt, mask_host_order);

        // Option 3: Router (default gateway)
        pkt.push_back(3);
        pkt.push_back(4);
        push_u32_be(pkt, server_ip_host_order);

        // Option 6: Domain Name Server
        pkt.push_back(6);
        pkt.push_back(4);
        push_u32_be(pkt, server_ip_host_order);
    }

    // Option 255: End
    pkt.push_back(255);
    return pkt;
}

} // namespace jimdroid
