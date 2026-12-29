---
name: jimdroid-seccomp-filter
description: "Review container seccomp profiles and syscall safety rules."
license: "GPL-2.0-or-later"
metadata:
  category: "Daemon & IPC"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Seccomp Filter

Review container seccomp profiles and syscall safety rules.

## Source of Truth

- `include/jimdroid/seccomp_filter.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `seccomp_filter.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/seccomp_filter.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
