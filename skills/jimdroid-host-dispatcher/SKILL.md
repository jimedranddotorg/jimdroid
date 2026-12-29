---
name: jimdroid-host-dispatcher
description: "Route incoming Android HAL requests to host service handlers."
license: "GPL-2.0-or-later"
metadata:
  category: "Binder & Minder"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Host Dispatcher

Route incoming Android HAL requests to host service handlers.

## Source of Truth

- `include/jimdroid/host_service_dispatcher.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `host_service_dispatcher.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/host_service_dispatcher.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid services`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
