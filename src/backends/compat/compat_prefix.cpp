#include "jimdroid/compat_prefix.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace jimdroid {

namespace fs = std::filesystem;

CompatPrefix::CompatPrefix(std::string prefix_root)
    : root_(std::move(prefix_root)) {}

std::string CompatPrefix::to_string(CompatFlavor flavor) {
    switch (flavor) {
        case CompatFlavor::Foss: return "FOSS";
        case CompatFlavor::MicroG: return "MICROG";
        case CompatFlavor::GApps: return "GAPPS";
    }
    return "FOSS";
}

std::string CompatPrefix::to_string(AbiTranslator tr) {
    switch (tr) {
        case AbiTranslator::None: return "none";
        case AbiTranslator::LibHoudini: return "libhoudini";
        case AbiTranslator::LibNdk: return "libndk";
        case AbiTranslator::Box64: return "box64";
        case AbiTranslator::Qemu: return "qemu";
    }
    return "none";
}

OpResult CompatPrefix::ensure_layout(CompatFlavor flavor) {
    std::error_code ec;
    const fs::path r(root_);
    for (const char* sub : {
             "system/lib64",
             "system/lib",
             "vendor/lib64",
             "bionic-shim",
             "data/app",
             "data/data",
             "sdcard/Android/data",
             "cache/dex2oat",
             "run",
         }) {
        fs::create_directories(r / sub, ec);
        if (ec) {
            return {false, "failed to create compat prefix dir " + std::string(sub) + ": " + ec.message()};
        }
    }

    const fs::path meta = r / "prefix.conf";
    std::ofstream out(meta, std::ios::trunc);
    if (!out.is_open()) {
        return {false, "cannot write prefix metadata: " + meta.string()};
    }
    out << "flavor = " << to_string(flavor) << '\n'
        << "userland = glibc+bionic\n"
        << "wifi_bridge = mandatory\n"
        << "adb_port = 5005\n";
    if (!out.good()) {
        return {false, "write failed for prefix metadata"};
    }
    return {true, "compat prefix initialized at " + root_ + " (" + to_string(flavor) + ")"};
}

OpResult CompatPrefix::ensure_app_sandbox(const std::string& package_id) {
    if (package_id.empty() || package_id.find('/') != std::string::npos || package_id.find("..") != std::string::npos) {
        return {false, "invalid package id: " + package_id};
    }
    std::error_code ec;
    const fs::path r(root_);
    fs::create_directories(r / "data/app" / package_id, ec);
    fs::create_directories(r / "data/data" / package_id, ec);
    fs::create_directories(r / "sdcard/Android/data" / package_id, ec);
    if (ec) {
        return {false, "failed to create app sandbox: " + ec.message()};
    }
    return {true, "sandbox ready for " + package_id};
}

CompatPrefixInfo CompatPrefix::inspect() const {
    CompatPrefixInfo info;
    info.prefix_root = root_;
    std::error_code ec;
    const fs::path r(root_);
    const fs::path meta = r / "prefix.conf";
    info.initialized = fs::exists(meta, ec);
    if (info.initialized) {
        std::ifstream in(meta);
        std::string line;
        while (std::getline(in, line)) {
            if (line.rfind("flavor = ", 0) == 0) info.flavor = line.substr(9);
            else if (line.rfind("userland = ", 0) == 0) info.userland = line.substr(11);
        }
    }
    const fs::path apps_dir = r / "data/data";
    if (fs::is_directory(apps_dir, ec)) {
        for (const auto& e : fs::directory_iterator(apps_dir, ec)) {
            if (e.is_directory(ec)) {
                info.installed_apps.push_back(e.path().filename().string());
            }
        }
        std::sort(info.installed_apps.begin(), info.installed_apps.end());
    }
    return info;
}

AbiTranslator CompatPrefix::select_translator(const ApkReport& apk, const std::string& host_arch) {
    if (apk.abis.empty()) return AbiTranslator::None;
    if (std::find(apk.abis.begin(), apk.abis.end(), host_arch) != apk.abis.end()) {
        return AbiTranslator::None;
    }
    if (host_arch == "x86_64" && std::find(apk.abis.begin(), apk.abis.end(), "x86") != apk.abis.end()) {
        return AbiTranslator::None;
    }
    const bool has_arm64 = std::find(apk.abis.begin(), apk.abis.end(), "arm64-v8a") != apk.abis.end();
    const bool has_arm32 = std::find(apk.abis.begin(), apk.abis.end(), "armeabi-v7a") != apk.abis.end();
    if (host_arch == "x86_64" && (has_arm64 || has_arm32)) {
        // Prefer libndk (open-friendly / modern Android translation) if available, otherwise libhoudini/box64/qemu.
        std::error_code ec;
        if (fs::exists("/usr/lib/libndk_translation.so", ec) || fs::exists("/usr/lib64/libndk_translation.so", ec)) {
            return AbiTranslator::LibNdk;
        }
        if (fs::exists("/usr/lib/libhoudini.so", ec) || fs::exists("/usr/lib64/libhoudini.so", ec)) {
            return AbiTranslator::LibHoudini;
        }
        return AbiTranslator::Qemu;
    }
    if (host_arch == "aarch64" && std::find(apk.abis.begin(), apk.abis.end(), "x86_64") != apk.abis.end()) {
        return AbiTranslator::Box64;
    }
    return AbiTranslator::Qemu;
}

} // namespace jimdroid
