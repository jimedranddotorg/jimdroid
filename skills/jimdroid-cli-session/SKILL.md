---
name: jimdroid-cli-session
description: "Use Waydroid-compatible session, prop, and show-full-ui aliases."
license: "GPL-2.0-or-later"
metadata:
  category: "CLI Workflows"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Cli Session

Use Waydroid-compatible session, prop, and show-full-ui aliases.

## Source of Truth

- `src/cli/main.cpp`

## When to Use

Use when running familiar Waydroid commands on Jimdroid.

## Procedure

1. Run `./build/jimdroid prop get ro.sf.lcd_density`.

## Verification

Confirm alias exits cleanly.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
