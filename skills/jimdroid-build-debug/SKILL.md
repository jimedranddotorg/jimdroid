---
name: jimdroid-build-debug
description: "Compile Jimdroid with Debug symbols for GDB/LLDB debugging."
license: "GPL-2.0-or-later"
metadata:
  category: "Build & Testing"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Build Debug

Compile Jimdroid with Debug symbols for GDB/LLDB debugging.

## Source of Truth

- `Makefile`

## When to Use

Use when stepping through daemon or CLI code.

## Procedure

1. Run `make debug`.

## Verification

Confirm `build/jimdroid` contains debug info.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
