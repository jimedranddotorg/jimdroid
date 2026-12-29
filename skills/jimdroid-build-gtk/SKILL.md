---
name: jimdroid-build-gtk
description: "Build the native GTK4/libadwaita GNOME frontend (jimdroid-gtk)."
license: "GPL-2.0-or-later"
metadata:
  category: "Build & Testing"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Build Gtk

Build the native GTK4/libadwaita GNOME frontend (jimdroid-gtk).

## Source of Truth

- `Makefile`
- `src/gui/gtk/main.cpp`

## When to Use

Use on GNOME or GTK-based desktops.

## Procedure

1. Install `gtk4` and `libadwaita-1` dev headers.
2. Run `make gtk`.

## Verification

Run `JIMDROID_GUI_SELFTEST=1 ./build/jimdroid-gtk`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
