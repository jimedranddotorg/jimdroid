---
name: jimdroid-pkg-alpine
description: "Prepare or maintain the Alpine Linux APKBUILD recipe."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Alpine

Prepare or maintain the Alpine Linux APKBUILD recipe.

## Source of Truth

- `packaging/alpine/APKBUILD`
- `Makefile`

## When to Use

Use when packaging Jimdroid for Alpine Linux (musl/OpenRC).

## Procedure

1. Run `abuild -r` inside `packaging/alpine/`.

## Verification

Verify `bash -n packaging/alpine/APKBUILD`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
