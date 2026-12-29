---
name: jimdroid-pkg-rpm-universal
description: "Build or review the universal RPM spec for Jimdroid."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Rpm Universal

Build or review the universal RPM spec for Jimdroid.

## Source of Truth

- `packaging/rpm/jimdroid.spec`
- `Makefile`

## When to Use

Use on RPM-based Linux distributions.

## Procedure

1. Run `make pkg-rpm` (requires `rpm-build`).

## Verification

Check RPMS output directory.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
