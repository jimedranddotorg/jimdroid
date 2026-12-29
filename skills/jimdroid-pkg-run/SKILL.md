---
name: jimdroid-pkg-run
description: "Build and test the self-extracting generic Linux .run installer."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Run

Build and test the self-extracting generic Linux .run installer.

## Source of Truth

- `packaging/installer/build-run.sh`
- `Makefile`

## When to Use

Use for portable installs without Flatpak or AppImage.

## Procedure

1. Run `make build && make pkg-run`.

## Verification

Run `./dist/jimdroid-*.run --verify`, install to a temp `--prefix`, and `--uninstall`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
