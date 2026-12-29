---
name: jimdroid-init-openrc
description: "Install and manage the OpenRC service script for jimdroidd."
license: "GPL-2.0-or-later"
metadata:
  category: "Init Systems"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Init Openrc

Install and manage the OpenRC service script for jimdroidd.

## Source of Truth

- `packaging/openrc/jimdroidd`

## When to Use

Use on Alpine, Gentoo, or Artix OpenRC hosts.

## Procedure

1. Copy to `/etc/init.d/jimdroidd`.
2. Enable with `rc-update add jimdroidd default`.

## Verification

Check `rc-service jimdroidd status`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
