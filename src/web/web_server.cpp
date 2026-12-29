#include "jimdroid/web_server.hpp"

#include "jimdroid/adb_bridge.hpp"
#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/image_provider.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netinet/in.h>
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>

namespace jimdroid {

namespace {

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

std::string http_response(int status, const char* content_type, const std::string& body) {
    const char* status_text = (status == 200) ? "OK" : (status == 404 ? "Not Found" : "Method Not Allowed");
    std::ostringstream o;
    o << "HTTP/1.1 " << status << ' ' << status_text << "\r\n"
      << "Content-Type: " << content_type << "\r\n"
      << "Content-Length: " << body.size() << "\r\n"
      << "Connection: close\r\n"
      << "X-Content-Type-Options: nosniff\r\n"
      << "\r\n"
      << body;
    return o.str();
}

} // namespace

WebServer::WebServer(GlobalConfig cfg, std::string instance_root)
    : cfg_(std::move(cfg)),
      instance_root_(instance_root.empty() ? ConfigStore::default_user_data_dir() : std::move(instance_root)) {}

WebServer::~WebServer() {
    stop();
}

std::string WebServer::build_dashboard_html() {
    return R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Jimdroid WebUI</title>
<style>
  :root { color-scheme: dark; --bg:#0f1115; --card:#171a21; --line:#272c36; --fg:#e6edf3; --muted:#9aa4b2; --acc:#4ea1ff; }
  body { margin:0; font:14px/1.5 system-ui,sans-serif; background:var(--bg); color:var(--fg); }
  header { padding:16px 24px; border-bottom:1px solid var(--line); display:flex; justify-content:space-between; align-items:center; }
  main { max-width:1040px; margin:20px auto; padding:0 16px; display:grid; grid-template-columns:repeat(auto-fit,minmax(300px,1fr)); gap:16px; }
  section { background:var(--card); border:1px solid var(--line); border-radius:10px; padding:16px; }
  h1 { font-size:18px; margin:0; } h2 { font-size:14px; margin:0 0 10px; color:var(--acc); text-transform:uppercase; letter-spacing:.04em; }
  pre { margin:0; white-space:pre-wrap; word-break:break-word; color:var(--muted); font:12px/1.45 ui-monospace,monospace; }
  .pill { font-size:12px; padding:2px 8px; border:1px solid var(--line); border-radius:999px; color:var(--muted); }
</style>
</head>
<body>
<header>
  <h1>Jimdroid Control Panel</h1>
  <span class="pill">GPL-2.0-or-later &middot; Embedded WebUI</span>
</header>
<main>
  <section><h2>Runtime &amp; ADB</h2><pre id="status">loading...</pre></section>
  <section><h2>Host Hardware Probe</h2><pre id="probe">loading...</pre></section>
  <section><h2>Image Providers</h2><pre id="providers">loading...</pre></section>
  <section><h2>Instances</h2><pre id="instances">loading...</pre></section>
  <section style="grid-column:1/-1"><h2>Docker Coexistence Rules (nftables)</h2><pre id="rules">loading...</pre></section>
</main>
<script>
async function load(id, url, fmt) {
  try { const r = await fetch(url); const d = await r.json(); document.getElementById(id).textContent = fmt ? fmt(d) : JSON.stringify(d, null, 2); }
  catch (e) { document.getElementById(id).textContent = 'error: ' + e; }
}
load('status', '/api/status');
load('probe', '/api/probe');
load('providers', '/api/providers');
load('instances', '/api/instances');
load('rules', '/api/docker/rules', d => d.nftables);
</script>
</body>
</html>
)HTML";
}

std::string WebServer::handle_api_request(const std::string& method,
                                          const std::string& path,
                                          int& status_out) const {
    if (method != "GET") {
        status_out = 405;
        return R"({"ok":false,"error":"method not allowed"})";
    }

    status_out = 200;
    if (path == "/api/status") {
        BinderAllocation alloc;
        const auto res = BinderAllocator::allocate("default", cfg_.binder_mode, alloc);
        const auto docker = DockerCoexist::inspect(cfg_.firewall, cfg_.bridge_name);
        const auto lxc_adb = AdbBridge::default_for(BackendKind::Lxc, "default");
        const auto compat_adb = AdbBridge::default_for(BackendKind::Compat, "default");
        std::ostringstream o;
        o << "{\"binder\":\"" << to_string(alloc.mode)
          << "\",\"binder_protocol\":" << alloc.protocol_version
          << ",\"binder_message\":\"" << json_escape(res.message)
          << "\",\"docker_detected\":" << (docker.docker_detected ? "true" : "false")
          << ",\"cgroup_v2\":" << (docker.cgroup_v2 ? "true" : "false")
          << ",\"adb_container\":\"" << lxc_adb.tcp_address()
          << "\",\"adb_compat\":\"" << compat_adb.tcp_address() << "\"}";
        return o.str();
    }
    if (path == "/api/probe") {
        return HostProbe::to_json(HostProbe::run());
    }
    if (path == "/api/providers") {
        std::ostringstream o;
        o << "{\"providers\":[";
        const auto list = ImageProviders::all();
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (i) o << ',';
            o << "{\"id\":\"" << json_escape(list[i].id)
              << "\",\"has_live_ota\":" << (list[i].has_live_ota ? "true" : "false")
              << ",\"system_ota\":\"" << json_escape(list[i].system_ota)
              << "\",\"notes\":\"" << json_escape(list[i].notes) << "\"}";
        }
        o << "]}";
        return o.str();
    }
    if (path == "/api/instances") {
        const auto list = ConfigStore::list_instances(instance_root_);
        std::ostringstream o;
        o << "{\"instances\":[";
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (i) o << ',';
            o << "{\"id\":\"" << json_escape(list[i].id)
              << "\",\"backend\":\"" << to_string(list[i].backend)
              << "\",\"provider\":\"" << json_escape(list[i].image_provider)
              << "\",\"form_factor\":\"" << json_escape(list[i].form_factor)
              << "\",\"adb_port\":" << list[i].adb_port << "}";
        }
        o << "]}";
        return o.str();
    }
    if (path == "/api/docker/rules") {
        const auto docker = DockerCoexist::inspect(cfg_.firewall, cfg_.bridge_name);
        std::ostringstream o;
        o << "{\"docker_detected\":" << (docker.docker_detected ? "true" : "false")
          << ",\"nftables\":\"" << json_escape(docker.nftables_ruleset) << "\"}";
        return o.str();
    }

    status_out = 404;
    return R"({"ok":false,"error":"not found"})";
}

bool WebServer::serve(std::string& err) {
    stop_requested_ = false;
    listen_fd_ = ::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (listen_fd_ < 0) {
        err = std::string("socket(AF_INET) failed: ") + std::strerror(errno);
        return false;
    }

    int opt = 1;
    (void)::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(cfg_.web_port);
    if (::inet_pton(AF_INET, cfg_.web_bind.c_str(), &addr.sin_addr) != 1) {
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    }

    if (::bind(listen_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        err = std::string("bind failed: ") + std::strerror(errno);
        ::close(listen_fd_);
        listen_fd_ = -1;
        return false;
    }

    socklen_t alen = sizeof(addr);
    if (::getsockname(listen_fd_, reinterpret_cast<struct sockaddr*>(&addr), &alen) == 0) {
        bound_port_ = ntohs(addr.sin_port);
    }

    if (::listen(listen_fd_, 16) != 0) {
        err = std::string("listen failed: ") + std::strerror(errno);
        ::close(listen_fd_);
        listen_fd_ = -1;
        return false;
    }

    while (!stop_requested_) {
        const int cfd = ::accept4(listen_fd_, nullptr, nullptr, SOCK_CLOEXEC);
        if (cfd < 0) {
            if (stop_requested_ || errno == EBADF || errno == EINVAL) break;
            if (errno == EINTR) continue;
            err = std::string("accept failed: ") + std::strerror(errno);
            break;
        }

        char buf[4096];
        const ssize_t n = ::read(cfd, buf, sizeof(buf) - 1);
        std::string method = "GET";
        std::string path = "/";
        if (n > 0) {
            buf[n] = '\0';
            std::istringstream iss(buf);
            iss >> method >> path;
        }

        std::string resp;
        if (path == "/" || path == "/index.html") {
            resp = http_response(200, "text/html; charset=utf-8", build_dashboard_html());
        } else {
            int status = 200;
            const std::string json = handle_api_request(method, path, status);
            resp = http_response(status, "application/json", json);
        }
        (void)::write(cfd, resp.data(), resp.size());
        ::close(cfd);
    }

    if (listen_fd_ >= 0) {
        ::close(listen_fd_);
        listen_fd_ = -1;
    }
    return true;
}

void WebServer::stop() noexcept {
    stop_requested_ = true;
    if (listen_fd_ >= 0) {
        ::shutdown(listen_fd_, SHUT_RDWR);
        ::close(listen_fd_);
        listen_fd_ = -1;
    }
}

} // namespace jimdroid
