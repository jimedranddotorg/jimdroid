#pragma once

#include "jimdroid/apk_inspector.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <string>
#include <vector>

namespace jimdroid {

enum class CompatFlavor {
    Foss,
    MicroG,
    GApps,
};

enum class AbiTranslator {
    None,
    LibHoudini,
    LibNdk,
    Box64,
    Qemu,
};

struct CompatPrefixInfo {
    std::string prefix_root;
    std::string flavor = "FOSS";
    std::string userland = "glibc+bionic";
    AbiTranslator translator = AbiTranslator::None;
    bool initialized = false;
    std::vector<std::string> installed_apps;
};

class CompatPrefix {
public:
    explicit CompatPrefix(std::string prefix_root);

    [[nodiscard]] const std::string& root() const noexcept { return root_; }
    [[nodiscard]] OpResult ensure_layout(CompatFlavor flavor = CompatFlavor::Foss);
    [[nodiscard]] OpResult ensure_app_sandbox(const std::string& package_id);
    [[nodiscard]] CompatPrefixInfo inspect() const;
    [[nodiscard]] static AbiTranslator select_translator(const ApkReport& apk,
                                                         const std::string& host_arch = "x86_64");
    [[nodiscard]] static std::string to_string(CompatFlavor flavor);
    [[nodiscard]] static std::string to_string(AbiTranslator tr);

private:
    std::string root_;
};

} // namespace jimdroid
