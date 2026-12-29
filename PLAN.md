# Jimdroid Public Roadmap & Plan

This document tracks what is already working in Jimdroid, what is still being wired up, and how the project fits together with **Universal Android Subsystem (`jimedranddotorg/uas`)**.

## Core Goals

1. **Unify container and compatibility workflows** under one C++20/23 daemon (`jimdroidd`) and CLI (`jimdroid`): `lxc`, `systemd-nspawn` (systemd hosts only), and `compat` (ATL/WineDroid-inspired).
2. **Coexist cleanly with Docker** instead of breaking firewalls, cgroup v2 hierarchies, bridges, or port 53.
3. **Support both Minder and Linux binder/binderfs** automatically, including running inside nested containers when the host passes the device through.
4. **Ship honest developer defaults**, starting with localhost ADB on `5505` (containers) and `5005` (compat).
5. **Run on real desktop GPUs**, including NVIDIA via our clean-room `waydroid-nvidia` reimplementation, with automatic software fallback on VMs or unsupported cards.
6. **Support non-systemd distributions** (OpenRC, runit, s6, dinit) through generated service definitions and native packaging (no Flatpak/AppImage for the daemon).

## Milestones

### Milestone 1 — Core Foundations (Done)
- [x] C++20 CMake workspace (`-Wall -Wextra -Wpedantic`), GPL-2.0-or-later license, rolling-release versioning (`yymmdd-<6commitcode>`).
- [x] Binder/Minder detection, live `/dev/minder` protocol-version ioctl (`proto=8`), `BinderParcel`, `BinderClient`, `ServiceManagerClient`, `HostServices`, `HostServiceDispatcher`, and `BinderServer` looper.
- [x] `ConfigStore`, persistent IPv4 lease allocator (`NetManager`), `jimdroid0` bridge plan, and `PropsGenerator`.
- [x] Zero-`dnsmasq` DNS/DHCPv4 codec (`NetProto`), live UDP `DnsServer` (`SO_BINDTODEVICE`), and `DhcpServer`.
- [x] Docker + LXC coexistence checks (`nftables`, idempotent `iptables`/`DOCKER-USER`, teardown, CIDR overlap, MTU, port 53, LXC snippet).
- [x] `NestedContainer` readiness check (Docker/Podman/LXC).
- [x] Image providers (`waydroid`, `lapis`, `droidloom`, `jimdroid`, `local-custom`), pure-C++ FIPS 180-4 SHA-256, `jimdroid-image.toml` codec, OTA JSON parser + `curl` downloader, `RootfsMount` plans, `ExtrasManager` (`libndk`/`libhoudini`), and `SnapshotManager`.
- [x] Droidloom ports: `CpuPlacement`, `WindowPolicy`, `DeviceProtocol`, `FrameTiming`, `AudioProtocol`, `GamepadInput`, and `HwcLayerParser`.
- [x] `compat` foundations: `CompatPrefix`, `CompatRunner`, `ApkInspector`, `ElfScanner`, `BionicShim`, and `BionicRuntime` (31/31 symbols + live `dlopen`/`dlsym` redirect).
- [x] `DbusCompat`, `SleepInhibitor`, `NotificationBridge`, `ClipboardBridge`, `SeccompFilter` cBPF + simulator, `Doctor`, `HostProbe`, `HardwareBridges`, `Upgrader`, `ControlServer` (`SO_PEERCRED` + `RateLimiter`), and `InitServices` (5 init systems).
- [x] `NvidiaSupport` (`nvidia-prolapse`, `glibc-shim`, `venus`, `software`, high-refresh snap window).
- [x] `345/345` unit and live-host checks passing, including ASan + LSan + UBSan clean runs.

### Milestone 2 — Frontends & Documentation (Done for v1)
- [x] Cockpit-inspired embedded WebUI with **SUSE** and **SUSE Mono** themes and live instance CRUD.
- [x] Zero-dependency ANSI/`termios` TUI (`jimdroid-tui`).
- [x] Native GNOME GUI (`jimdroid-gtk`, GTK4 / libadwaita).
- [x] Native KDE GUI (`jimdroid-gui`, Qt6 Widgets).
- [x] Initial Wiki/docs pages under `docs/`, plus GitHub Pages (`.github/workflows/pages.yml`) and live GitHub Wiki.
- [x] Root `Makefile` and native packaging recipes under `packaging/` (universal/Fedora/openSUSE RPM, DEB, Arch `PKGBUILD`, Nix flake, Void `xbps-src`, Alpine `APKBUILD`, Gentoo `.ebuild`, and self-extracting `.run` installer).
- [x] 112 dedicated AgentSkills for `skills.sh` under `skills/` (including reusable `jims-rolling-release` and `little-meat-proxy`).

### Milestone 3 — End-to-End Runtime Bring-Up (Next)
- [ ] Live root test booting a real LineageOS/Waydroid `system.img` + `vendor.img` via `lxc-start` and `systemd-nspawn` to `sys.boot_completed=1`.
- [ ] Live `servicemanager` registration loop publishing host services over `/dev/minder` to a booted container.
- [ ] Wayland `wl_proxy` window presenter matching `TID:<task>#...` layers for per-app desktop windows.
- [ ] Full `compat` APK execution with ART/`dex2oat` and SDL3/EGL windowing.
- [ ] WebRTC low-latency streaming embedded in the Cockpit WebUI.

## Companion Project: UAS (`jimedranddotorg/uas`)

UAS lives in its own repository (`https://github.com/jimedranddotorg/uas`, [Docs](https://jimedranddotorg.github.io/uas/), [Wiki](https://github.com/jimedranddotorg/uas/wiki)) and prepares universal Android images from **API 20 (Android 4.4 KitKat)** through **API 37 (Android 17, `lineage-24.0`)** with `vanilla-foss` (F-Droid + Privileged Extension by default), `microg`, and `gapps-ready` flavors across `pc`, `phone`, `tablet`, `tv`, `automotive`, `wear` (`600x600`), and `xr` (`1280x720`). It includes a low-storage one-by-one build mode, `mke2fs`/`e2fsck` ext4 (+ optional `--sparse`) `system.img`/`vendor.img` output, `waydroid-atv` VINTF/TV/Automotive references, and 112 matching `skills.sh` skills.
