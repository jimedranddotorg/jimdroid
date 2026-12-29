---
name: jimdroid-upgrader
description: "Generate offline or Waydroid-to-Jimdroid upgrade plans."
license: "GPL-2.0-or-later"
metadata:
  category: "Diagnostics"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Upgrader

Generate offline or Waydroid-to-Jimdroid upgrade plans.

## Source of Truth

- `include/jimdroid/upgrader.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `upgrader.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/upgrader.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid upgrade --plan --offline`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
