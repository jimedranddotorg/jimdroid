---
name: jimdroid-cli-bugreport
description: "Generate a concise diagnostic bundle for Jimdroid issue reports."
license: "GPL-2.0-or-later"
metadata:
  category: "Diagnostics"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Cli Bugreport

Generate a concise diagnostic bundle for Jimdroid issue reports.

## Source of Truth

- `src/cli/main.cpp`
- `docs/Troubleshooting.md`

## When to Use

Use when filing or triaging bugs.

## Procedure

1. Run `./build/jimdroid bugreport`.

## Verification

Inspect output for host, binder, GPU, and Docker state.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
