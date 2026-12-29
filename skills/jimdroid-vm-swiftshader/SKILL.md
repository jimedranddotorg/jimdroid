---
name: jimdroid-vm-swiftshader
description: "Configure automatic SwiftShader software rendering inside VMs."
license: "GPL-2.0-or-later"
metadata:
  category: "Graphics & NVIDIA"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Vm Swiftshader

Configure automatic SwiftShader software rendering inside VMs.

## Source of Truth

- `docs/Virtual-Machines.md`
- `include/jimdroid/host_probe.hpp`

## When to Use

Use inside QEMU, VirtualBox, or headless CI runners.

## Procedure

1. Run `./build/jimdroid probe --json`.

## Verification

Confirm software fallback activates cleanly.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
