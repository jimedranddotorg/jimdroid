---
name: jimdroid-pkg-deb
description: "Build or review Debian/Ubuntu .deb packaging metadata."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Deb

Build or review Debian/Ubuntu .deb packaging metadata.

## Source of Truth

- `packaging/debian/control`
- `packaging/debian/rules`

## When to Use

Use on Debian, Ubuntu, Mint, or Pop!_OS.

## Procedure

1. Run `make pkg-deb` (requires `dpkg-dev` and `debhelper`).

## Verification

Verify generated `.deb` package contents with `dpkg -c`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
