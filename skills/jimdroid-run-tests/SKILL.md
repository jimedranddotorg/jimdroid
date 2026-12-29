---
name: jimdroid-run-tests
description: "Execute the full Jimdroid CTest suite cleanly."
license: "GPL-2.0-or-later"
metadata:
  category: "Build & Testing"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Run Tests

Execute the full Jimdroid CTest suite cleanly.

## Source of Truth

- `tests/test_jimdroid.cpp`
- `CMakeLists.txt`

## When to Use

Use before every commit or PR.

## Procedure

1. Run `make test` or `ctest --test-dir build --output-on-failure`.

## Verification

Confirm 100% pass rate.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
