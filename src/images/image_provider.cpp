#include "jimdroid/image_provider.hpp"

namespace jimdroid {

std::vector<ImageProviderInfo> ImageProviders::all() {
    return {
        {
            .id = "waydroid",
            .has_live_ota = true,
            .system_ota = "https://ota.waydro.id/system",
            .vendor_ota = "https://ota.waydro.id/vendor",
            .notes = "Official Waydroid OTA channels",
        },
        {
            .id = "lapis",
            .has_live_ota = true,
            .system_ota = "https://ota.waydro.id/system",
            .vendor_ota = "https://ota.waydro.id/vendor",
            .notes = "Reuses Waydroid OTA channels (verified in lapis-0.7.0/internal/compat/compat.go)",
        },
        {
            .id = "droidloom",
            .has_live_ota = false,
            .system_ota = "",
            .vendor_ota = "",
            .notes = "Local import only (no live OTA channel yet)",
        },
        {
            .id = "jimdroid",
            .has_live_ota = false,
            .system_ota = "",
            .vendor_ota = "",
            .notes = "Local import / future jimedranddotorg/uas releases",
        },
        {
            .id = "local-custom",
            .has_live_ota = false,
            .system_ota = "",
            .vendor_ota = "",
            .notes = "User-supplied local system.img + vendor.img",
        },
    };
}

bool ImageProviders::find(std::string_view id, ImageProviderInfo& out) {
    for (const auto& provider : all()) {
        if (provider.id == id) {
            out = provider;
            return true;
        }
    }
    return false;
}

} // namespace jimdroid
