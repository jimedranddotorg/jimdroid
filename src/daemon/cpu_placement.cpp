#include "jimdroid/cpu_placement.hpp"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstring>
#include <limits>
#include <sched.h>
#include <sstream>

namespace jimdroid {

CpuSet::CpuSet(std::vector<std::size_t> cpus)
    : cpus_(std::move(cpus)) {
    std::sort(cpus_.begin(), cpus_.end());
    cpus_.erase(std::unique(cpus_.begin(), cpus_.end()), cpus_.end());
}

bool CpuSet::parse(const std::string& cpu_list, CpuSet& out, std::string& err) {
    std::vector<std::size_t> cpus;
    std::istringstream iss(cpu_list);
    std::string part;
    while (std::getline(iss, part, ',')) {
        while (!part.empty() && std::isspace(static_cast<unsigned char>(part.front()))) part.erase(part.begin());
        while (!part.empty() && std::isspace(static_cast<unsigned char>(part.back()))) part.pop_back();
        if (part.empty()) {
            err = "empty segment in CPU list";
            return false;
        }
        const auto dash = part.find('-');
        auto parse_num = [](const std::string& s, std::size_t& v) -> bool {
            if (s.empty()) return false;
            for (unsigned char c : s) {
                if (!std::isdigit(c)) return false;
            }
            try {
                v = std::stoull(s);
                return v < CPU_SETSIZE;
            } catch (...) {
                return false;
            }
        };
        if (dash == std::string::npos) {
            std::size_t cpu = 0;
            if (!parse_num(part, cpu)) {
                err = "invalid CPU index: " + part;
                return false;
            }
            cpus.push_back(cpu);
        } else {
            if (part.find('-', dash + 1) != std::string::npos) {
                err = "invalid CPU range: " + part;
                return false;
            }
            std::size_t start = 0, end = 0;
            if (!parse_num(part.substr(0, dash), start) || !parse_num(part.substr(dash + 1), end) || start > end) {
                err = "invalid CPU range: " + part;
                return false;
            }
            for (std::size_t c = start; c <= end; ++c) cpus.push_back(c);
        }
    }
    if (cpus.empty()) {
        err = "empty CPU list";
        return false;
    }
    out = CpuSet(std::move(cpus));
    return true;
}

std::string CpuSet::to_list() const {
    std::ostringstream o;
    for (std::size_t i = 0; i < cpus_.size(); ++i) {
        if (i) o << ',';
        o << cpus_[i];
    }
    return o.str();
}

bool CpuSet::contains(std::size_t cpu) const noexcept {
    return std::find(cpus_.begin(), cpus_.end(), cpu) != cpus_.end();
}

bool CpuSet::current_affinity(CpuSet& out, std::string& err) {
    cpu_set_t set;
    CPU_ZERO(&set);
    if (::sched_getaffinity(0, sizeof(set), &set) != 0) {
        err = std::string("sched_getaffinity failed: ") + std::strerror(errno);
        return false;
    }
    std::vector<std::size_t> cpus;
    for (std::size_t i = 0; i < CPU_SETSIZE; ++i) {
        if (CPU_ISSET(i, &set)) cpus.push_back(i);
    }
    out = CpuSet(std::move(cpus));
    return true;
}

OpResult CpuSet::apply_to_current_thread() const {
    if (cpus_.empty()) {
        return {false, "cannot apply empty CPU set"};
    }
    cpu_set_t set;
    CPU_ZERO(&set);
    for (std::size_t cpu : cpus_) {
        if (cpu >= CPU_SETSIZE) return {false, "CPU index out of range"};
        CPU_SET(cpu, &set);
    }
    if (::sched_setaffinity(0, sizeof(set), &set) != 0) {
        return {false, std::string("sched_setaffinity failed: ") + std::strerror(errno)};
    }
    return {true, "applied CPU affinity " + to_list()};
}

bool CpuGroups::from_capacities(const CpuSet& domain,
                                const std::vector<std::pair<std::size_t, std::uint32_t>>& values,
                                bool& heterogeneous_out,
                                CpuGroups& out,
                                std::string& err) {
    heterogeneous_out = false;
    std::vector<std::size_t> observed;
    observed.reserve(values.size());
    std::uint32_t min_cap = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t max_cap = 0;

    for (const auto& [cpu, cap] : values) {
        if (cap == 0) {
            err = "zero CPU capacity reported";
            return false;
        }
        observed.push_back(cpu);
        min_cap = std::min(min_cap, cap);
        max_cap = std::max(max_cap, cap);
    }
    if (CpuSet(observed) != domain) {
        err = "incomplete CPU capacity data for domain";
        return false;
    }
    if (min_cap == max_cap) {
        return true; // homogeneous CPUs, no split needed
    }

    std::vector<std::size_t> gfx, bg;
    for (const auto& [cpu, cap] : values) {
        if (cap > min_cap) gfx.push_back(cpu);
        else bg.push_back(cpu);
    }
    heterogeneous_out = true;
    out.normal = domain;
    out.graphics = CpuSet(std::move(gfx));
    out.background = CpuSet(std::move(bg));
    return true;
}

} // namespace jimdroid
