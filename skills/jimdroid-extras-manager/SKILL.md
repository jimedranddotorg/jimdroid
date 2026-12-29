---
name: jimdroid-extras-manager
description: "Configure libndk and libhoudini ARM translation extras."
license: "GPL-2.0-or-later"
metadata:
  category: "Images & Storage"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Extras Manager

Configure libndk and libhoudini ARM translation extras.

## Source of Truth

- `include/jimdroid/extras_manager.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `extras_manager.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/extras_manager.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid extras`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
