---
name: jimdroid-init-dinit
description: "Install and manage the dinit service file for jimdroidd."
license: "GPL-2.0-or-later"
metadata:
  category: "Init Systems"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Init Dinit

Install and manage the dinit service file for jimdroidd.

## Source of Truth

- `packaging/dinit/jimdroidd`

## When to Use

Use on Chimera Linux or Artix dinit hosts.

## Procedure

1. Copy `packaging/dinit/jimdroidd` to `/etc/dinit.d/jimdroidd`.

## Verification

Check `dinitctl status jimdroidd`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
