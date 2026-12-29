---
name: jimdroid-nested-container
description: "Check readiness to run Jimdroid inside Docker, Podman, or LXC."
license: "GPL-2.0-or-later"
metadata:
  category: "Runtime Backends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Nested Container

Check readiness to run Jimdroid inside Docker, Podman, or LXC.

## Source of Truth

- `include/jimdroid/nested_container.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `nested_container.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/nested_container.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid nested-check --json`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
