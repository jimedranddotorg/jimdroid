---
name: jimdroid-device-protocol
description: "Validate sensor/vibrator/device protocol packets safely."
license: "GPL-2.0-or-later"
metadata:
  category: "Audio & Input"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Device Protocol

Validate sensor/vibrator/device protocol packets safely.

## Source of Truth

- `include/jimdroid/device_protocol.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `device_protocol.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/device_protocol.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``make asan`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
