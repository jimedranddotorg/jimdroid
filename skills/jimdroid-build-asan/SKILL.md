---
name: jimdroid-build-asan
description: "Compile and test Jimdroid under AddressSanitizer and UndefinedBehaviorSanitizer."
license: "GPL-2.0-or-later"
metadata:
  category: "Build & Testing"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Build Asan

Compile and test Jimdroid under AddressSanitizer and UndefinedBehaviorSanitizer.

## Source of Truth

- `Makefile`
- `AGENTS.md`

## When to Use

Use after touching parsers, sockets, IPC, or memory logic.

## Procedure

1. Run `make asan`.

## Verification

Confirm all unit tests pass with zero ASan/UBSan reports.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
