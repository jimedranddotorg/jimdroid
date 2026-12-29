---
name: jimdroid-dbus-compat
description: "Generate Waydroid-compatible D-Bus and Polkit policy files."
license: "GPL-2.0-or-later"
metadata:
  category: "Desktop Integration"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Dbus Compat

Generate Waydroid-compatible D-Bus and Polkit policy files.

## Source of Truth

- `include/jimdroid/dbus_compat.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `dbus_compat.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/dbus_compat.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid gen-dbus-compat`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
