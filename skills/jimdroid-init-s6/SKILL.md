---
name: jimdroid-init-s6
description: "Install and manage the s6 service script for jimdroidd."
license: "GPL-2.0-or-later"
metadata:
  category: "Init Systems"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Init S6

Install and manage the s6 service script for jimdroidd.

## Source of Truth

- `packaging/s6/run`

## When to Use

Use on s6-supervised Linux hosts.

## Procedure

1. Install `packaging/s6/run` into your s6 service bundle.

## Verification

Check s6 service supervision status.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
