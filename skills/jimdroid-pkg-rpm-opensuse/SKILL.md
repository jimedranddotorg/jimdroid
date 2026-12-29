---
name: jimdroid-pkg-rpm-opensuse
description: "Build or review the openSUSE RPM spec with Qt6 and service_add macros."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Rpm Opensuse

Build or review the openSUSE RPM spec with Qt6 and service_add macros.

## Source of Truth

- `packaging/rpm/jimdroid-opensuse.spec`
- `Makefile`

## When to Use

Use when packaging for openSUSE Tumbleweed/Leap.

## Procedure

1. Run `make pkg-rpm-opensuse`.

## Verification

Check openSUSE RPM artifact and `jimdroid-gui` inclusion.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
