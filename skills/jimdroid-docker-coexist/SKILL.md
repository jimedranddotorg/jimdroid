---
name: jimdroid-docker-coexist
description: "Generate idempotent nftables/iptables rules so Docker and LXC coexist."
license: "GPL-2.0-or-later"
metadata:
  category: "Networking"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Docker Coexist

Generate idempotent nftables/iptables rules so Docker and LXC coexist.

## Source of Truth

- `include/jimdroid/docker_coexist.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `docker_coexist.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/docker_coexist.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid docker-rules`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
