---
name: jimdroid-props-gen
description: "Generate Android system/vendor properties for an instance."
license: "GPL-2.0-or-later"
metadata:
  category: "Configuration"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Props Gen

Generate Android system/vendor properties for an instance.

## Source of Truth

- `include/jimdroid/props_gen.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `props_gen.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/props_gen.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid instance props demo`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
