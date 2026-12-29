---
name: jimdroid-pkg-arch
description: "Build or review the Arch Linux PKGBUILD for Jimdroid."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Arch

Build or review the Arch Linux PKGBUILD for Jimdroid.

## Source of Truth

- `packaging/arch/PKGBUILD`
- `Makefile`

## When to Use

Use on Arch, Manjaro, CachyOS, or EndeavourOS.

## Procedure

1. Run `make pkg-arch` or inspect `packaging/arch/PKGBUILD`.

## Verification

Run `bash -n packaging/arch/PKGBUILD` or `makepkg`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
