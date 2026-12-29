#include "jimdroid/extras_manager.hpp"

#include <sstream>

namespace jimdroid {

namespace {

std::map<std::string, std::string> base_abi_props() {
    return {
        {"ro.product.cpu.abilist", "x86_64,x86,arm64-v8a,armeabi-v7a,armeabi"},
        {"ro.product.cpu.abilist32", "x86,armeabi-v7a,armeabi"},
        {"ro.product.cpu.abilist64", "x86_64,arm64-v8a"},
        {"ro.dalvik.vm.isa.arm", "x86"},
        {"ro.dalvik.vm.isa.arm64", "x86_64"},
        {"ro.enable.native.bridge.exec", "1"},
    };
}

} // namespace

std::vector<ExtraSpec> ExtrasManager::catalog() {
    const std::string ndk_base = "https://github.com/supremegamers/vendor_google_proprietary_ndk_translation-prebuilt/archive/";
    const std::string houdini_base = "https://github.com/supremegamers/vendor_intel_proprietary_houdini/archive/";

    auto ndk_props = base_abi_props();
    ndk_props["ro.dalvik.vm.native.bridge"] = "libndk_translation.so";
    ndk_props["ro.vendor.enable.native.bridge.exec"] = "1";
    ndk_props["ro.vendor.enable.native.bridge.exec64"] = "1";
    ndk_props["ro.ndk_translation.version"] = "0.2.3";

    auto houdini_props = base_abi_props();
    houdini_props["ro.dalvik.vm.native.bridge"] = "libhoudini.so";

    const std::string houdini_rc =
        "on early-init\n"
        "    mount binfmt_misc binfmt_misc /proc/sys/fs/binfmt_misc\n\n"
        "on property:ro.enable.native.bridge.exec=1\n"
        "    exec -- /system/bin/sh -c \"echo ':arm_exe:M::\\\\x7f\\\\x45\\\\x4c\\\\x46\\\\x01\\\\x01\\\\x01\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x02\\\\x00\\\\x28::/system/bin/houdini:P' > /proc/sys/fs/binfmt_misc/register\"\n"
        "    exec -- /system/bin/sh -c \"echo ':arm_dyn:M::\\\\x7f\\\\x45\\\\x4c\\\\x46\\\\x01\\\\x01\\\\x01\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x00\\\\x03\\\\x00\\\\x28::/system/bin/houdini:P' >> /proc/sys/fs/binfmt_misc/register\"\n";

    return {
        {
            .id = "libndk",
            .description = "ARM translation from ChromeOS (faster on AMD)",
            .sources = {
                {"11", ndk_base + "9324a8914b649b885dad6f2bfd14a67e5d1520bf.zip", "c9572672d1045594448068079b34c350",
                 "vendor_google_proprietary_ndk_translation-prebuilt-9324a8914b649b885dad6f2bfd14a67e5d1520bf/prebuilts/"},
                {"13", ndk_base + "68734c52556d3d7a6db34c603dd9276915c29f2f.zip", "0b2207c490fcb400aa5c87fcf0d52d38",
                 "vendor_google_proprietary_ndk_translation-prebuilt-68734c52556d3d7a6db34c603dd9276915c29f2f/prebuilts/"},
            },
            .props = std::move(ndk_props),
            .init_rc = {},
        },
        {
            .id = "libhoudini",
            .description = "ARM translation from Intel (broadest app compatibility)",
            .sources = {
                {"11", houdini_base + "81f2a51ef539a35aead396ab7fce2adf89f46e88.zip", "fbff756612b4144797fbc99eadcb6653",
                 "vendor_intel_proprietary_houdini-81f2a51ef539a35aead396ab7fce2adf89f46e88/prebuilts/"},
                {"13", houdini_base + "2f8f088671182e17e67321e098e8411a3972a628.zip", "37fe0899f1e4da7f9a724cca1c1ab1ea",
                 "vendor_intel_proprietary_houdini-2f8f088671182e17e67321e098e8411a3972a628/prebuilts/"},
            },
            .props = std::move(houdini_props),
            .init_rc = houdini_rc,
        },
    };
}

bool ExtrasManager::find(std::string_view id, ExtraSpec& out) {
    for (const auto& e : catalog()) {
        if (e.id == id) {
            out = e;
            return true;
        }
    }
    return false;
}

bool ExtrasManager::find_source(const ExtraSpec& spec,
                                std::string_view android_major,
                                ExtraSource& out) {
    for (const auto& s : spec.sources) {
        if (s.android_major == android_major) {
            out = s;
            return true;
        }
    }
    return false;
}

std::string ExtrasManager::format_props(const ExtraSpec& spec) {
    std::ostringstream o;
    for (const auto& [k, v] : spec.props) {
        o << k << '=' << v << '\n';
    }
    return o.str();
}

} // namespace jimdroid
