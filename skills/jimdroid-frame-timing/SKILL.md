---
name: jimdroid-frame-timing
description: "Tune frame pacing and high-refresh vsync snap windows."
license: "GPL-2.0-or-later"
metadata:
  category: "Graphics & NVIDIA"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Frame Timing

Tune frame pacing and high-refresh vsync snap windows.

## Source of Truth

- `include/jimdroid/frame_timing.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `frame_timing.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/frame_timing.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid nvidia --refresh 240`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
