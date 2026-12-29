---
name: jimdroid-proc-helpers
description: "Inspect safe subprocess spawning and output capture helpers."
license: "GPL-2.0-or-later"
metadata:
  category: "Daemon & IPC"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Proc Helpers

Inspect safe subprocess spawning and output capture helpers.

## Source of Truth

- `include/jimdroid/proc.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `proc.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/proc.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
