#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <string>

namespace jimdroid {

// Real Wayland (wl-clipboard) / X11 (xclip) bidirectional clipboard bridge.
class ClipboardBridge {
public:
    enum class Backend {
        None,
        Wayland,
        X11,
    };

    [[nodiscard]] static Backend detect_backend();
    [[nodiscard]] static std::string backend_name(Backend b) noexcept;
    [[nodiscard]] static OpResult get_text(std::string& out);
    [[nodiscard]] static OpResult set_text(const std::string& text);
};

} // namespace jimdroid
