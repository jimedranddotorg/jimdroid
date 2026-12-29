#include "jimdroid/backend_registry.hpp"

namespace jimdroid {

std::unique_ptr<RuntimeBackend> BackendRegistry::create(BackendKind kind) {
    switch (kind) {
        case BackendKind::Lxc: return make_lxc_backend();
        case BackendKind::Nspawn: return make_nspawn_backend();
        case BackendKind::Compat: return make_compat_backend();
    }
    return nullptr;
}

std::vector<BackendKind> BackendRegistry::available_backends() {
    std::vector<BackendKind> out;
    for (BackendKind k : {BackendKind::Lxc, BackendKind::Nspawn, BackendKind::Compat}) {
        auto b = create(k);
        if (b && b->is_available()) {
            out.push_back(k);
        }
    }
    return out;
}

bool BackendRegistry::parse_kind(std::string_view name, BackendKind& out) {
    if (name == "lxc") { out = BackendKind::Lxc; return true; }
    if (name == "nspawn" || name == "systemd-nspawn") { out = BackendKind::Nspawn; return true; }
    if (name == "compat") { out = BackendKind::Compat; return true; }
    return false;
}

} // namespace jimdroid
