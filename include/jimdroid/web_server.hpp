#pragma once

#include "jimdroid/config.hpp"

#include <atomic>
#include <cstdint>
#include <string>

namespace jimdroid {

class WebServer {
public:
    WebServer(GlobalConfig cfg, std::string instance_root);
    ~WebServer();

    WebServer(const WebServer&) = delete;
    WebServer& operator=(const WebServer&) = delete;

    // Runs a blocking accept loop until stop() is called.
    bool serve(std::string& err);
    void stop() noexcept;

    [[nodiscard]] std::uint16_t bound_port() const noexcept { return bound_port_; }
    [[nodiscard]] static std::string build_dashboard_html();
    [[nodiscard]] std::string handle_api_request(const std::string& method,
                                                 const std::string& path,
                                                 int& status_out) const;

private:
    GlobalConfig cfg_;
    std::string instance_root_;
    int listen_fd_ = -1;
    std::uint16_t bound_port_ = 0;
    std::atomic<bool> stop_requested_{false};
};

} // namespace jimdroid
