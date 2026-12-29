#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace jimdroid {

// Clean-room C++20 port of droidloom-cpu-placement Linux CPU list & big.LITTLE grouping.
class CpuSet {
public:
    CpuSet() = default;
    explicit CpuSet(std::vector<std::size_t> cpus);

    static bool parse(const std::string& cpu_list, CpuSet& out, std::string& err);
    [[nodiscard]] std::string to_list() const;
    [[nodiscard]] const std::vector<std::size_t>& cpus() const noexcept { return cpus_; }
    [[nodiscard]] bool empty() const noexcept { return cpus_.empty(); }
    [[nodiscard]] bool contains(std::size_t cpu) const noexcept;
    bool operator==(const CpuSet& other) const noexcept { return cpus_ == other.cpus_; }

    static bool current_affinity(CpuSet& out, std::string& err);
    OpResult apply_to_current_thread() const;

private:
    std::vector<std::size_t> cpus_;
};

struct CpuGroups {
    CpuSet normal;
    CpuSet graphics;   // higher-capacity / P-cores
    CpuSet background; // smallest-capacity / E-cores

    // Returns false with empty err if CPUs are homogeneous (no split needed).
    static bool from_capacities(const CpuSet& domain,
                                const std::vector<std::pair<std::size_t, std::uint32_t>>& values,
                                bool& heterogeneous_out,
                                CpuGroups& out,
                                std::string& err);
};

} // namespace jimdroid
