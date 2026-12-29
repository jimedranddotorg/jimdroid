#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace jimdroid {

enum class BackendKind : std::uint8_t {
    Lxc,
    Nspawn,
    Compat,
};

constexpr std::string_view to_string(BackendKind kind) noexcept {
    switch (kind) {
        case BackendKind::Lxc:
            return "lxc";
        case BackendKind::Nspawn:
            return "nspawn";
        case BackendKind::Compat:
            return "compat";
    }
    return "unknown";
}

struct InstanceConfig {
    std::string id;
    std::string data_dir;
    std::string image_provider; // waydroid | lapis | droidloom | jimdroid | local-custom
    std::uint16_t adb_port = 5505;
    bool use_overlayfs = true;
    bool wifi_bridging = false;
};

struct OpResult {
    bool ok = false;
    std::string message;
};

class RuntimeBackend {
public:
    virtual ~RuntimeBackend() = default;

    [[nodiscard]] virtual BackendKind kind() const noexcept = 0;
    [[nodiscard]] virtual std::string_view name() const noexcept = 0;
    [[nodiscard]] virtual bool is_available() const noexcept = 0;

    virtual OpResult prepare(const InstanceConfig& config) = 0;
    virtual OpResult start(const InstanceConfig& config) = 0;
    virtual OpResult stop(const std::string& id) = 0;
    virtual OpResult status(const std::string& id) = 0;
};

} // namespace jimdroid
