---
name: jimdroid-bionic-runtime
description: "Test live dlopen/dlsym redirection for Bionic runtime shims."
license: "GPL-2.0-or-later"
metadata:
  category: "Compat Backend"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Bionic Runtime

Test live dlopen/dlsym redirection for Bionic runtime shims.

## Source of Truth

- `include/jimdroid/bionic_runtime.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `bionic_runtime.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/bionic_runtime.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
