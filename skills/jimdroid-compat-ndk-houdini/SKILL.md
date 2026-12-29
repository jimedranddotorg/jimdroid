---
name: jimdroid-compat-ndk-houdini
description: "Configure libndk or libhoudini ARM translation on x86_64 hosts."
license: "GPL-2.0-or-later"
metadata:
  category: "Images & Storage"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Compat Ndk Houdini

Configure libndk or libhoudini ARM translation on x86_64 hosts.

## Source of Truth

- `include/jimdroid/extras_manager.hpp`
- `docs/Custom-Images.md`

## When to Use

Use when running ARM-only APKs on x86_64 Linux.

## Procedure

1. Run `./build/jimdroid extras libndk` or `extras libhoudini`.

## Verification

Confirm generated translation properties.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
