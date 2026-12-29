---
name: jimdroid-init-services
description: "Generate service units for systemd, OpenRC, runit, s6, and dinit."
license: "GPL-2.0-or-later"
metadata:
  category: "Daemon & IPC"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Init Services

Generate service units for systemd, OpenRC, runit, s6, and dinit.

## Source of Truth

- `include/jimdroid/init_services.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `init_services.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/init_services.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid gen-init-services`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
