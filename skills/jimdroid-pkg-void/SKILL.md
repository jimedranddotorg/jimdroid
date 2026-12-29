---
name: jimdroid-pkg-void
description: "Prepare or maintain the Void Linux xbps-src template."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Void

Prepare or maintain the Void Linux xbps-src template.

## Source of Truth

- `packaging/void/template`
- `Makefile`

## When to Use

Use when packaging Jimdroid for Void Linux.

## Procedure

1. Copy `packaging/void/template` to `void-packages/srcpkgs/jimdroid/template`.
2. Run `./xbps-src pkg jimdroid`.

## Verification

Verify `bash -n packaging/void/template`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
