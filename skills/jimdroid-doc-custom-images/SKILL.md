---
name: jimdroid-doc-custom-images
description: "Maintain custom image and UAS bundle docs."
license: "GPL-2.0-or-later"
metadata:
  category: "Documentation"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Doc Custom Images

Maintain custom image and UAS bundle docs.

## Source of Truth

- `docs/Custom-Images.md`
- `include/jimdroid/image_manifest.hpp`

## When to Use

Use when updating `jimdroid-image.toml` or OTA provider status.

## Procedure

1. Update `docs/Custom-Images.md` honestly.

## Verification

Verify `jimdroid providers` matches doc table.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
