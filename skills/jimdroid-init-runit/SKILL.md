---
name: jimdroid-init-runit
description: "Install and manage the runit service directory for jimdroidd."
license: "GPL-2.0-or-later"
metadata:
  category: "Init Systems"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Init Runit

Install and manage the runit service directory for jimdroidd.

## Source of Truth

- `packaging/runit/run`

## When to Use

Use on Void Linux or Artix runit hosts.

## Procedure

1. Place `packaging/runit/run` under `/etc/sv/jimdroidd/run`.
2. Link into `/var/service/`.

## Verification

Check `sv status jimdroidd`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
