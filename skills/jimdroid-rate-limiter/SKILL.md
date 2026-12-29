---
name: jimdroid-rate-limiter
description: "Configure control socket request rate limiting (60 req/s cap)."
license: "GPL-2.0-or-later"
metadata:
  category: "Daemon & IPC"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Rate Limiter

Configure control socket request rate limiting (60 req/s cap).

## Source of Truth

- `include/jimdroid/rate_limiter.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `rate_limiter.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/rate_limiter.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
