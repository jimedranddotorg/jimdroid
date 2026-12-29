---
name: jimdroid-doc-rolling-release
description: "Enforce rolling release tags (yymmdd-<6hash>) and LMP policy."
license: "GPL-2.0-or-later"
metadata:
  category: "Documentation"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Doc Rolling Release

Enforce rolling release tags (yymmdd-<6hash>) and LMP policy.

## Source of Truth

- `docs/Rolling-Release.md`
- `AGENTS.md`

## When to Use

Use when cutting releases or reviewing PRs.

## Procedure

1. Verify version string comes from CMake/Makefile Git hash.

## Verification

Check `git log -n 1 --oneline`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
