---
name: jimdroid-doctor
description: "Run full host readiness diagnostics across kernel, GPU, Docker, and binder."
license: "GPL-2.0-or-later"
metadata:
  category: "Diagnostics"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Doctor

Run full host readiness diagnostics across kernel, GPU, Docker, and binder.

## Source of Truth

- `include/jimdroid/doctor.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `doctor.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/doctor.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid doctor --json`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
