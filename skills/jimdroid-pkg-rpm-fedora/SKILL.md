---
name: jimdroid-pkg-rpm-fedora
description: "Build or review the Fedora RPM spec with GTK4/libadwaita and systemd macros."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Rpm Fedora

Build or review the Fedora RPM spec with GTK4/libadwaita and systemd macros.

## Source of Truth

- `packaging/rpm/jimdroid-fedora.spec`
- `Makefile`

## When to Use

Use when packaging for Fedora Linux.

## Procedure

1. Run `make pkg-rpm-fedora`.

## Verification

Check Fedora RPM artifact and `jimdroid-gtk` inclusion.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
