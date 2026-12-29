# Jimdroid Wiki

Welcome to the **Jimdroid** documentation hub. Whether you just want to run Android apps on your Linux desktop without an emulator, or you're hacking on containers, Binder/Minder, NVIDIA drivers, and custom Android images, these guides should get you moving quickly.

Jimdroid is licensed under **GPL-2.0-or-later** and uses rolling release versioning (`yymmdd-<6commitcode>`).

## Getting Started & Daily Use

- [Installation & Quickstart](Install.md) — build from source, pick your frontend, and run your first host check.
- [App Management & Snapshots](App-Management.md) — inspect, install, and remove APKs, plus OverlayFS snapshots and cloning.
- [Properties Reference](Properties.md) — every Waydroid, graphics, debug, and Jimdroid property you can tune.
- [ADB Bridges for IDE / ADE](ADB-and-IDE.md) — how default ports `5505` and `5005` work for Android Studio, VS Code, and agentic ADE tools.
- [Custom Images & UAS Bundles](Custom-Images.md) — image providers, verified OTA status, and the `jimdroid-image.toml` manifest format.

## Graphics, Networking & Environments

- [NVIDIA Support (waydroid-nvidia)](NVIDIA-Support.md) — `nvidia-prolapse`, `glibc-shim`, `venus`, software fallback, and high-refresh tuning.
- [Virtual Machines & Software Rendering](Virtual-Machines.md) — automatic SwiftShader fallback and 3D acceleration in QEMU/crosvm.
- [Networking & Firewall](Networking.md) — `jimdroid0`, built-in DNS/DHCP, `nftables`, `iptables`, `firewalld`, `UFW`, and Wi-Fi vs Ethernet.
- [Docker & LXC Coexistence](Docker-Coexistence.md) — keeping Docker and Android containers running happily side by side.
- [Running Inside Containers (Nested)](Nested-Containers.md) — using Jimdroid inside Docker, Podman, or LXC when the host passes binder/Minder through.

## Debugging & Project Policies

- [Troubleshooting & Known Issues](Troubleshooting.md) — dual GPUs, BTRFS/`systemd-homed` ACLs, AppArmor, high-refresh stalls, and collecting bug reports.
- [Rolling Release Policy](Rolling-Release.md) — version tags and our Little Meat Proxy (LMP) quality standard.
- [Packaging Recipes](../packaging/README.md) — native RPM (universal/Fedora/openSUSE), DEB, Arch, Nix, Void, Alpine, Gentoo, and `.run` installer.
- [AgentSkills (`skills.sh`)](../skills/README.md) — 112 dedicated Jimdroid skills, including `jims-rolling-release` and `little-meat-proxy`.

## Picking a Frontend

You can use whichever interface fits your setup:

- **CLI (`jimdroid`):** Best for scripting, SSH sessions, and Waydroid-compatible commands (`session`, `prop`, `show-full-ui`, `container`).
- **TUI (`jimdroid-tui`):** Zero-dependency terminal dashboard using plain ANSI/`termios` (no `ncurses` required).
- **GNOME GUI (`jimdroid-gtk`):** Native GTK4 / libadwaita app built when `-DJIMDROID_ENABLE_GTK=ON`.
- **KDE GUI (`jimdroid-gui`):** Native Qt6 Widgets app built when `-DJIMDROID_ENABLE_QT=ON`.
- **WebUI:** Embedded Cockpit-inspired console served straight out of `jimdroidd` with **SUSE** and **SUSE Mono** themes.

Spot something confusing or outdated? Let us know or open a PR—clear docs help everyone!
