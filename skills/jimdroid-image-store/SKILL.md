---
name: jimdroid-image-store
description: "Verify FIPS 180-4 SHA-256 checksums for local system/vendor images."
license: "GPL-2.0-or-later"
metadata:
  category: "Images & Storage"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Image Store

Verify FIPS 180-4 SHA-256 checksums for local system/vendor images.

## Source of Truth

- `include/jimdroid/image_store.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `image_store.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/image_store.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid verify-image system.img vendor.img`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
