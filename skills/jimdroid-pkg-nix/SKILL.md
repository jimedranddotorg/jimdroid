---
name: jimdroid-pkg-nix
description: "Build or review Nix flake and derivation packaging for Jimdroid."
license: "GPL-2.0-or-later"
metadata:
  category: "Packaging"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pkg Nix

Build or review Nix flake and derivation packaging for Jimdroid.

## Source of Truth

- `packaging/nix/flake.nix`
- `packaging/nix/default.nix`

## When to Use

Use on NixOS or hosts using Nix flakes.

## Procedure

1. Run `make pkg-nix` (`nix build ./packaging/nix`).

## Verification

Verify `./result/bin/jimdroid` runs.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
