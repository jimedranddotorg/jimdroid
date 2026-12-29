---
name: jimdroid-runtime-backend
description: "Implement or extend the abstract RuntimeBackend C++ interface."
license: "GPL-2.0-or-later"
metadata:
  category: "Runtime Backends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Runtime Backend

Implement or extend the abstract RuntimeBackend C++ interface.

## Source of Truth

- `include/jimdroid/runtime_backend.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `runtime_backend.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/runtime_backend.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``cmake --build build -j`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
