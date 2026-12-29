---
name: jimdroid-compat-prefix
description: "Initialize isolated per-app compat sandbox prefixes."
license: "GPL-2.0-or-later"
metadata:
  category: "Compat Backend"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Compat Prefix

Initialize isolated per-app compat sandbox prefixes.

## Source of Truth

- `include/jimdroid/compat_prefix.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `compat_prefix.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/compat_prefix.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid compat init demo`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
