---
name: jimdroid-dhcp-server
description: "Debug the built-in RFC 2131/2132 DHCPv4 server bound to jimdroid0."
license: "GPL-2.0-or-later"
metadata:
  category: "Networking"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Dhcp Server

Debug the built-in RFC 2131/2132 DHCPv4 server bound to jimdroid0.

## Source of Truth

- `include/jimdroid/dhcp_server.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `dhcp_server.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/dhcp_server.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid net plan`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
