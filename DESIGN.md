# DESIGN.md — Jimdroid WebUI

The embedded WebUI runs inside `jimdroidd` over HTTP (zero external CDN or runtime dependencies) using a **Cockpit-inspired** layout (persistent left sidebar + top bar + multi-view console).

## Themes
Switchable in the top bar and persisted in `localStorage`:
- **SUSE (default):** Deep pine sidebar (`#0c322c`), dark pine-slate surfaces (`#0f1b19` / `#152926`), Jungle Green accent (`#30ba78`), warm amber warnings (`#fe7c3f`).
- **SUSE Mono:** High-contrast monochrome (`#050505` sidebar, `#0d0d0d` / `#161616` surfaces, crisp `#f2f2f2` accents, zero chroma).

## Views
1. **Overview:** Metric cards (Binder/Minder, Instance count, Doctor summary, ADB defaults `5505`/`5005`) + raw status & readiness output.
2. **Instances:** Create/remove `lxc`, `nspawn`, and `compat` instances across providers and form factors (`pc`, `phone`, `tablet`, `tv`, `wear` `600x600`, `xr` `1280x720`).
3. **Hardware Bridges:** Camera, Wi-Fi, Bluetooth, Microphone, GPS, Sensors, Clipboard, Notifications, USB/Gamepad.
4. **Networking & Docker:** Live `nftables` ruleset and `DOCKER-USER` coexistence notes.
5. **Host & Nested:** Host hardware probe and nested-container readiness check.
6. **Image Providers:** Unified `waydroid`, `lapis`, `droidloom`, `jimdroid`, and `local-custom` status.
