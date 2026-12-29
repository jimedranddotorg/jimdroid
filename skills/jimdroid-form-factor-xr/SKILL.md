---
name: jimdroid-form-factor-xr
description: "Configure Jimdroid XR mode (default 1280x720 16:9 display)."
license: "GPL-2.0-or-later"
metadata:
  category: "Form Factors"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Form Factor Xr

Configure Jimdroid XR mode (default 1280x720 16:9 display).

## Source of Truth

- `include/jimdroid/config.hpp`

## When to Use

Use when testing XR/spatial apps.

## Procedure

1. Create instance with `--form-factor xr`.

## Verification

Verify 1280x720 defaults in props.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
