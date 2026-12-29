---
name: jimdroid-ota-downloader
description: "Handle safe OTA channel metadata and image download planning."
license: "GPL-2.0-or-later"
metadata:
  category: "Images & Storage"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Ota Downloader

Handle safe OTA channel metadata and image download planning.

## Source of Truth

- `include/jimdroid/ota_downloader.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `ota_downloader.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/ota_downloader.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid providers`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
