---
name: jimdroid-net-proto
description: "Parse and construct RFC 1035 DNS and RFC 2131/2132 DHCPv4 packets."
license: "GPL-2.0-or-later"
metadata:
  category: "Networking"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Net Proto

Parse and construct RFC 1035 DNS and RFC 2131/2132 DHCPv4 packets.

## Source of Truth

- `include/jimdroid/net_proto.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `net_proto.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/net_proto.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``make asan`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
