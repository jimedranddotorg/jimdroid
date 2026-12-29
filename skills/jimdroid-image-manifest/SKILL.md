---
name: jimdroid-image-manifest
description: "Parse, validate, and serialize unified jimdroid-image.toml manifests."
license: "GPL-2.0-or-later"
metadata:
  category: "Images & Storage"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Image Manifest

Parse, validate, and serialize unified jimdroid-image.toml manifests.

## Source of Truth

- `include/jimdroid/image_manifest.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `image_manifest.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/image_manifest.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
