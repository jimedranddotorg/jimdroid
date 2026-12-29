---
name: jimdroid-build-headless
description: "Build Jimdroid daemon, CLI, TUI, and WebUI without GTK4 or Qt6."
license: "GPL-2.0-or-later"
metadata:
  category: "Build & Testing"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Build Headless

Build Jimdroid daemon, CLI, TUI, and WebUI without GTK4 or Qt6.

## Source of Truth

- `Makefile`
- `CMakeLists.txt`

## When to Use

Use on servers, CI, or minimal Linux desktops.

## Procedure

1. Run `make headless`.
2. Verify `build/jimdroid`, `build/jimdroidd`, and `build/jimdroid-tui` exist.

## Verification

Run `make test`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
