---
name: jimdroid-host-probe
description: "Probe init system, GPU/NVIDIA/VM status, cameras, WLAN, and audio."
license: "GPL-2.0-or-later"
metadata:
  category: "Diagnostics"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Host Probe

Probe init system, GPU/NVIDIA/VM status, cameras, WLAN, and audio.

## Source of Truth

- `include/jimdroid/host_probe.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `host_probe.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/host_probe.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid probe --json`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
