---
name: jimdroid-web-server
description: "Maintain the embedded Cockpit-style WebUI (SUSE and SUSE Mono themes)."
license: "GPL-2.0-or-later"
metadata:
  category: "Frontends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Web Server

Maintain the embedded Cockpit-style WebUI (SUSE and SUSE Mono themes).

## Source of Truth

- `include/jimdroid/web_server.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `web_server.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/web_server.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``cmake --build build -j`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
