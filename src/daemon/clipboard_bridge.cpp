#include "jimdroid/clipboard_bridge.hpp"

#include "jimdroid/proc.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

extern char** environ;

namespace jimdroid {

namespace {

OpResult spawn_with_stdin(const std::vector<std::string>& argv, const std::string& input) {
    int in_pipe[2] = {-1, -1};
    if (::pipe2(in_pipe, O_CLOEXEC) != 0) {
        return {false, std::string("pipe2 failed: ") + std::strerror(errno)};
    }

    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, in_pipe[0], STDIN_FILENO);

    std::vector<char*> c_argv;
    c_argv.reserve(argv.size() + 1);
    for (const auto& s : argv) c_argv.push_back(const_cast<char*>(s.c_str()));
    c_argv.push_back(nullptr);

    pid_t pid = -1;
    const int rc = ::posix_spawnp(&pid, c_argv[0], &actions, nullptr, c_argv.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    ::close(in_pipe[0]);
    if (rc != 0) {
        ::close(in_pipe[1]);
        return {false, std::string("posix_spawnp failed: ") + std::strerror(rc)};
    }

    std::size_t off = 0;
    while (off < input.size()) {
        const ssize_t n = ::write(in_pipe[1], input.data() + off, input.size() - off);
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        off += static_cast<std::size_t>(n);
    }
    ::close(in_pipe[1]);

    int status = 0;
    while (::waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        return {true, "clipboard updated"};
    }
    return {false, "clipboard helper exited with non-zero status"};
}

} // namespace

ClipboardBridge::Backend ClipboardBridge::detect_backend() {
    const char* wl = std::getenv("WAYLAND_DISPLAY");
    if (wl && *wl && !Proc::find_in_path("wl-copy").empty() && !Proc::find_in_path("wl-paste").empty()) {
        return Backend::Wayland;
    }
    const char* x11 = std::getenv("DISPLAY");
    if (x11 && *x11 && !Proc::find_in_path("xclip").empty()) {
        return Backend::X11;
    }
    return Backend::None;
}

std::string ClipboardBridge::backend_name(Backend b) noexcept {
    switch (b) {
        case Backend::Wayland: return "wl-clipboard";
        case Backend::X11: return "xclip";
        case Backend::None: return "none";
    }
    return "none";
}

OpResult ClipboardBridge::get_text(std::string& out) {
    out.clear();
    const auto b = detect_backend();
    if (b == Backend::Wayland) {
        const auto pr = Proc::run({"wl-paste", "--no-newline"});
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, pr.stderr_text.empty() ? "wl-paste failed" : pr.stderr_text};
        }
        out = pr.stdout_text;
        return {true, "read via wl-paste"};
    }
    if (b == Backend::X11) {
        const auto pr = Proc::run({"xclip", "-selection", "clipboard", "-o"});
        if (!pr.spawned || pr.exit_code != 0) {
            return {false, pr.stderr_text.empty() ? "xclip failed" : pr.stderr_text};
        }
        out = pr.stdout_text;
        return {true, "read via xclip"};
    }
    return {false, "no clipboard tool available (install wl-clipboard or xclip)"};
}

OpResult ClipboardBridge::set_text(const std::string& text) {
    const auto b = detect_backend();
    if (b == Backend::Wayland) {
        return spawn_with_stdin({"wl-copy"}, text);
    }
    if (b == Backend::X11) {
        return spawn_with_stdin({"xclip", "-selection", "clipboard"}, text);
    }
    return {false, "no clipboard tool available (install wl-clipboard or xclip)"};
}

} // namespace jimdroid
