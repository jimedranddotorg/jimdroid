---
name: jimdroid-webui-suse
description: "Work on the embedded Cockpit-style WebUI with SUSE and SUSE Mono themes."
license: "GPL-2.0-or-later"
metadata:
  category: "Frontends"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Webui Suse

Work on the embedded Cockpit-style WebUI with SUSE and SUSE Mono themes.

## Source of Truth

- `src/web/web_server.cpp`
- `include/jimdroid/web_server.hpp`

## When to Use

Use when modifying WebUI pages, themes, or `/api/*` endpoints.

## Procedure

1. Inspect `src/web/web_server.cpp`.
2. Keep themes readable in both SUSE (`#0c322c`/`#30ba78`) and SUSE Mono variants.

## Verification

Query `/api/status` on running `jimdroidd`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
