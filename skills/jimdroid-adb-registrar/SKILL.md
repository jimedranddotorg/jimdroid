---
name: jimdroid-adb-registrar
description: "Register and track per-instance ADB ports without port collisions."
license: "GPL-2.0-or-later"
metadata:
  category: "ADB & IDE"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Adb Registrar

Register and track per-instance ADB ports without port collisions.

## Source of Truth

- `include/jimdroid/adb_registrar.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `adb_registrar.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/adb_registrar.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid instance list`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
