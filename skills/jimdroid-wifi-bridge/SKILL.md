---
name: jimdroid-wifi-bridge
description: "Plan WLAN PHY borrowing or mac80211_hwsim namespace handoff."
license: "GPL-2.0-or-later"
metadata:
  category: "Networking"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Wifi Bridge

Plan WLAN PHY borrowing or mac80211_hwsim namespace handoff.

## Source of Truth

- `include/jimdroid/wifi_bridge.hpp`
- `CMakeLists.txt`

## When to Use

Use when inspecting, modifying, debugging, or testing `wifi_bridge.hpp` in Jimdroid.

## Procedure

1. Read `include/jimdroid/wifi_bridge.hpp` and its matching `.cpp` under `src/`.
2. Keep changes minimal, C++20-compliant, and warning-free under `-Wall -Wextra -Wpedantic`.
3. Rebuild and run unit tests (or ASan/UBSan when changing parsers, sockets, or memory handling).

## Verification

Run ``./build/jimdroid wifi-plan 1234 wlan0`` and confirm exit code 0 with zero warnings.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
