# DESIGN.md — Jimdroid WebUI

The embedded WebUI runs inside `jimdroidd` over HTTP/WebSocket and streams Android sessions via WebRTC.

## Core Views
1. **Instances:** List, create, start/stop/freeze, and inspect container (`lxc`/`nspawn`) and `compat` instances.
2. **Stream Viewer:** Low-latency WebRTC canvas with keyboard, mouse/touch, clipboard, and drag-and-drop.
3. **Hardware & Bridges:** Toggle Camera (V4L2/PipeWire), Wi-Fi vs Ethernet, Microphone, GPS mock coordinates, and sensor sliders.
4. **ADB & Developer Tools:** Show active `5505` (container) / `5005` (compat) ADB endpoints and logs.
