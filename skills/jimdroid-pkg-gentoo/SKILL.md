---
name: jimdroid-pkg-gentoo
description: "Prepare or maintain the Gentoo live ebuild (jimdroid-9999.ebuild)."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Gentoo

Prepare or maintain the Gentoo live ebuild (jimdroid-9999.ebuild).

## Source of Truth

- `packaging/gentoo/jimdroid-9999.ebuild`
- `Makefile`

## When to Use

Use on Gentoo Linux overlays.

## Procedure

1. Copy to `app-emulation/jimdroid/` in your local overlay.
2. Run `emerge app-emulation/jimdroid`.

## Verification

Verify `IUSE` flags (`gtk`, `qt`, `test`).

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
