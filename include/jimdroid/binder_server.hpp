#pragma once

#include "jimdroid/host_service_dispatcher.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>

namespace jimdroid {

// Handles raw BR_TRANSACTION / BR_TRANSACTION_SEC_CTX driver return buffers
// and dispatches them into HostServiceDispatcher, keeping framing decoupled
// from the kernel fd so both live /dev/minder loops and unit tests share one code path.
class BinderServer {
public:
    explicit BinderServer(const HostServiceDispatcher& dispatcher);

    // Parses one incoming transaction (interface token read from `data`) and invokes `dispatcher`.
    // Returns true if dispatched cleanly and `reply` is populated.
    [[nodiscard]] bool handle_transaction(std::uint32_t code,
                                          BinderParcel& data,
                                          BinderParcel& reply,
                                          bool has_aidl_header = true) const;

    // Decodes a raw binder read buffer (sequence of BR_* words + payloads) and counts
    // handled transactions and control return codes.
    [[nodiscard]] std::size_t process_read_buffer(const std::uint8_t* buf,
                                                  std::size_t consumed,
                                                  std::uint32_t& noop_count,
                                                  std::uint32_t& tx_count) const;

    // Runs a live poll()-driven BC_ENTER_LOOPER loop on an open binder/minder fd until stop_flag is set.
    OpResult run_looper(int binder_fd, const std::atomic<bool>& stop_flag, int poll_timeout_ms = 200) const;

private:
    const HostServiceDispatcher& dispatcher_;
};

} // namespace jimdroid
