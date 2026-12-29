---
name: jimdroid-pages-workflow
description: "Maintain the GitHub Pages Jekyll deployment workflow."
license: "GPL-2.0-or-later"
metadata:
  category: "Documentation"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Pages Workflow

Maintain the GitHub Pages Jekyll deployment workflow.

## Source of Truth

- `.github/workflows/pages.yml`

## When to Use

Use when adding new top-level docs or changing Pages config.

## Procedure

1. Update `.github/workflows/pages.yml`.

## Verification

Check workflow run status with `gh run list`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
