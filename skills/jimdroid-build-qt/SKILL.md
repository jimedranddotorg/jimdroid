---
name: jimdroid-build-qt
description: "Build the native Qt6 Widgets KDE frontend (jimdroid-gui)."
license: "GPL-2.0-or-later"
metadata:
  category: "Build & Testing"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Build Qt

Build the native Qt6 Widgets KDE frontend (jimdroid-gui).

## Source of Truth

- `Makefile`
- `src/gui/qt/main.cpp`

## When to Use

Use on KDE Plasma or Qt-based desktops.

## Procedure

1. Install `Qt6Widgets` dev headers.
2. Run `make qt`.

## Verification

Run `QT_QPA_PLATFORM=offscreen ./build/jimdroid-gui --selftest`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
