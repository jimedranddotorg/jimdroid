---
name: jimdroid-audio-protocol
description: "Work on PipeWire/PulseAudio guest-to-host audio protocol framing."
license: "GPL-2.0-or-later"
metadata:
  category: "Audio & Input"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Audio Protocol

Work on PipeWire/PulseAudio guest-to-host audio protocol framing.

## Source of Truth

- `include/jimdroid/audio_protocol.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `audio_protocol.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/audio_protocol.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``ctest --test-dir build --output-on-failure`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
