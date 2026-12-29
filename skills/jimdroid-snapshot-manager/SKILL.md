---
name: jimdroid-snapshot-manager
description: "Create, list, restore, remove, and clone OverlayFS snapshots."
license: "GPL-2.0-or-later"
metadata:
  category: "Images & Storage"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Snapshot Manager

Create, list, restore, remove, and clone OverlayFS snapshots.

## Source of Truth

- `include/jimdroid/snapshot_manager.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `snapshot_manager.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/snapshot_manager.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid snapshot list demo`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
