#include "jimdroid/image_store.hpp"

#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace jimdroid {

namespace {

constexpr std::array<std::uint32_t, 64> kK = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
    0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
    0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU, 0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
    0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U, 0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
    0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
    0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U, 0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
    0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U, 0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U,
};

constexpr std::uint32_t rotr(std::uint32_t x, std::uint32_t n) noexcept {
    return (x >> n) | (x << (32U - n));
}

struct Sha256Ctx {
    std::array<std::uint32_t, 8> h = {
        0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
        0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U,
    };
    std::array<std::uint8_t, 64> block{};
    std::size_t block_len = 0;
    std::uint64_t total_bits = 0;

    void transform(const std::uint8_t* p) noexcept {
        std::array<std::uint32_t, 64> w{};
        for (std::size_t i = 0; i < 16; ++i) {
            w[i] = (static_cast<std::uint32_t>(p[i * 4]) << 24) |
                   (static_cast<std::uint32_t>(p[i * 4 + 1]) << 16) |
                   (static_cast<std::uint32_t>(p[i * 4 + 2]) << 8) |
                   static_cast<std::uint32_t>(p[i * 4 + 3]);
        }
        for (std::size_t i = 16; i < 64; ++i) {
            const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        std::uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];
        for (std::size_t i = 0; i < 64; ++i) {
            const std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const std::uint32_t ch = (e & f) ^ ((~e) & g);
            const std::uint32_t temp1 = hh + S1 + ch + kK[i] + w[i];
            const std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const std::uint32_t temp2 = S0 + maj;
            hh = g; g = f; f = e; e = d + temp1;
            d = c; c = b; b = a; a = temp1 + temp2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    void update(const std::uint8_t* data, std::size_t len) noexcept {
        for (std::size_t i = 0; i < len; ++i) {
            block[block_len++] = data[i];
            if (block_len == 64) {
                transform(block.data());
                total_bits += 512;
                block_len = 0;
            }
        }
    }

    std::string finalize() {
        total_bits += static_cast<std::uint64_t>(block_len) * 8ULL;
        block[block_len++] = 0x80U;
        if (block_len > 56) {
            while (block_len < 64) block[block_len++] = 0;
            transform(block.data());
            block_len = 0;
        }
        while (block_len < 56) block[block_len++] = 0;
        for (int i = 7; i >= 0; --i) {
            block[block_len++] = static_cast<std::uint8_t>((total_bits >> (i * 8)) & 0xFFU);
        }
        transform(block.data());
        std::ostringstream oss;
        oss << std::hex << std::setfill('0');
        for (std::uint32_t v : h) {
            oss << std::setw(8) << v;
        }
        return oss.str();
    }
};

} // namespace

std::string Sha256::hash_bytes(const std::uint8_t* data, std::size_t len) {
    Sha256Ctx ctx;
    if (len > 0) ctx.update(data, len);
    return ctx.finalize();
}

std::string Sha256::hash_string(std::string_view text) {
    return hash_bytes(reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
}

bool Sha256::hash_file(const std::string& path, std::string& hex_out, std::string& err) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        err = "cannot open file: " + path;
        return false;
    }
    Sha256Ctx ctx;
    char buf[16384];
    while (in.good()) {
        in.read(buf, sizeof(buf));
        const auto got = static_cast<std::size_t>(in.gcount());
        if (got > 0) {
            ctx.update(reinterpret_cast<const std::uint8_t*>(buf), got);
        }
    }
    if (in.bad()) {
        err = "read error while hashing: " + path;
        return false;
    }
    hex_out = ctx.finalize();
    return true;
}

OpResult ImageStore::verify_bundle(const ImageBundle& bundle) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (bundle.system_img.empty() || !fs::exists(bundle.system_img, ec)) {
        return {false, "missing system image: " + bundle.system_img};
    }
    if (bundle.vendor_img.empty() || !fs::exists(bundle.vendor_img, ec)) {
        return {false, "missing vendor image: " + bundle.vendor_img};
    }
    if (!bundle.system_sha256.empty()) {
        std::string actual, err;
        if (!Sha256::hash_file(bundle.system_img, actual, err)) {
            return {false, err};
        }
        if (actual != bundle.system_sha256) {
            return {false, "system.img SHA-256 mismatch (got " + actual + ")"};
        }
    }
    if (!bundle.vendor_sha256.empty()) {
        std::string actual, err;
        if (!Sha256::hash_file(bundle.vendor_img, actual, err)) {
            return {false, err};
        }
        if (actual != bundle.vendor_sha256) {
            return {false, "vendor.img SHA-256 mismatch (got " + actual + ")"};
        }
    }
    return {true, "image bundle verified (" + bundle.provider + ")"};
}

std::string ImageStore::ota_manifest_url(std::string_view base_channel,
                                         std::string_view device_codename,
                                         std::string_view arch,
                                         std::string_view flavor) {
    std::string url(base_channel);
    while (!url.empty() && url.back() == '/') url.pop_back();
    url += "/lineage/";
    url += device_codename;
    url += '/';
    url += arch;
    url += '/';
    url += flavor;
    url += ".json";
    return url;
}

} // namespace jimdroid
