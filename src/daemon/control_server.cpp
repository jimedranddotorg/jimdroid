#include "jimdroid/control_server.hpp"

#include "jimdroid/adb_bridge.hpp"
#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/boot_coordinator.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/doctor.hpp"
#include "jimdroid/hardware_bridges.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/host_services.hpp"
#include "jimdroid/image_provider.hpp"
#include "jimdroid/nested_container.hpp"

#include <cerrno>
#include <cstring>
#include <filesystem>
#include <sstream>
#include <sys/socket.h>
#include <sys/un.h>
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

std::string trim_line(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) {
        s.pop_back();
    }
    return s;
}

std::string extract_arg(const std::string& line, std::size_t skip) {
    if (line.size() <= skip) return {};
    std::string arg = line.substr(skip);
    while (!arg.empty() && arg.front() == ' ') arg.erase(arg.begin());
    return arg;
}

} // namespace

ControlServer::ControlServer(std::string socket_path, GlobalConfig cfg, std::string instance_root)
    : socket_path_(std::move(socket_path)),
      cfg_(std::move(cfg)),
      instance_root_(instance_root.empty() ? ConfigStore::default_user_data_dir() : std::move(instance_root)) {}

ControlServer::~ControlServer() {
    stop();
}

bool ControlServer::read_peer_credentials(int client_fd, PeerCredentials& out) {
    struct ucred cred {};
    socklen_t len = sizeof(cred);
    if (::getsockopt(client_fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) != 0) {
        return false;
    }
    out.pid = cred.pid;
    out.uid = cred.uid;
    out.gid = cred.gid;
    return true;
}

bool ControlServer::is_peer_authorized(const PeerCredentials& peer, uid_t owner_uid) noexcept {
    return peer.uid == 0 || peer.uid == owner_uid;
}

std::string ControlServer::dispatch_command(const std::string& raw_line, const PeerCredentials& peer) {
    const std::string line = trim_line(raw_line);
    if (!is_peer_authorized(peer, ::geteuid())) {
        return R"({"ok":false,"error":"unauthorized peer uid"})";
    }
    if (line.size() > kMaxRequestBytes) {
        return R"({"ok":false,"error":"request exceeds max size"})";
    }
    if (!limiter_.allow(peer.uid)) {
        return R"({"ok":false,"error":"rate limit exceeded"})";
    }

    if (line == "ping") {
        return R"({"ok":true,"pong":true,"service":"jimdroidd"})";
    }

    if (line == "nested.check") {
        return "{\"ok\":true,\"nested\":" + NestedContainer::to_json(NestedContainer::inspect()) + "}";
    }

    if (line == "probe") {
        return "{\"ok\":true,\"host\":" + HostProbe::to_json(HostProbe::run()) + "}";
    }

    if (line == "doctor") {
        return "{\"ok\":true,\"doctor\":" + Doctor::to_json(Doctor::run(cfg_)) + "}";
    }

    if (line == "bridges") {
        ContainerInstance inst;
        inst.id = "default";
        inst.backend = cfg_.default_backend;
        inst.wifi_bridging = (cfg_.wifi_mode == "wlan-bridge");
        const auto plan = HardwareBridges::plan(HostProbe::run(), inst);
        return "{\"ok\":true," + HardwareBridges::to_json(plan).substr(1);
    }

    if (line == "status") {
        BinderAllocation alloc;
        const auto res = BinderAllocator::allocate("default", cfg_.binder_mode, alloc);
        const auto docker = DockerCoexist::inspect(cfg_.firewall, cfg_.bridge_name);
        const auto lxc_adb = AdbBridge::default_for(BackendKind::Lxc, "default");
        const auto compat_adb = AdbBridge::default_for(BackendKind::Compat, "default");
        std::ostringstream o;
        o << "{\"ok\":true,"
          << "\"binder\":\"" << to_string(alloc.mode) << "\","
          << "\"binder_protocol\":" << alloc.protocol_version << ","
          << "\"binder_message\":\"" << json_escape(res.message) << "\","
          << "\"docker_detected\":" << (docker.docker_detected ? "true" : "false") << ","
          << "\"cgroup_v2\":" << (docker.cgroup_v2 ? "true" : "false") << ","
          << "\"adb_container\":\"" << lxc_adb.tcp_address() << "\","
          << "\"adb_compat\":\"" << compat_adb.tcp_address() << "\""
          << "}";
        return o.str();
    }

    if (line == "providers") {
        std::ostringstream o;
        o << "{\"ok\":true,\"providers\":[";
        const auto list = ImageProviders::all();
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (i) o << ',';
            o << "{\"id\":\"" << json_escape(list[i].id)
              << "\",\"has_live_ota\":" << (list[i].has_live_ota ? "true" : "false")
              << ",\"system_ota\":\"" << json_escape(list[i].system_ota)
              << "\",\"vendor_ota\":\"" << json_escape(list[i].vendor_ota) << "\"}";
        }
        o << "]}";
        return o.str();
    }

    if (line == "docker.rules") {
        const auto docker = DockerCoexist::inspect(cfg_.firewall, cfg_.bridge_name);
        std::ostringstream o;
        o << "{\"ok\":true,\"docker_detected\":" << (docker.docker_detected ? "true" : "false")
          << ",\"subnet_conflict\":" << (docker.subnet_conflict ? "true" : "false")
          << ",\"nftables\":\"" << json_escape(docker.nftables_ruleset) << "\"}";
        return o.str();
    }

    if (line == "services.list") {
        std::ostringstream o;
        o << "{\"ok\":true,\"services\":[";
        const auto svcs = HostServices::all_host_services();
        for (std::size_t i = 0; i < svcs.size(); ++i) {
            if (i) o << ',';
            o << "{\"name\":\"" << svcs[i].service_name
              << "\",\"interface\":\"" << svcs[i].interface_descriptor << "\"}";
        }
        o << "]}";
        return o.str();
    }

    if (line == "adb.list") {
        const auto devs = AdbBridge::list_devices();
        std::ostringstream o;
        o << "{\"ok\":true,\"devices\":[";
        for (std::size_t i = 0; i < devs.size(); ++i) {
            if (i) o << ',';
            o << "{\"serial\":\"" << json_escape(devs[i].serial)
              << "\",\"state\":\"" << json_escape(devs[i].state) << "\"}";
        }
        o << "]}";
        return o.str();
    }

    if (line.rfind("boot.plan ", 0) == 0) {
        const std::string id = extract_arg(line, 10);
        ContainerInstance inst;
        std::string err;
        if (!ConfigStore::load_instance(instance_root_, id, inst, err)) {
            inst.id = id;
            inst.backend = cfg_.default_backend;
            inst.adb_port = cfg_.adb_container_port;
            inst.use_overlayfs = cfg_.overlayfs;
        }
        const auto plan = BootCoordinator::build_plan(
            cfg_, inst, cfg_.system_data_dir + "/images/system.img",
            cfg_.system_data_dir + "/images/vendor.img", HostProbe::run());
        return "{\"ok\":true,\"plan\":" + BootCoordinator::to_json(plan) + "}";
    }

    if (line == "instances.list") {
        const auto list = ConfigStore::list_instances(instance_root_);
        std::ostringstream o;
        o << "{\"ok\":true,\"instances\":[";
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (i) o << ',';
            o << "{\"id\":\"" << json_escape(list[i].id)
              << "\",\"backend\":\"" << to_string(list[i].backend)
              << "\",\"provider\":\"" << json_escape(list[i].image_provider)
              << "\",\"flavor\":\"" << json_escape(list[i].flavor)
              << "\",\"form_factor\":\"" << json_escape(list[i].form_factor)
              << "\",\"adb_port\":" << list[i].adb_port << "}";
        }
        o << "]}";
        return o.str();
    }

    if (line.rfind("instances.create ", 0) == 0) {
        const std::string id = extract_arg(line, 17);
        ContainerInstance inst;
        inst.id = id;
        inst.backend = cfg_.default_backend;
        inst.adb_port = cfg_.adb_container_port;
        inst.use_overlayfs = cfg_.overlayfs;
        std::string err;
        if (!ConfigStore::save_instance(instance_root_, inst, err)) {
            return "{\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
        }
        return "{\"ok\":true,\"created\":\"" + json_escape(id) + "\"}";
    }

    if (line.rfind("instances.remove ", 0) == 0) {
        const std::string id = extract_arg(line, 17);
        std::string err;
        if (!ConfigStore::remove_instance(instance_root_, id, err)) {
            return "{\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
        }
        return "{\"ok\":true,\"removed\":\"" + json_escape(id) + "\"}";
    }

    return "{\"ok\":false,\"error\":\"unknown command: " + json_escape(line) + "\"}";
}

bool ControlServer::serve(std::string& err) {
    namespace fs = std::filesystem;
    stop_requested_ = false;

    const fs::path p(socket_path_);
    if (p.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        if (ec) {
            err = "failed to create socket dir: " + ec.message();
            return false;
        }
    }
    ::unlink(socket_path_.c_str());

    listen_fd_ = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (listen_fd_ < 0) {
        err = std::string("socket(AF_UNIX) failed: ") + std::strerror(errno);
        return false;
    }

    struct sockaddr_un addr {};
    addr.sun_family = AF_UNIX;
    if (socket_path_.size() >= sizeof(addr.sun_path)) {
        ::close(listen_fd_);
        listen_fd_ = -1;
        err = "socket path too long";
        return false;
    }
    std::memcpy(addr.sun_path, socket_path_.c_str(), socket_path_.size() + 1);

    if (::bind(listen_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        err = std::string("bind failed: ") + std::strerror(errno);
        ::close(listen_fd_);
        listen_fd_ = -1;
        return false;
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

        PeerCredentials peer{};
        if (!read_peer_credentials(cfd, peer)) {
            const char* msg = R"({"ok":false,"error":"SO_PEERCRED failed"})" "\n";
            (void)::write(cfd, msg, std::strlen(msg));
            ::close(cfd);
            continue;
        }

        std::string req;
        char buf[4096];
        const ssize_t n = ::read(cfd, buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = '\0';
            req.assign(buf, static_cast<std::size_t>(n));
            const auto nl = req.find('\n');
            if (nl != std::string::npos) req.resize(nl);
        }

        std::string resp = dispatch_command(req, peer);
        resp.push_back('\n');
        (void)::write(cfd, resp.data(), resp.size());
        ::close(cfd);
    }

    if (listen_fd_ >= 0) {
        ::close(listen_fd_);
        listen_fd_ = -1;
    }
    ::unlink(socket_path_.c_str());
    return true;
}

void ControlServer::stop() noexcept {
    stop_requested_ = true;
    if (listen_fd_ >= 0) {
        ::shutdown(listen_fd_, SHUT_RDWR);
        ::close(listen_fd_);
        listen_fd_ = -1;
    }
}

bool ControlServer::send_request(const std::string& socket_path,
                                 const std::string& request_line,
                                 std::string& response_out,
                                 std::string& err) {
    const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        err = std::string("socket failed: ") + std::strerror(errno);
        return false;
    }

    struct sockaddr_un addr {};
    addr.sun_family = AF_UNIX;
    if (socket_path.size() >= sizeof(addr.sun_path)) {
        ::close(fd);
        err = "socket path too long";
        return false;
    }
    std::memcpy(addr.sun_path, socket_path.c_str(), socket_path.size() + 1);

    if (::connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        err = std::string("connect failed: ") + std::strerror(errno);
        ::close(fd);
        return false;
    }

    std::string payload = request_line;
    if (payload.empty() || payload.back() != '\n') payload.push_back('\n');
    if (::write(fd, payload.data(), payload.size()) < 0) {
        err = std::string("write failed: ") + std::strerror(errno);
        ::close(fd);
        return false;
    }

    response_out.clear();
    char buf[4096];
    for (;;) {
        const ssize_t n = ::read(fd, buf, sizeof(buf));
        if (n > 0) {
            response_out.append(buf, static_cast<std::size_t>(n));
            if (response_out.find('\n') != std::string::npos) break;
        } else {
            break;
        }
    }
    ::close(fd);
    response_out = trim_line(std::move(response_out));
    return true;
}

} // namespace jimdroid
