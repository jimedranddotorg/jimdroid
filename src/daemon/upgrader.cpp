#include "jimdroid/upgrader.hpp"

#include <cctype>

namespace jimdroid {

bool VersionTuple::parse(std::string_view text, VersionTuple& out) {
    out = VersionTuple{};
    int parts[3] = {0, 0, 0};
    int idx = 0;
    bool saw_digit = false;
    std::size_t i = 0;
    while (i < text.size() && idx < 3) {
        if (std::isdigit(static_cast<unsigned char>(text[i]))) {
            saw_digit = true;
            parts[idx] = parts[idx] * 10 + (text[i] - '0');
            ++i;
        } else if (text[i] == '.') {
            ++idx;
            ++i;
        } else {
            break;
        }
    }
    if (!saw_digit) return false;
    out.major = parts[0];
    out.minor = parts[1];
    out.patch = parts[2];
    return true;
}

UpgradePlan Upgrader::build_plan(std::string_view old_tools_version,
                                 bool offline,
                                 bool preinstalled_image,
                                 bool was_running) {
    UpgradePlan p;
    VersionTuple old_ver{};
    const bool parsed = VersionTuple::parse(old_tools_version, old_ver);

    if (was_running) {
        p.steps.push_back("stop running container");
    }
    if (parsed && old_ver <= VersionTuple{1, 3, 4}) {
        p.needs_permission_tighten = true;
        p.steps.push_back("tighten workdir permissions (chmod g-w,o-w) and remove legacy session.cfg");
    }
    if (parsed && old_ver <= VersionTuple{1, 6, 0}) {
        p.disable_auto_adb = true;
        p.steps.push_back("migrate legacy auto_adb=False for secure ADB prompt handling");
    }
    p.steps.push_back("probe and load binder/minder nodes");
    p.fetch_images = !offline && !preinstalled_image;
    if (p.fetch_images) {
        p.steps.push_back("fetch updated images from configured OTA channel with SHA-256 verification");
    } else if (preinstalled_image) {
        p.steps.push_back("skip image download (preinstalled image path)");
    } else {
        p.steps.push_back("skip image download (offline upgrade)");
    }
    p.steps.push_back("regenerate LXC config and base Android properties");
    if (was_running) {
        p.steps.push_back("restart container");
    }
    return p;
}

} // namespace jimdroid
