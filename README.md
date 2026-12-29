# Jimdroid

Jimdroid is a **GPL-2.0-or-later** C++20/23 Android runtime for GNU/Linux combining:
- **LXC** container backend (with Docker coexistence patches across firewall, cgroup v2, bridge/masquerading, and DNS)
- **systemd-nspawn** container backend (systemd hosts only)
- **compat** runtime backend (clean-room ATL/Winedroid-inspired compatibility layer for glibc and bionic-c userlands)
- **Multi-container** support with per-container Binder/Minder allocation
- **Dedicated default ADB bridge** (`5505` container / `5005` compat) for IDE and agentic ADE workflows
- **Embedded HTTP/WebSocket WebUI** with WebRTC streaming
- **Native desktop frontends** (GTK4/libadwaita, Qt6/QML, plus TUI and CLI)

## Versioning

Rolling release format: `yymmdd-<6commitcode>`.

## Legal Notice

Jimdroid is built for consumers and developers who want an open alternative to Android's AVD. We do not condone subsystem farming for illegal use and provide no legal warranty. Users are responsible for complying with applicable laws.

## License

GPL-2.0-or-later.
