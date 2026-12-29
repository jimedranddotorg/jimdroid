---
name: jimdroid-hardware-bridges
description: "Inspect Camera, Wi-Fi, Bluetooth, Mic, GPS, and Sensor host bridges."
license: "GPL-2.0-or-later"
metadata:
  category: "Audio & Input"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Hardware Bridges

Inspect Camera, Wi-Fi, Bluetooth, Mic, GPS, and Sensor host bridges.

## Source of Truth

- `include/jimdroid/hardware_bridges.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `hardware_bridges.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/hardware_bridges.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid bridges --json`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
