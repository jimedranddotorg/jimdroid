---
name: jimdroid-make-dist
description: "Create a clean rolling source tarball excluding gitignored references."
license: "GPL-2.0-or-later"
metadata:
  category: "Build & Testing"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Make Dist

Create a clean rolling source tarball excluding gitignored references.

## Source of Truth

- `Makefile`
- `.gitignore`

## When to Use

Use when preparing release tarballs or RPM builds.

## Procedure

1. Run `make dist`.

## Verification

Verify `dist/jimdroid-<version>.tar.gz` exists.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
