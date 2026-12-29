---
name: jimdroid-cli-instance
description: "Create, list, inspect, and remove Jimdroid instances from the CLI."
license: "GPL-2.0-or-later"
metadata:
  category: "CLI Workflows"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Cli Instance

Create, list, inspect, and remove Jimdroid instances from the CLI.

## Source of Truth

- `src/cli/main.cpp`

## When to Use

Use when managing multiple Android containers or compat prefixes.

## Procedure

1. Run `./build/jimdroid instance create <id> --backend lxc --form-factor pc`.
2. Run `./build/jimdroid instance list`.

## Verification

Verify instance config and generated props.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
