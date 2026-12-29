#include "jimdroid/binder_client.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

#if __has_include("minder_uapi.h")
#include "minder_uapi.h"
#define JIMDROID_HAS_MINDER_UAPI 1
#else
#define JIMDROID_HAS_MINDER_UAPI 0
#endif

namespace jimdroid {

BinderClient::BinderClient(std::string device_path)
    : device_path_(std::move(device_path)) {}

BinderClient::~BinderClient() {
    close();
}

void BinderClient::close() noexcept {
    if (mapped_ && mapped_ != MAP_FAILED) {
        ::munmap(mapped_, mapped_size_);
    }
    mapped_ = nullptr;
    mapped_size_ = 0;
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
    protocol_version_ = -1;
}

OpResult BinderClient::open(std::uint32_t max_threads, std::size_t mmap_bytes) {
    close();
#if !JIMDROID_HAS_MINDER_UAPI
    (void)max_threads;
    (void)mmap_bytes;
    return {false, "minder_uapi.h not present at compile time"};
#else
    fd_ = ::open(device_path_.c_str(), O_RDWR | O_CLOEXEC);
    if (fd_ < 0) {
        return {false, "open(" + device_path_ + ") failed: " + std::strerror(errno)};
    }

    struct minder_version ver {};
    if (::ioctl(fd_, MINDER_LINUX_IOCTL_VERSION, &ver) != 0) {
        const std::string msg = std::string("VERSION ioctl failed: ") + std::strerror(errno);
        close();
        return {false, msg};
    }
    protocol_version_ = ver.protocol_version;

    mapped_ = ::mmap(nullptr, mmap_bytes, PROT_READ, MAP_PRIVATE | MAP_NORESERVE, fd_, 0);
    if (mapped_ == MAP_FAILED) {
        mapped_ = nullptr;
        const std::string msg = std::string("mmap failed: ") + std::strerror(errno);
        close();
        return {false, msg};
    }
    mapped_size_ = mmap_bytes;

    if (::ioctl(fd_, MINDER_LINUX_IOCTL_SET_MAX_THREADS, &max_threads) != 0) {
        const std::string msg = std::string("SET_MAX_THREADS failed: ") + std::strerror(errno);
        close();
        return {false, msg};
    }

    return {true, "opened " + device_path_ + " (proto=" + std::to_string(protocol_version_) + ")"};
#endif
}

OpResult BinderClient::transact(std::uint32_t target_handle,
                                std::uint32_t code,
                                std::uint32_t flags,
                                const BinderParcel& data,
                                BinderParcel& reply) {
    if (!is_open()) {
        return {false, "binder client is not open"};
    }
#if !JIMDROID_HAS_MINDER_UAPI
    (void)target_handle;
    (void)code;
    (void)flags;
    (void)data;
    (void)reply;
    return {false, "minder_uapi.h not present at compile time"};
#else
    std::vector<std::uint8_t> write_buf(sizeof(std::uint32_t) + sizeof(struct minder_transaction_data), 0);
    const std::uint32_t cmd = MINDER_BC_TRANSACTION;
    std::memcpy(write_buf.data(), &cmd, sizeof(cmd));

    struct minder_transaction_data tx {};
    tx.target.handle = target_handle;
    tx.code = code;
    tx.flags = flags;
    tx.data_size = static_cast<minder_size_t>(data.size());
    tx.data.ptr.buffer = reinterpret_cast<minder_uintptr_t>(data.bytes().data());
    tx.offsets_size = 0;
    tx.data.ptr.offsets = 0;
    std::memcpy(write_buf.data() + sizeof(cmd), &tx, sizeof(tx));

    std::uint8_t read_buf[256];
    std::memset(read_buf, 0, sizeof(read_buf));

    struct minder_write_read bwr {};
    bwr.write_size = static_cast<minder_size_t>(write_buf.size());
    bwr.write_buffer = reinterpret_cast<minder_uintptr_t>(write_buf.data());
    bwr.read_size = sizeof(read_buf);
    bwr.read_buffer = reinterpret_cast<minder_uintptr_t>(read_buf);

    for (int iter = 0; iter < 16; ++iter) {
        if (::ioctl(fd_, MINDER_LINUX_IOCTL_WRITE_READ, &bwr) != 0) {
            return {false, std::string("WRITE_READ failed: ") + std::strerror(errno)};
        }

        std::size_t off = 0;
        while (off + sizeof(std::uint32_t) <= bwr.read_consumed) {
            std::uint32_t br = 0;
            std::memcpy(&br, read_buf + off, sizeof(br));
            off += sizeof(br);

            if (br == MINDER_BR_NOOP || br == MINDER_BR_TRANSACTION_COMPLETE || br == MINDER_BR_SPAWN_LOOPER) {
                continue;
            }
            if (br == MINDER_BR_DEAD_REPLY) {
                return {false, "BR_DEAD_REPLY (no context manager / target dead)"};
            }
            if (br == MINDER_BR_FAILED_REPLY) {
                return {false, "BR_FAILED_REPLY"};
            }
            if (br == MINDER_BR_FROZEN_REPLY) {
                return {false, "BR_FROZEN_REPLY"};
            }
            if (br == MINDER_BR_REPLY && off + sizeof(struct minder_transaction_data) <= bwr.read_consumed) {
                struct minder_transaction_data rx {};
                std::memcpy(&rx, read_buf + off, sizeof(rx));
                std::vector<std::uint8_t> reply_bytes;
                if (rx.data_size > 0 && rx.data.ptr.buffer != 0) {
                    const auto* src = reinterpret_cast<const std::uint8_t*>(rx.data.ptr.buffer);
                    reply_bytes.assign(src, src + rx.data_size);
                }
                reply = BinderParcel(std::move(reply_bytes));

                // Free kernel-allocated reply buffer
                if (rx.data.ptr.buffer != 0) {
                    std::uint8_t free_buf[sizeof(std::uint32_t) + sizeof(minder_uintptr_t)];
                    const std::uint32_t fcmd = MINDER_BC_FREE_BUFFER;
                    std::memcpy(free_buf, &fcmd, sizeof(fcmd));
                    std::memcpy(free_buf + sizeof(fcmd), &rx.data.ptr.buffer, sizeof(minder_uintptr_t));
                    struct minder_write_read fbwr {};
                    fbwr.write_size = sizeof(free_buf);
                    fbwr.write_buffer = reinterpret_cast<minder_uintptr_t>(free_buf);
                    (void)::ioctl(fd_, MINDER_LINUX_IOCTL_WRITE_READ, &fbwr);
                }
                return {true, "BR_REPLY received"};
            }
        }

        // Only read on subsequent iterations
        bwr.write_size = 0;
        bwr.write_consumed = 0;
        bwr.read_consumed = 0;
    }

    return {false, "timed out waiting for BR_REPLY"};
#endif
}

OpResult BinderClient::ping_service_manager() {
#if !JIMDROID_HAS_MINDER_UAPI
    return {false, "minder_uapi.h not present at compile time"};
#else
    BinderParcel data;
    BinderParcel reply;
    return transact(0, MINDER_PING_TRANSACTION, 0, data, reply);
#endif
}

} // namespace jimdroid
