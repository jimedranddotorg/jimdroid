---
name: jimdroid-form-factor-pc
description: "Configure Jimdroid desktop PC mode (default 1280x720, freeform multi-window)."
license: "GPL-2.0-or-later"
metadata:
  category: "Form Factors"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Form Factor Pc

Configure Jimdroid desktop PC mode (default 1280x720, freeform multi-window).

## Source of Truth

- `include/jimdroid/config.hpp`
- `docs/Properties.md`

## When to Use

Use for desktop-style Android app usage.

## Procedure

1. Create instance with `--form-factor pc`.

## Verification

Check generated props with `instance props`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
