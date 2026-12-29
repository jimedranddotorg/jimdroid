---
name: jimdroid-adb-bridge
description: "Configure localhost-only ADB bridges (5505 container / 5005 compat) for IDEs and ADEs."
license: "GPL-2.0-or-later"
metadata:
  category: "ADB & IDE"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Adb Bridge

Configure localhost-only ADB bridges (5505 container / 5005 compat) for IDEs and ADEs.

## Source of Truth

- `include/jimdroid/adb_bridge.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `adb_bridge.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/adb_bridge.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid status`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
