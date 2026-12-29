---
name: jimdroid-lmp-review
description: "Apply Little Meat Proxy (LMP) and zero-slop review checks to Jimdroid changes."
license: "GPL-2.0-or-later"
metadata:
  category: "Quality & Policy"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Lmp Review

Apply Little Meat Proxy (LMP) and zero-slop review checks to Jimdroid changes.

## Source of Truth

- `AGENTS.md`
- `CONTRIBUTING.md`

## When to Use

Use before committing LLM-assisted edits.

## Procedure

1. Verify every claim against real files, build output, and tests.
2. Confirm no fake stubs or placeholder bugs were introduced.

## Verification

Run `make build && make test`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
