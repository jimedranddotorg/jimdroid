---
name: jimdroid-rootfs-mount
description: "Preview OverlayFS and loop-mount layouts for system/vendor images."
license: "GPL-2.0-or-later"
metadata:
  category: "Images & Storage"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Rootfs Mount

Preview OverlayFS and loop-mount layouts for system/vendor images.

## Source of Truth

- `include/jimdroid/rootfs_mount.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `rootfs_mount.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/rootfs_mount.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid mount-plan demo system.img vendor.img`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
