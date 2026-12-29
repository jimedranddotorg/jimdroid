---
name: jimdroid-make-install
description: "Install Jimdroid binaries, init units, and D-Bus policies with PREFIX/DESTDIR."
license: "GPL-2.0-or-later"
metadata:
  category: "Build & Testing"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Make Install

Install Jimdroid binaries, init units, and D-Bus policies with PREFIX/DESTDIR.

## Source of Truth

- `Makefile`

## When to Use

Use for local installs or distro package staging.

## Procedure

1. Run `make install PREFIX=/usr DESTDIR=/tmp/stage`.

## Verification

Inspect staged files and test `make uninstall`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
