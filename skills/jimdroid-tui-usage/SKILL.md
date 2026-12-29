---
name: jimdroid-tui-usage
description: "Operate the zero-dependency ANSI/termios TUI dashboard."
license: "GPL-2.0-or-later"
metadata:
  category: "Frontends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Tui Usage

Operate the zero-dependency ANSI/termios TUI dashboard.

## Source of Truth

- `src/gui/tui/main.cpp`

## When to Use

Use over SSH or headless terminals without ncurses.

## Procedure

1. Build with `make headless`.
2. Run `./build/jimdroid-tui`.

## Verification

Confirm interactive navigation works cleanly.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
