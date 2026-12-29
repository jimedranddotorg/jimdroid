---
name: jimdroid-nested-setup
description: "Run Jimdroid inside Docker, Podman, or LXC with host binder/Minder passthrough."
license: "GPL-2.0-or-later"
metadata:
  category: "Runtime Backends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Nested Setup

Run Jimdroid inside Docker, Podman, or LXC with host binder/Minder passthrough.

## Source of Truth

- `docs/Nested-Containers.md`
- `include/jimdroid/nested_container.hpp`

## When to Use

Use for CI labs or containerized development environments.

## Procedure

1. Pass `/dev/minder` or `/dev/binderfs` into the outer container.
2. Run `./build/jimdroid nested-check --json`.

## Verification

Verify binder/Minder availability inside the nested container.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
