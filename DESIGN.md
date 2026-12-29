# DESIGN.md — Jimdroid WebUI

The embedded WebUI lives directly inside `jimdroidd` (`src/web/web_server.cpp`). It serves plain HTML, CSS, and vanilla JavaScript over HTTP with **zero external CDN links, zero Node.js runtime, and zero build step**. That keeps the console lightweight, offline-safe, and easy to inspect.

## Layout: Cockpit-Inspired Console

The interface borrows the calm, operational layout of Cockpit:

- **Top bar:** Brand mark, running rolling-release version pill (`yymmdd-<6commitcode>`), theme selector (**SUSE** / **SUSE Mono**), and a global **Refresh** button.
- **Persistent left sidebar:** Grouped navigation so users can jump straight to a task without scrolling through a wall of cards.
  - *System:* **Overview**, **Instances**
  - *Platform:* **Hardware Bridges**, **Networking & Docker**, **Host & Nested**
  - *Images:* **Image Providers**
- **Responsive fallback:** Below `760px` width, the sidebar collapses into a horizontal scrollable tab bar so phones and narrow split-panes stay usable.

## Themes

Both themes are controlled via `data-theme` on `<html>` and remembered in `localStorage` under `jimdroid-theme`:

| Token | SUSE (default) | SUSE Mono |
|-------|----------------|-----------|
| `--bg` | `#0f1b19` | `#0d0d0d` |
| `--sidebar` | `#0c322c` | `#050505` |
| `--sidebar-active` | `#164b42` | `#222222` |
| `--topbar` | `#122421` | `#111111` |
| `--card` | `#152926` | `#161616` |
| `--line` | `#23453f` | `#2f2f2f` |
| `--acc` | `#30ba78` | `#f2f2f2` |
| `--warn` | `#fe7c3f` | `#b8b8b8` |
| `--err` | `#e05a5a` | `#ffffff` |

- **SUSE** is the default for everyday desktop use—deep pine green with high-contrast text and a clear green accent.
- **SUSE Mono** strips all chroma for monochrome terminals, high-contrast accessibility preferences, or people who just prefer clean black-and-white.

## Security & Robustness

- Every response includes `X-Content-Type-Options: nosniff`, `X-Frame-Options: DENY`, and `Cache-Control: no-store`.
- All dynamic values from `/api/*` are rendered via `textContent` (never raw HTML injection).
- `POST /api/instances/create` validates instance IDs (no path traversal) and checks provider names against `ImageProviders`.
- The server binds to `127.0.0.1:7780` by default.

## API Endpoints

| Method | Path | Purpose |
|--------|------|---------|
| `GET` | `/` | Serves the Cockpit console HTML |
| `GET` | `/api/status` | Version, binder/Minder status, Docker detection, ADB defaults |
| `GET` | `/api/doctor` | Full readiness check summary and hints |
| `GET` | `/api/bridges` | Hardware bridge availability (camera, Wi-Fi, BT, mic, GPS, sensors, etc.) |
| `GET` | `/api/nested` | Nested container detection and binder/capability check |
| `GET` | `/api/nvidia` | NVIDIA GPU, driver branch, modeset, and active mode |
| `GET` | `/api/probe` | Raw host hardware probe JSON |
| `GET` | `/api/providers` | Unified image provider registry and verified OTA status |
| `GET` | `/api/instances` | List configured instances |
| `GET` | `/api/docker/rules` | Docker detection, subnet conflict flag, and `nftables` ruleset |
| `POST` | `/api/instances/create` | Create an instance (`?id=...&backend=...&form_factor=...&provider=...`) |
| `POST` | `/api/instances/remove` | Remove an instance (`?id=...`) |

## What Comes Next for the WebUI

- Adding WebRTC video/audio streaming inside an interactive instance viewer.
- Exposing live container start/stop/freeze actions once root-level container boot is verified end-to-end.
- Adding a dedicated **NVIDIA** panel view alongside **Host & Nested** using the existing `/api/nvidia` endpoint.
