---
name: jimdroid-image-provider
description: "Query verified OTA image providers (waydroid, lapis, droidloom, jimdroid)."
license: "GPL-2.0-or-later"
metadata:
  category: "Images & Storage"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Image Provider

Query verified OTA image providers (waydroid, lapis, droidloom, jimdroid).

## Source of Truth

- `include/jimdroid/image_provider.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `image_provider.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/image_provider.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid providers`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
