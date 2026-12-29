#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <memory>
#include <string_view>
#include <vector>

namespace jimdroid {

std::unique_ptr<RuntimeBackend> make_lxc_backend();
std::unique_ptr<RuntimeBackend> make_nspawn_backend();
std::unique_ptr<RuntimeBackend> make_compat_backend();

class BackendRegistry {
public:
    [[nodiscard]] static std::unique_ptr<RuntimeBackend> create(BackendKind kind);
    [[nodiscard]] static std::vector<BackendKind> available_backends();
    [[nodiscard]] static bool parse_kind(std::string_view name, BackendKind& out);
};

} // namespace jimdroid
