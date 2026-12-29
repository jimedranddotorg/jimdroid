---
name: jimdroid-doc-properties
description: "Maintain the Android and Jimdroid properties reference."
license: "GPL-2.0-or-later"
metadata:
  category: "Documentation"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Doc Properties

Maintain the Android and Jimdroid properties reference.

## Source of Truth

- `docs/Properties.md`
- `src/config/props_gen.cpp`

## When to Use

Use when adding or renaming properties.

## Procedure

1. Update `docs/Properties.md` to match `props_gen.cpp`.

## Verification

Verify exact property names.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
