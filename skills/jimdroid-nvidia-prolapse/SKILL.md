---
name: jimdroid-nvidia-prolapse
description: "Configure and check nvidia-prolapse mode on NVIDIA hosts."
license: "GPL-2.0-or-later"
metadata:
  category: "Graphics & NVIDIA"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Nvidia Prolapse

Configure and check nvidia-prolapse mode on NVIDIA hosts.

## Source of Truth

- `include/jimdroid/nvidia_support.hpp`
- `docs/NVIDIA-Support.md`

## When to Use

Use on systems with proprietary NVIDIA drivers.

## Procedure

1. Run `./build/jimdroid nvidia --mode nvidia-prolapse`.

## Verification

Check JSON diagnostics for render node and modeset status.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
