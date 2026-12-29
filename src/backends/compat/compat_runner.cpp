#include "jimdroid/compat_runner.hpp"

#include "jimdroid/bionic_runtime.hpp"
#include "jimdroid/desktop_entry.hpp"
#include "jimdroid/proc.hpp"

#include <cstdlib>
#include <filesystem>

namespace jimdroid {

CompatLaunchPlan CompatRunner::build_plan(const std::string& apk_path,
                                          const std::string& prefix_root,
                                          const std::string& host_arch,
                                          std::uint16_t adb_port) {
    CompatLaunchPlan plan;
    plan.apk_path = apk_path;
    plan.prefix_root = prefix_root;
    plan.adb_port = adb_port;

    const auto apk = ApkInspector::inspect_file(apk_path, host_arch);
    if (!apk.valid_zip || !apk.has_manifest) {
        plan.error = apk.error.empty() ? "invalid APK (missing AndroidManifest.xml)" : apk.error;
        return plan;
    }

    plan.valid = true;
    plan.package_id = DesktopEntryStore::sanitize_token(
        std::filesystem::path(apk_path).stem().string());
    plan.translator = CompatPrefix::select_translator(apk, host_arch);

    if (!Proc::find_in_path("dalvikvm").empty()) {
        plan.dex_runtime = "dalvikvm";
    } else if (!Proc::find_in_path("art").empty()) {
        plan.dex_runtime = "art";
    } else if (!Proc::find_in_path("java").empty()) {
        plan.dex_runtime = "java";
    } else {
        plan.dex_runtime = "none";
        plan.warnings.push_back("no dalvikvm/art/java runtime found in PATH");
    }

    const char* wl = std::getenv("WAYLAND_DISPLAY");
    const char* x11 = std::getenv("DISPLAY");
    if (wl && *wl) plan.display_backend = "wayland";
    else if (x11 && *x11) plan.display_backend = "x11";
    else plan.display_backend = "headless-webrtc";

    if (plan.translator != AbiTranslator::None) {
        plan.warnings.push_back("non-native ABI detected; translator=" + CompatPrefix::to_string(plan.translator));
    }

    plan.env_vars = {
        "JIMDROID_MODE=compat",
        "JIMDROID_PREFIX=" + prefix_root,
        "JIMDROID_PACKAGE=" + plan.package_id,
        "JIMDROID_ADB_PORT=" + std::to_string(adb_port),
        "JIMDROID_WIFI_BRIDGE=mandatory",
        "JIMDROID_DISPLAY=" + plan.display_backend,
        "JIMDROID_TRANSLATOR=" + CompatPrefix::to_string(plan.translator),
        "ANDROID_DATA=" + prefix_root + "/data",
        "ANDROID_ROOT=" + prefix_root + "/system",
    };
    return plan;
}

OpResult CompatRunner::verify_bionic_runtime() {
    jimdroid_prop_clear();
    if (jimdroid_prop_set("ro.jimdroid.compat", "1") != 0) {
        return {false, "jimdroid_prop_set failed"};
    }
    char buf[JIMDROID_PROP_VALUE_MAX] = {};
    const int n = jimdroid_prop_get("ro.jimdroid.compat", buf);
    jimdroid_prop_clear();
    if (n != 1 || buf[0] != '1') {
        return {false, "jimdroid_prop_get mismatch"};
    }
    void* sym = jimdroid_bionic_dlsym(nullptr, "__system_property_get");
    if (sym != reinterpret_cast<void*>(&jimdroid_prop_get)) {
        return {false, "jimdroid_bionic_dlsym redirect mismatch"};
    }
    return {true, "bionic runtime shim verified"};
}

} // namespace jimdroid
