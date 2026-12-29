#pragma once

#include "jimdroid/config.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <string>
#include <utility>
#include <vector>

namespace jimdroid {

class PropsGenerator {
public:
    using PropList = std::vector<std::pair<std::string, std::string>>;

    // Builds the exact property set expected by Waydroid/Lapis/UAS Android images
    // (written to /vendor/waydroid.prop or /vendor/jimdroid.prop).
    [[nodiscard]] static PropList generate(const GlobalConfig& global,
                                           const ContainerInstance& inst,
                                           const HostProbeReport& host,
                                           bool has_ashmem);

    [[nodiscard]] static std::string format(const PropList& props);
    [[nodiscard]] static OpResult write_file(const std::string& path, const PropList& props);
    [[nodiscard]] static std::string lookup(const PropList& props, const std::string& key);
};

} // namespace jimdroid
