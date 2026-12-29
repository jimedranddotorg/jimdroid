---
name: jimdroid-cli-container
description: "Use Waydroid-compatible container verbs (start, stop, freeze, unfreeze, status)."
license: "GPL-2.0-or-later"
metadata:
  category: "CLI Workflows"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Cli Container

Use Waydroid-compatible container verbs (start, stop, freeze, unfreeze, status).

## Source of Truth

- `src/cli/main.cpp`

## When to Use

Use for scripts migrating from Waydroid CLI.

## Procedure

1. Run `./build/jimdroid container status`.

## Verification

Confirm expected backend output.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
