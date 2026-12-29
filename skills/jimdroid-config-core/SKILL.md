---
name: jimdroid-config-core
description: "Load, validate, and edit Jimdroid instance configuration files."
license: "GPL-2.0-or-later"
metadata:
  category: "Configuration"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Config Core

Load, validate, and edit Jimdroid instance configuration files.

## Source of Truth

- `include/jimdroid/config.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `config.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/config.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid instance list`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
