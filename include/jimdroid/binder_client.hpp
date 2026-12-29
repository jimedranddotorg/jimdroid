#pragma once

#include "jimdroid/binder_parcel.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace jimdroid {

class BinderClient {
public:
    explicit BinderClient(std::string device_path = "/dev/minder");
    ~BinderClient();

    BinderClient(const BinderClient&) = delete;
    BinderClient& operator=(const BinderClient&) = delete;

    // Opens the binder/minder device, queries protocol version, mmaps the ring buffer,
    // and configures max threads.
    OpResult open(std::uint32_t max_threads = 15, std::size_t mmap_bytes = 1024U * 1024U);
    void close() noexcept;

    [[nodiscard]] bool is_open() const noexcept { return fd_ >= 0; }
    [[nodiscard]] std::int32_t protocol_version() const noexcept { return protocol_version_; }
    [[nodiscard]] const std::string& device_path() const noexcept { return device_path_; }

    // Sends a synchronous BC_TRANSACTION and reads back BR_REPLY / BR_DEAD_REPLY / BR_FAILED_REPLY.
    OpResult transact(std::uint32_t target_handle,
                      std::uint32_t code,
                      std::uint32_t flags,
                      const BinderParcel& data,
                      BinderParcel& reply);

    // Pings handle 0 (Android servicemanager).
    OpResult ping_service_manager();

private:
    std::string device_path_;
    int fd_ = -1;
    void* mapped_ = nullptr;
    std::size_t mapped_size_ = 0;
    std::int32_t protocol_version_ = -1;
};

} // namespace jimdroid
