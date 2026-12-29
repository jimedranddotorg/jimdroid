---
name: jimdroid-service-manager
description: "Interact with checkService, getService, addService, and listServices."
license: "GPL-2.0-or-later"
metadata:
  category: "Binder & Minder"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Service Manager

Interact with checkService, getService, addService, and listServices.

## Source of Truth

- `include/jimdroid/service_manager.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `service_manager.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/service_manager.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid services`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
