---
name: jimdroid-nvidia-glibc-shim
description: "Configure glibc-shim mode for NVIDIA driver branch >= 550."
license: "GPL-2.0-or-later"
metadata:
  category: "Graphics & NVIDIA"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Nvidia Glibc Shim

Configure glibc-shim mode for NVIDIA driver branch >= 550.

## Source of Truth

- `include/jimdroid/nvidia_support.hpp`
- `docs/NVIDIA-Support.md`

## When to Use

Use when testing native GL via glibc-shim.

## Procedure

1. Run `./build/jimdroid nvidia --mode glibc-shim --native-gl`.

## Verification

Verify branch check passes.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
