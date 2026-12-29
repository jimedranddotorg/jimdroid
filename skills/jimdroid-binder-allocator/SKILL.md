---
name: jimdroid-binder-allocator
description: "Manage binder/Minder mmap buffer allocations safely."
license: "GPL-2.0-or-later"
metadata:
  category: "Binder & Minder"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Binder Allocator

Manage binder/Minder mmap buffer allocations safely.

## Source of Truth

- `include/jimdroid/binder_allocator.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `binder_allocator.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/binder_allocator.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
