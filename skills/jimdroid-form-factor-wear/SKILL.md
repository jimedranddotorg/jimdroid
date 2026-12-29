---
name: jimdroid-form-factor-wear
description: "Configure Jimdroid Wear mode (default 600x600 square display)."
license: "GPL-2.0-or-later"
metadata:
  category: "Form Factors"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Form Factor Wear

Configure Jimdroid Wear mode (default 600x600 square display).

## Source of Truth

- `include/jimdroid/config.hpp`

## When to Use

Use when testing Wear OS / smartwatch layouts.

## Procedure

1. Create instance with `--form-factor wear`.

## Verification

Verify 600x600 defaults in props.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
