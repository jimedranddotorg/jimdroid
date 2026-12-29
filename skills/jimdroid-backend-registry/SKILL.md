---
name: jimdroid-backend-registry
description: "Register or query LXC, systemd-nspawn, and compat runtime backends."
license: "GPL-2.0-or-later"
metadata:
  category: "Runtime Backends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Backend Registry

Register or query LXC, systemd-nspawn, and compat runtime backends.

## Source of Truth

- `include/jimdroid/backend_registry.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `backend_registry.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/backend_registry.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid probe --json`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
