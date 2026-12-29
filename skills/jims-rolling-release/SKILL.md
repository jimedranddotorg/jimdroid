---
name: jims-rolling-release
description: "Adopt Jim's Rolling Release Policy (yymmdd-<6commitcode> UTC date + short Git hash) for any software project, build system, CI pipeline, or package recipe."
license: "GPL-2.0-or-later"
metadata:
  category: "Quality & Policy"
  repo: "jimedranddotorg/jimdroid"
---

# Jim's Rolling Release Policy

A simple, predictable rolling release versioning scheme for **any** software project that ships continuously instead of maintaining fake semantic major/minor bumps.

## Version Format

Use the UTC build date plus the 6-character short Git commit hash:

```text
yymmdd-<6commitcode>
```

Examples:
- General software / libraries / apps: `261229-943662`
- Multi-tier or multi-target projects (like UAS): `<tier>-yymmdd-<6commitcode>`, e.g. `api34-261229-8f8e68`
- Outside a Git checkout: fall back to `nogit0` (e.g. `261229-nogit0`)

For package managers that disallow hyphens in `Version` (such as RPM `Version:` or Arch `pkgver`), convert `-` to `.`: `261229.943662`.

## Source of Truth

- `docs/Rolling-Release.md`
- `CMakeLists.txt`
- `Makefile`
- `AGENTS.md`

## When to Use

Use when setting up versioning, release tags, build metadata, CI artifacts, or distro package recipes for any project following Jim's Rolling Release Policy.

## Procedure

1. **Generate the version automatically from Git and UTC date** — never hardcode version numbers by hand:
   - **Shell / CI:**
     ```bash
     VERSION="$(date -u +%y%m%d)-$(git rev-parse --short=6 HEAD 2>/dev/null || echo nogit0)"
     ```
   - **CMake:**
     ```cmake
     string(TIMESTAMP APP_BUILD_DATE "%y%m%d" UTC)
     execute_process(
         COMMAND git rev-parse --short=6 HEAD
         WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
         OUTPUT_VARIABLE APP_GIT_HASH
         OUTPUT_STRIP_TRAILING_WHITESPACE
         ERROR_QUIET
     )
     if(NOT APP_GIT_HASH)
         set(APP_GIT_HASH "nogit0")
     endif()
     set(APP_VERSION "${APP_BUILD_DATE}-${APP_GIT_HASH}")
     ```
   - **Makefile:**
     ```makefile
     BUILD_DATE := $(shell date -u +%y%m%d)
     GIT_HASH   := $(shell git rev-parse --short=6 HEAD 2>/dev/null || echo nogit0)
     VERSION    ?= $(BUILD_DATE)-$(GIT_HASH)
     ```
2. **Keep multi-step builds pinned:** When a build runs in separate steps across midnight UTC, save `VERSION=...` into a state file (such as `build.state`) and reuse it on resume.
3. **Tag releases consistently:** Use the exact `yymmdd-<6commitcode>` tag (or `<tier>-yymmdd-<6commitcode>` when publishing per-tier artifacts).
4. **Pair with Little Meat Proxy (LMP) honesty:** Every tagged rolling build should compile cleanly, pass its test suite, and state clearly what works now versus what is still pending.
5. **Convert safely for packaging:** Map `-` → `.` for RPM/Arch/Void/Alpine/Gentoo `Version`/`pkgver`, while keeping the original `tar_ver` for source archive filenames.

## Verification

1. Confirm the generated version matches `^[0-9]{6}-[0-9a-f]{6}$` (or `nogit0` when outside Git, or `^<tier>-[0-9]{6}-[0-9a-f]{6}$` for tiered builds).
2. Confirm `--version` / manifest output matches the exact Git commit you built from.

## Notes

- Use **UTC** (`date -u`), not local timezone, so contributors worldwide get the same version string for a commit.
- Never silently bump versions without a real commit or invent fake `1.0.0` labels for rolling snapshots.
