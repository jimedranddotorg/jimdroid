---
name: jimdroid-cpu-placement
description: "Tune CPU affinity and placement policies for Android containers."
license: "GPL-2.0-or-later"
metadata:
  category: "Runtime Backends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Cpu Placement

Tune CPU affinity and placement policies for Android containers.

## Source of Truth

- `include/jimdroid/cpu_placement.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `cpu_placement.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/cpu_placement.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
