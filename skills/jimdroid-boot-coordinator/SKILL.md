---
name: jimdroid-boot-coordinator
description: "Generate and debug coordinated container boot plans."
license: "GPL-2.0-or-later"
metadata:
  category: "Runtime Backends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Boot Coordinator

Generate and debug coordinated container boot plans.

## Source of Truth

- `include/jimdroid/boot_coordinator.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `boot_coordinator.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/boot_coordinator.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid boot-plan demo system.img vendor.img`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
