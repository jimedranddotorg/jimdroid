---
name: jimdroid-window-policy
description: "Configure freeform multi-window policies and form-factor bounds."
license: "GPL-2.0-or-later"
metadata:
  category: "Graphics & NVIDIA"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Window Policy

Configure freeform multi-window policies and form-factor bounds.

## Source of Truth

- `include/jimdroid/window_policy.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `window_policy.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/window_policy.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
