#include "jimdroid/seccomp_filter.hpp"

#include <cerrno>
#include <cstddef>
#include <cstring>
#include <linux/audit.h>
#include <linux/seccomp.h>
#include <sys/prctl.h>

namespace jimdroid {

std::vector<std::uint32_t> SeccompFilter::blocked_syscalls_for_arch(std::uint32_t audit_arch) {
    if (audit_arch == AUDIT_ARCH_X86_64) {
        return {
            163, // acct
            167, // swapon
            168, // swapoff
            169, // reboot
            172, // iopl
            173, // ioperm
            175, // init_module
            176, // delete_module
            246, // kexec_load
            304, // open_by_handle_at
            313, // finit_module
            320, // kexec_file_load
        };
    }
    if (audit_arch == AUDIT_ARCH_AARCH64) {
        return {
            89,  // acct
            104, // kexec_load
            105, // init_module
            106, // delete_module
            142, // reboot
            224, // swapon
            225, // swapoff
            265, // open_by_handle_at
            273, // finit_module
            294, // kexec_file_load
        };
    }
    return {};
}

std::vector<struct sock_filter> SeccompFilter::build_container_filter() {
    const std::uint32_t allow = SECCOMP_RET_ALLOW;
    const std::uint32_t deny = SECCOMP_RET_ERRNO | (static_cast<std::uint32_t>(EPERM) & SECCOMP_RET_DATA);

    const auto x86_list = blocked_syscalls_for_arch(AUDIT_ARCH_X86_64);
    const auto arm_list = blocked_syscalls_for_arch(AUDIT_ARCH_AARCH64);

    // Layout:
    //   [0] load arch
    //   [1] if arch == x86_64 -> goto x86 block (index 4)
    //   [2] if arch == aarch64 -> goto arm block (index 4 + 1 + x86_list.size() + 1)
    //   [3] RET ALLOW (other arches pass through)
    //   x86 block:
    //     load nr
    //     for each nr: JEQ nr -> deny, next
    //     RET ALLOW
    //   arm block:
    //     load nr
    //     for each nr: JEQ nr -> deny, next
    //     RET ALLOW
    //   deny:
    //     RET ERRNO(EPERM)
    std::vector<struct sock_filter> p;

    const std::uint8_t x86_block_len = static_cast<std::uint8_t>(1 + x86_list.size() + 1);
    const std::uint8_t arm_block_len = static_cast<std::uint8_t>(1 + arm_list.size() + 1);
    const std::size_t deny_idx = 4 + x86_block_len + arm_block_len;

    p.push_back(BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, arch)));
    p.push_back(BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, AUDIT_ARCH_X86_64, 2, 0));
    p.push_back(BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, AUDIT_ARCH_AARCH64, static_cast<std::uint8_t>(1 + x86_block_len), 0));
    p.push_back(BPF_STMT(BPF_RET | BPF_K, allow));

    // x86_64 block
    p.push_back(BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, nr)));
    for (std::uint32_t nr : x86_list) {
        const auto jt = static_cast<std::uint8_t>(deny_idx - (p.size() + 1));
        p.push_back(BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, nr, jt, 0));
    }
    p.push_back(BPF_STMT(BPF_RET | BPF_K, allow));

    // aarch64 block
    p.push_back(BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, nr)));
    for (std::uint32_t nr : arm_list) {
        const auto jt = static_cast<std::uint8_t>(deny_idx - (p.size() + 1));
        p.push_back(BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, nr, jt, 0));
    }
    p.push_back(BPF_STMT(BPF_RET | BPF_K, allow));

    // deny
    p.push_back(BPF_STMT(BPF_RET | BPF_K, deny));
    return p;
}

std::uint32_t SeccompFilter::simulate(const std::vector<struct sock_filter>& prog,
                                      std::uint32_t audit_arch,
                                      std::uint32_t syscall_nr) {
    struct seccomp_data data {};
    data.nr = static_cast<int>(syscall_nr);
    data.arch = audit_arch;

    std::uint32_t A = 0;
    std::size_t pc = 0;
    while (pc < prog.size()) {
        const auto& ins = prog[pc];
        switch (ins.code) {
            case BPF_LD | BPF_W | BPF_ABS: {
                if (ins.k + sizeof(std::uint32_t) > sizeof(data)) return 0;
                std::memcpy(&A, reinterpret_cast<const std::uint8_t*>(&data) + ins.k, sizeof(A));
                ++pc;
                break;
            }
            case BPF_JMP | BPF_JEQ | BPF_K: {
                pc += 1 + ((A == ins.k) ? ins.jt : ins.jf);
                break;
            }
            case BPF_RET | BPF_K: {
                return ins.k;
            }
            default:
                return 0;
        }
    }
    return 0;
}

OpResult SeccompFilter::install_on_current_thread(const std::vector<struct sock_filter>& prog) {
    if (prog.empty()) {
        return {false, "empty seccomp BPF program"};
    }
    if (::prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
        return {false, std::string("PR_SET_NO_NEW_PRIVS failed: ") + std::strerror(errno)};
    }
    struct sock_fprog fprog {};
    fprog.len = static_cast<unsigned short>(prog.size());
    fprog.filter = const_cast<struct sock_filter*>(prog.data());
    if (::prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &fprog) != 0) {
        return {false, std::string("PR_SET_SECCOMP failed: ") + std::strerror(errno)};
    }
    return {true, "seccomp filter installed (" + std::to_string(prog.size()) + " instructions)"};
}

} // namespace jimdroid
