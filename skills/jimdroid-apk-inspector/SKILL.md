---
name: jimdroid-apk-inspector
description: "Inspect APK ZIP entries, DEX presence, and native ABI compatibility."
license: "GPL-2.0-or-later"
metadata:
  category: "Compat Backend"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Apk Inspector

Inspect APK ZIP entries, DEX presence, and native ABI compatibility.

## Source of Truth

- `include/jimdroid/apk_inspector.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `apk_inspector.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/apk_inspector.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid apk inspect app.apk`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
