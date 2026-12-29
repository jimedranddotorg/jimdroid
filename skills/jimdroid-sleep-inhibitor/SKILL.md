---
name: jimdroid-sleep-inhibitor
description: "Prevent host suspend while active Android sessions are running."
license: "GPL-2.0-or-later"
metadata:
  category: "Desktop Integration"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Sleep Inhibitor

Prevent host suspend while active Android sessions are running.

## Source of Truth

- `include/jimdroid/sleep_inhibitor.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `sleep_inhibitor.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/sleep_inhibitor.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
