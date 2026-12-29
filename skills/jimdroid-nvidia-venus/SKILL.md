---
name: jimdroid-nvidia-venus
description: "Configure Venus (Virtio Vulkan over virglrenderer) mode."
license: "GPL-2.0-or-later"
metadata:
  category: "Graphics & NVIDIA"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Nvidia Venus

Configure Venus (Virtio Vulkan over virglrenderer) mode.

## Source of Truth

- `include/jimdroid/nvidia_support.hpp`
- `docs/NVIDIA-Support.md`

## When to Use

Use when targeting Vulkan-over-vtest rendering.

## Procedure

1. Run `./build/jimdroid nvidia --mode venus`.

## Verification

Verify Venus mode status output.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
