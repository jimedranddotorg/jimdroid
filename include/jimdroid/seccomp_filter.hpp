#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <linux/filter.h>
#include <vector>

namespace jimdroid {

enum class SeccompAction : std::uint32_t {
    Allow = 0x7fff0000U,
    ErrnoEperm = 0x00050001U,
};

class SeccompFilter {
public:
    // Builds a classic BPF filter blocking dangerous host-escape syscalls for containers.
    // Returns RET_ALLOW for normal syscalls and RET_ERRNO(EPERM) for blocked syscalls.
    [[nodiscard]] static std::vector<struct sock_filter> build_container_filter();

    // Returns the list of blocked syscall numbers for the given AUDIT_ARCH_* value.
    [[nodiscard]] static std::vector<std::uint32_t> blocked_syscalls_for_arch(std::uint32_t audit_arch);

    // Pure in-process cBPF interpreter for deterministic unit testing without CAP_SYS_ADMIN.
    [[nodiscard]] static std::uint32_t simulate(const std::vector<struct sock_filter>& prog,
                                                std::uint32_t audit_arch,
                                                std::uint32_t syscall_nr);

    // Installs the filter on the calling thread via prctl(PR_SET_NO_NEW_PRIVS) + PR_SET_SECCOMP.
    [[nodiscard]] static OpResult install_on_current_thread(const std::vector<struct sock_filter>& prog);
};

} // namespace jimdroid
