---
name: jimdroid-session-manager
description: "Manage per-user Android session lifecycle and Waydroid aliases."
license: "GPL-2.0-or-later"
metadata:
  category: "Runtime Backends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Session Manager

Manage per-user Android session lifecycle and Waydroid aliases.

## Source of Truth

- `include/jimdroid/session_manager.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `session_manager.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/session_manager.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid session start`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
