---
name: jimdroid-adb-ide-attach
description: "Attach Android Studio, VS Code, or ADE agents to Jimdroid ADB ports."
license: "GPL-2.0-or-later"
metadata:
  category: "ADB & IDE"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Adb Ide Attach

Attach Android Studio, VS Code, or ADE agents to Jimdroid ADB ports.

## Source of Truth

- `docs/ADB-and-IDE.md`
- `include/jimdroid/adb_bridge.hpp`

## When to Use

Use when debugging Android apps from host IDEs.

## Procedure

1. Connect to `127.0.0.1:5505` (container) or `127.0.0.1:5005` (compat).

## Verification

Run `adb devices`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
