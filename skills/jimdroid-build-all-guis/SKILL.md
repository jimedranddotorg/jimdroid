---
name: jimdroid-build-all-guis
description: "Build headless tools plus both GTK4 and Qt6 desktop GUIs."
license: "GPL-2.0-or-later"
metadata:
  category: "Build & Testing"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Build All Guis

Build headless tools plus both GTK4 and Qt6 desktop GUIs.

## Source of Truth

- `Makefile`
- `CMakeLists.txt`

## When to Use

Use when verifying every frontend together.

## Procedure

1. Run `make gui`.

## Verification

Run `make test` and check all 5 binaries under `build/`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
