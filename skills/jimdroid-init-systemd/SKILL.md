---
name: jimdroid-init-systemd
description: "Install and manage the systemd unit for jimdroidd."
license: "GPL-2.0-or-later"
metadata:
  category: "Init Systems"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Init Systemd

Install and manage the systemd unit for jimdroidd.

## Source of Truth

- `packaging/systemd/jimdroidd.service`

## When to Use

Use on systemd-based distros.

## Procedure

1. Copy or install `jimdroidd.service`.
2. Enable with `systemctl enable --now jimdroidd`.

## Verification

Check `systemctl status jimdroidd`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
