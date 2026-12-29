---
name: jimdroid-bionic-shim
description: "Inspect the 31-symbol Bionic-to-glibc/host compatibility shim table."
license: "GPL-2.0-or-later"
metadata:
  category: "Compat Backend"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Bionic Shim

Inspect the 31-symbol Bionic-to-glibc/host compatibility shim table.

## Source of Truth

- `include/jimdroid/bionic_shim.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `bionic_shim.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/bionic_shim.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid compat shim`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
