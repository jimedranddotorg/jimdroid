# AGENTS.md — Jimdroid

These rules apply to anyone—human or automated—working inside the Jimdroid repository. Read them carefully before editing code or opening commits.

## 1. Little Meat Proxy (LMP) Policy

Human critical thinking stays in the loop at all times. Inspired by [nomeatproxy.com](https://github.com/RobeyBeswick/nomeatproxy), a "meat proxy" is someone who hands every decision over to an LLM without checking the output. Don't do that here:

- Verify claims against actual files, compiler output, and test results.
- Never assume an API, URL, flag, or header exists—inspect it first.
- Keep commits small enough that a human reviewer can read and reason about them.

## 2. Zero AI Slop

- Do not ship placeholder bugs, dead stubs that pretend to work, or fake success messages when an operation isn't implemented.
- Do not add LLM-generated filler images or bloated marketing prose.
- Do not over-engineer: solve the actual task cleanly with the simplest code that works reliably.

## 3. LLM-Generated Commits

LLM-generated or LLM-assisted commits are allowed **only** when they are:

- Reviewed by a human (or verified rigorously against real builds and tests).
- Clean under `-Wall -Wextra -Wpedantic`.
- Passing `ctest --test-dir build --output-on-failure` (and ASan/UBSan when changing parsers, sockets, or memory handling).
- Honest about what works now versus what is still pending.

If anything looks broken, ask for revisions instead of pushing it forward.

## 4. Language, Build & License

- **Core daemon & CLI:** Pure C++20/23 built with **CMake**.
- **Optional desktop GUIs:** Native GTK4/libadwaita (`-DJIMDROID_ENABLE_GTK=ON`) and Qt6 Widgets (`-DJIMDROID_ENABLE_QT=ON`). Leave both `OFF` for headless builds.
- **License:** **GPL-2.0-or-later**.
- **Packaging:** Native distro packages prioritized; Inno-like `.run` installer planned for generic Linux. Flatpak and AppImage are not adopted.

## 5. Local Reference Sources

These directories live locally for clean-room reference and are **excluded by `.gitignore`**:

- `refrences/` — 10 upstream reference repositories (`waydroid-1.6.3`, `waydroid-feat-multi-instance`, `lapis-0.7.0`, `droidloom-0.1.0-74`, `gbos-waydroid-0.8.4-pre`, `waydroid-helper-0.3.6`, `Waydroid-Remote-Web-main`, `android_translation_layer-master`, `winedroid-main`, `waydroid-nvidia-0.4.0`).
- `hardware-vendor-refrences/` — `android_hardware_waydroid`, `android_vendor_waydroid`.
- `docs-refrence/` — Waydroid documentation reference checkout.
- `/home/jimedrand/Git/minder/` — Minder binder IPC C headers (`include/minder_core.h`, `include/minder_pal.h`, `include/minder_uapi.h`).

## 6. Rolling Release Format

Use `yymmdd-<6commitcode>` for release tags and version strings (for example, `261229-583500`). CMake generates `JIMDROID_VERSION` automatically from the UTC date and short Git commit hash.
