# Jimdroid Public Plan

- **Milestone 1:** C++20 `jimdroidd` + `jimdroid` CLI, `RuntimeBackend` interface, Binder/Minder detection, `lxc` backend with Docker coexistence patches, default ADB bridge (`5505`/`5005`), and parallel `compat` MVP skeleton.
- **Milestone 2:** Multi-container management, `systemd-nspawn` backend (systemd-only), built-in `nftables` + DHCP + DNS, and all 4 image providers (`waydroid`, `lapis`, `droidloom`, `jimdroid`/`uas`, `local-custom`).
- **Milestone 3:** Full hardware bridges (Camera, Wi-Fi, Bluetooth, Mic, GPS, Sensors, USB/Gamepad), embedded WebUI + WebRTC, GTK4/Qt6 desktop frontends, multi-init packaging (`systemd`, `OpenRC`, `runit`, `s6`, `dinit`), and `.run` installer.
- **Docs:** GitHub Wiki + GitHub Pages site for end users and developers.
