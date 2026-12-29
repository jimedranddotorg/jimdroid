---
name: jimdroid-binder-parcel
description: "Read, write, and bounds-check Binder/Minder transaction parcels."
license: "GPL-2.0-or-later"
metadata:
  category: "Binder & Minder"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Binder Parcel

Read, write, and bounds-check Binder/Minder transaction parcels.

## Source of Truth

- `include/jimdroid/binder_parcel.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `binder_parcel.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/binder_parcel.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``make asan`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
