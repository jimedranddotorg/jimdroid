---
name: jimdroid-net-manager
description: "Plan jimdroid0 bridge creation, IPv4 subnetting, and teardown."
license: "GPL-2.0-or-later"
metadata:
  category: "Networking"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Net Manager

Plan jimdroid0 bridge creation, IPv4 subnetting, and teardown.

## Source of Truth

- `include/jimdroid/net_manager.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `net_manager.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/net_manager.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid net plan`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
