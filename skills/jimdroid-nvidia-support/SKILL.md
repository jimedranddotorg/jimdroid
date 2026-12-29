---
name: jimdroid-nvidia-support
description: "Configure nvidia-prolapse, glibc-shim, venus, and software fallback."
license: "GPL-2.0-or-later"
metadata:
  category: "Graphics & NVIDIA"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Nvidia Support

Configure nvidia-prolapse, glibc-shim, venus, and software fallback.

## Source of Truth

- `include/jimdroid/nvidia_support.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `nvidia_support.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/nvidia_support.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid nvidia --json`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
