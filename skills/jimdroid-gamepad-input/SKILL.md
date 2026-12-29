---
name: jimdroid-gamepad-input
description: "Map Linux evdev gamepads into Android input events."
license: "GPL-2.0-or-later"
metadata:
  category: "Audio & Input"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Gamepad Input

Map Linux evdev gamepads into Android input events.

## Source of Truth

- `include/jimdroid/gamepad_input.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `gamepad_input.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/gamepad_input.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
