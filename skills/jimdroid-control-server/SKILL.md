---
name: jimdroid-control-server
description: "Work on the AF_UNIX daemon control socket with SO_PEERCRED auth."
license: "GPL-2.0-or-later"
metadata:
  category: "Daemon & IPC"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Control Server

Work on the AF_UNIX daemon control socket with SO_PEERCRED auth.

## Source of Truth

- `include/jimdroid/control_server.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `control_server.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/control_server.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid ctl /run/jimdroid/jimdroidd.sock ping`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
