#pragma once

#include "jimdroid/config.hpp"
#include "jimdroid/rate_limiter.hpp"

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <sys/types.h>

namespace jimdroid {

struct PeerCredentials {
    pid_t pid = -1;
    uid_t uid = 0;
    gid_t gid = 0;
};

class ControlServer {
public:
    explicit ControlServer(std::string socket_path = "/run/jimdroid/control.sock",
                           GlobalConfig cfg = {},
                           std::string instance_root = {});
    ~ControlServer();

    ControlServer(const ControlServer&) = delete;
    ControlServer& operator=(const ControlServer&) = delete;

    [[nodiscard]] const std::string& socket_path() const noexcept { return socket_path_; }
    [[nodiscard]] static bool read_peer_credentials(int client_fd, PeerCredentials& out);

    // Authorization rule: root (uid 0) or the daemon's own euid may invoke privileged commands.
    [[nodiscard]] static bool is_peer_authorized(const PeerCredentials& peer, uid_t owner_uid) noexcept;

    // Handles a single line-delimited command and returns a JSON response line (without trailing '\n').
    [[nodiscard]] std::string dispatch_command(const std::string& request_line,
                                               const PeerCredentials& peer);

    // Starts a blocking AF_UNIX accept loop until stop() is called.
    bool serve(std::string& err);
    void stop() noexcept;

    // Client helper to send one line command over AF_UNIX and read the response line.
    static bool send_request(const std::string& socket_path,
                             const std::string& request_line,
                             std::string& response_out,
                             std::string& err);

private:
    static constexpr std::size_t kMaxRequestBytes = 4096;

    std::string socket_path_;
    GlobalConfig cfg_;
    std::string instance_root_;
    RateLimiter limiter_{60, std::chrono::milliseconds(1000)};
    int listen_fd_ = -1;
    std::atomic<bool> stop_requested_{false};
};

} // namespace jimdroid
