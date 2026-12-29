---
name: jimdroid-elf-scanner
description: "Scan ELF32/ELF64 binaries for architecture, libc, and DT_NEEDED entries."
license: "GPL-2.0-or-later"
metadata:
  category: "Compat Backend"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Elf Scanner

Scan ELF32/ELF64 binaries for architecture, libc, and DT_NEEDED entries.

## Source of Truth

- `include/jimdroid/elf_scanner.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `elf_scanner.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/elf_scanner.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid elf-scan /bin/sh`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
