---
name: jimdroid-clipboard-bridge
description: "Bridge clipboard text between Linux Wayland/X11 and Android."
license: "GPL-2.0-or-later"
metadata:
  category: "Desktop Integration"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Clipboard Bridge

Bridge clipboard text between Linux Wayland/X11 and Android.

## Source of Truth

- `include/jimdroid/clipboard_bridge.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `clipboard_bridge.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/clipboard_bridge.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid clipboard get`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
