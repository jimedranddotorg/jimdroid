#include "jimdroid/binder_server.hpp"

#include <cerrno>
#include <cstring>
#include <poll.h>
#include <sys/ioctl.h>
#include <vector>

#if __has_include("minder_uapi.h")
#include "minder_uapi.h"
#define JIMDROID_HAS_MINDER_UAPI 1
#else
#define JIMDROID_HAS_MINDER_UAPI 0
#endif

namespace jimdroid {

BinderServer::BinderServer(const HostServiceDispatcher& dispatcher)
    : dispatcher_(dispatcher) {}

bool BinderServer::handle_transaction(std::uint32_t code,
                                      BinderParcel& data,
                                      BinderParcel& reply,
                                      bool has_aidl_header) const {
    std::int32_t strict_mode = 0;
    std::int32_t work_source = -1;
    if (!data.read_int32(strict_mode) || !data.read_int32(work_source)) {
        return false;
    }
    if (has_aidl_header) {
        std::uint32_t magic = 0;
        if (!data.read_uint32(magic)) {
            return false;
        }
    }
    std::string iface;
    if (!data.read_string16(iface)) {
        return false;
    }
    return dispatcher_.dispatch(iface, code, data, reply);
}

std::size_t BinderServer::process_read_buffer(const std::uint8_t* buf,
                                              std::size_t consumed,
                                              std::uint32_t& noop_count,
                                              std::uint32_t& tx_count) const {
    noop_count = 0;
    tx_count = 0;
    if (!buf || consumed == 0) return 0;

#if JIMDROID_HAS_MINDER_UAPI
    std::size_t off = 0;
    while (off + sizeof(std::uint32_t) <= consumed) {
        std::uint32_t cmd = 0;
        std::memcpy(&cmd, buf + off, sizeof(cmd));
        off += sizeof(cmd);

        if (cmd == MINDER_BR_NOOP || cmd == MINDER_BR_TRANSACTION_COMPLETE || cmd == MINDER_BR_SPAWN_LOOPER) {
            ++noop_count;
            continue;
        }
        if (cmd == MINDER_BR_TRANSACTION && off + sizeof(struct minder_transaction_data) <= consumed) {
            struct minder_transaction_data tr {};
            std::memcpy(&tr, buf + off, sizeof(tr));
            off += sizeof(tr);
            ++tx_count;
            if (tr.data_size > 0 && tr.data.ptr.buffer != 0) {
                const auto* raw = reinterpret_cast<const std::uint8_t*>(tr.data.ptr.buffer);
                BinderParcel data(std::vector<std::uint8_t>(raw, raw + tr.data_size));
                BinderParcel reply;
                (void)handle_transaction(tr.code, data, reply, true);
            }
            continue;
        }
        if (cmd == MINDER_BR_INCREFS || cmd == MINDER_BR_ACQUIRE ||
            cmd == MINDER_BR_RELEASE || cmd == MINDER_BR_DECREFS) {
            if (off + sizeof(struct minder_ptr_cookie) > consumed) break;
            off += sizeof(struct minder_ptr_cookie);
            continue;
        }
        break;
    }
    return off;
#else
    (void)buf;
    (void)consumed;
    return 0;
#endif
}

OpResult BinderServer::run_looper(int binder_fd, const std::atomic<bool>& stop_flag, int poll_timeout_ms) const {
    if (binder_fd < 0) {
        return {false, "invalid binder fd"};
    }
#if !JIMDROID_HAS_MINDER_UAPI
    (void)stop_flag;
    (void)poll_timeout_ms;
    return {false, "minder_uapi.h not available at compile time"};
#else
    const std::uint32_t enter_cmd = MINDER_BC_ENTER_LOOPER;
    struct minder_write_read enter_wr {};
    enter_wr.write_size = sizeof(enter_cmd);
    enter_wr.write_buffer = reinterpret_cast<minder_uintptr_t>(&enter_cmd);
    if (::ioctl(binder_fd, MINDER_LINUX_IOCTL_WRITE_READ, &enter_wr) != 0) {
        return {false, std::string("BC_ENTER_LOOPER failed: ") + std::strerror(errno)};
    }

    std::uint8_t read_buf[2048];
    while (!stop_flag.load()) {
        struct pollfd pfd {};
        pfd.fd = binder_fd;
        pfd.events = POLLIN;
        const int prc = ::poll(&pfd, 1, poll_timeout_ms);
        if (prc < 0) {
            if (errno == EINTR) continue;
            return {false, std::string("poll failed: ") + std::strerror(errno)};
        }
        if (prc == 0 || !(pfd.revents & POLLIN)) {
            continue;
        }

        struct minder_write_read wr {};
        wr.read_size = sizeof(read_buf);
        wr.read_buffer = reinterpret_cast<minder_uintptr_t>(read_buf);
        if (::ioctl(binder_fd, MINDER_LINUX_IOCTL_WRITE_READ, &wr) != 0) {
            if (errno == EINTR || errno == EAGAIN) continue;
            return {false, std::string("WRITE_READ failed: ") + std::strerror(errno)};
        }

        std::size_t off = 0;
        while (off + sizeof(std::uint32_t) <= wr.read_consumed) {
            std::uint32_t cmd = 0;
            std::memcpy(&cmd, read_buf + off, sizeof(cmd));
            off += sizeof(cmd);

            if (cmd == MINDER_BR_NOOP || cmd == MINDER_BR_TRANSACTION_COMPLETE || cmd == MINDER_BR_SPAWN_LOOPER) {
                continue;
            }
            if (cmd == MINDER_BR_TRANSACTION && off + sizeof(struct minder_transaction_data) <= wr.read_consumed) {
                struct minder_transaction_data tr {};
                std::memcpy(&tr, read_buf + off, sizeof(tr));
                off += sizeof(tr);

                BinderParcel reply;
                if (tr.data_size > 0 && tr.data.ptr.buffer != 0) {
                    const auto* raw = reinterpret_cast<const std::uint8_t*>(tr.data.ptr.buffer);
                    BinderParcel data(std::vector<std::uint8_t>(raw, raw + tr.data_size));
                    (void)handle_transaction(tr.code, data, reply, true);
                }

                if (!(tr.flags & MINDER_TF_ONE_WAY)) {
                    std::vector<std::uint8_t> wbuf(sizeof(std::uint32_t) + sizeof(struct minder_transaction_data), 0);
                    const std::uint32_t rcmd = MINDER_BC_REPLY;
                    std::memcpy(wbuf.data(), &rcmd, sizeof(rcmd));
                    struct minder_transaction_data rtr {};
                    rtr.data_size = static_cast<minder_size_t>(reply.size());
                    rtr.data.ptr.buffer = reinterpret_cast<minder_uintptr_t>(reply.bytes().data());
                    std::memcpy(wbuf.data() + sizeof(rcmd), &rtr, sizeof(rtr));
                    struct minder_write_read rwr {};
                    rwr.write_size = static_cast<minder_size_t>(wbuf.size());
                    rwr.write_buffer = reinterpret_cast<minder_uintptr_t>(wbuf.data());
                    (void)::ioctl(binder_fd, MINDER_LINUX_IOCTL_WRITE_READ, &rwr);
                }

                if (tr.data.ptr.buffer != 0) {
                    std::uint8_t fbuf[sizeof(std::uint32_t) + sizeof(minder_uintptr_t)];
                    const std::uint32_t fcmd = MINDER_BC_FREE_BUFFER;
                    std::memcpy(fbuf, &fcmd, sizeof(fcmd));
                    std::memcpy(fbuf + sizeof(fcmd), &tr.data.ptr.buffer, sizeof(minder_uintptr_t));
                    struct minder_write_read fwr {};
                    fwr.write_size = sizeof(fbuf);
                    fwr.write_buffer = reinterpret_cast<minder_uintptr_t>(fbuf);
                    (void)::ioctl(binder_fd, MINDER_LINUX_IOCTL_WRITE_READ, &fwr);
                }
            }
        }
    }

    const std::uint32_t exit_cmd = MINDER_BC_EXIT_LOOPER;
    struct minder_write_read exit_wr {};
    exit_wr.write_size = sizeof(exit_cmd);
    exit_wr.write_buffer = reinterpret_cast<minder_uintptr_t>(&exit_cmd);
    (void)::ioctl(binder_fd, MINDER_LINUX_IOCTL_WRITE_READ, &exit_wr);
    return {true, "binder looper exited cleanly"};
#endif
}

} // namespace jimdroid
