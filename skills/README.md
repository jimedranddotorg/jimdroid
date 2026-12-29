# Jimdroid Skills (`skills.sh`)

This directory contains **112** dedicated AgentSkills formatted for [skills.sh](https://skills.sh) (`skills/<name>/SKILL.md`).

## Install

```bash
npx skills add jimedranddotorg/jimdroid
```

## ADB & IDE (3)

| Skill | Description |
|-------|-------------|
| [jimdroid-adb-bridge](jimdroid-adb-bridge/SKILL.md) | Configure localhost-only ADB bridges (5505 container / 5005 compat) for IDEs and ADEs. |
| [jimdroid-adb-ide-attach](jimdroid-adb-ide-attach/SKILL.md) | Attach Android Studio, VS Code, or ADE agents to Jimdroid ADB ports. |
| [jimdroid-adb-registrar](jimdroid-adb-registrar/SKILL.md) | Register and track per-instance ADB ports without port collisions. |

## Audio & Input (4)

| Skill | Description |
|-------|-------------|
| [jimdroid-audio-protocol](jimdroid-audio-protocol/SKILL.md) | Work on PipeWire/PulseAudio guest-to-host audio protocol framing. |
| [jimdroid-device-protocol](jimdroid-device-protocol/SKILL.md) | Validate sensor/vibrator/device protocol packets safely. |
| [jimdroid-gamepad-input](jimdroid-gamepad-input/SKILL.md) | Map Linux evdev gamepads into Android input events. |
| [jimdroid-hardware-bridges](jimdroid-hardware-bridges/SKILL.md) | Inspect Camera, Wi-Fi, Bluetooth, Mic, GPS, and Sensor host bridges. |

## Binder & Minder (8)

| Skill | Description |
|-------|-------------|
| [jimdroid-binder-allocator](jimdroid-binder-allocator/SKILL.md) | Manage binder/Minder mmap buffer allocations safely. |
| [jimdroid-binder-client](jimdroid-binder-client/SKILL.md) | Send live Minder/Binder transactions including PING checks. |
| [jimdroid-binder-detect](jimdroid-binder-detect/SKILL.md) | Probe Minder, binderfs, and legacy /dev/binder devices in priority order. |
| [jimdroid-binder-parcel](jimdroid-binder-parcel/SKILL.md) | Read, write, and bounds-check Binder/Minder transaction parcels. |
| [jimdroid-binder-server](jimdroid-binder-server/SKILL.md) | Maintain the poll()-based Binder/Minder server looper. |
| [jimdroid-host-dispatcher](jimdroid-host-dispatcher/SKILL.md) | Route incoming Android HAL requests to host service handlers. |
| [jimdroid-host-services](jimdroid-host-services/SKILL.md) | Inspect Waydroid/lapis-compatible host Binder service registrations. |
| [jimdroid-service-manager](jimdroid-service-manager/SKILL.md) | Interact with checkService, getService, addService, and listServices. |

## Build & Testing (9)

| Skill | Description |
|-------|-------------|
| [jimdroid-build-all-guis](jimdroid-build-all-guis/SKILL.md) | Build headless tools plus both GTK4 and Qt6 desktop GUIs. |
| [jimdroid-build-asan](jimdroid-build-asan/SKILL.md) | Compile and test Jimdroid under AddressSanitizer and UndefinedBehaviorSanitizer. |
| [jimdroid-build-debug](jimdroid-build-debug/SKILL.md) | Compile Jimdroid with Debug symbols for GDB/LLDB debugging. |
| [jimdroid-build-gtk](jimdroid-build-gtk/SKILL.md) | Build the native GTK4/libadwaita GNOME frontend (jimdroid-gtk). |
| [jimdroid-build-headless](jimdroid-build-headless/SKILL.md) | Build Jimdroid daemon, CLI, TUI, and WebUI without GTK4 or Qt6. |
| [jimdroid-build-qt](jimdroid-build-qt/SKILL.md) | Build the native Qt6 Widgets KDE frontend (jimdroid-gui). |
| [jimdroid-make-dist](jimdroid-make-dist/SKILL.md) | Create a clean rolling source tarball excluding gitignored references. |
| [jimdroid-make-install](jimdroid-make-install/SKILL.md) | Install Jimdroid binaries, init units, and D-Bus policies with PREFIX/DESTDIR. |
| [jimdroid-run-tests](jimdroid-run-tests/SKILL.md) | Execute the full Jimdroid CTest suite cleanly. |

## CLI Workflows (3)

| Skill | Description |
|-------|-------------|
| [jimdroid-cli-container](jimdroid-cli-container/SKILL.md) | Use Waydroid-compatible container verbs (start, stop, freeze, unfreeze, status). |
| [jimdroid-cli-instance](jimdroid-cli-instance/SKILL.md) | Create, list, inspect, and remove Jimdroid instances from the CLI. |
| [jimdroid-cli-session](jimdroid-cli-session/SKILL.md) | Use Waydroid-compatible session, prop, and show-full-ui aliases. |

## Compat Backend (6)

| Skill | Description |
|-------|-------------|
| [jimdroid-apk-inspector](jimdroid-apk-inspector/SKILL.md) | Inspect APK ZIP entries, DEX presence, and native ABI compatibility. |
| [jimdroid-bionic-runtime](jimdroid-bionic-runtime/SKILL.md) | Test live dlopen/dlsym redirection for Bionic runtime shims. |
| [jimdroid-bionic-shim](jimdroid-bionic-shim/SKILL.md) | Inspect the 31-symbol Bionic-to-glibc/host compatibility shim table. |
| [jimdroid-compat-prefix](jimdroid-compat-prefix/SKILL.md) | Initialize isolated per-app compat sandbox prefixes. |
| [jimdroid-compat-runner](jimdroid-compat-runner/SKILL.md) | Plan and diagnose compat-mode APK execution workflows. |
| [jimdroid-elf-scanner](jimdroid-elf-scanner/SKILL.md) | Scan ELF32/ELF64 binaries for architecture, libc, and DT_NEEDED entries. |

## Configuration (2)

| Skill | Description |
|-------|-------------|
| [jimdroid-config-core](jimdroid-config-core/SKILL.md) | Load, validate, and edit Jimdroid instance configuration files. |
| [jimdroid-props-gen](jimdroid-props-gen/SKILL.md) | Generate Android system/vendor properties for an instance. |

## Daemon & IPC (5)

| Skill | Description |
|-------|-------------|
| [jimdroid-control-server](jimdroid-control-server/SKILL.md) | Work on the AF_UNIX daemon control socket with SO_PEERCRED auth. |
| [jimdroid-init-services](jimdroid-init-services/SKILL.md) | Generate service units for systemd, OpenRC, runit, s6, and dinit. |
| [jimdroid-proc-helpers](jimdroid-proc-helpers/SKILL.md) | Inspect safe subprocess spawning and output capture helpers. |
| [jimdroid-rate-limiter](jimdroid-rate-limiter/SKILL.md) | Configure control socket request rate limiting (60 req/s cap). |
| [jimdroid-seccomp-filter](jimdroid-seccomp-filter/SKILL.md) | Review container seccomp profiles and syscall safety rules. |

## Desktop Integration (5)

| Skill | Description |
|-------|-------------|
| [jimdroid-clipboard-bridge](jimdroid-clipboard-bridge/SKILL.md) | Bridge clipboard text between Linux Wayland/X11 and Android. |
| [jimdroid-dbus-compat](jimdroid-dbus-compat/SKILL.md) | Generate Waydroid-compatible D-Bus and Polkit policy files. |
| [jimdroid-desktop-entry](jimdroid-desktop-entry/SKILL.md) | Generate FreeDesktop .desktop launchers for Android apps. |
| [jimdroid-notification-bridge](jimdroid-notification-bridge/SKILL.md) | Forward notifications to Linux desktop via D-Bus. |
| [jimdroid-sleep-inhibitor](jimdroid-sleep-inhibitor/SKILL.md) | Prevent host suspend while active Android sessions are running. |

## Diagnostics (4)

| Skill | Description |
|-------|-------------|
| [jimdroid-cli-bugreport](jimdroid-cli-bugreport/SKILL.md) | Generate a concise diagnostic bundle for Jimdroid issue reports. |
| [jimdroid-doctor](jimdroid-doctor/SKILL.md) | Run full host readiness diagnostics across kernel, GPU, Docker, and binder. |
| [jimdroid-host-probe](jimdroid-host-probe/SKILL.md) | Probe init system, GPU/NVIDIA/VM status, cameras, WLAN, and audio. |
| [jimdroid-upgrader](jimdroid-upgrader/SKILL.md) | Generate offline or Waydroid-to-Jimdroid upgrade plans. |

## Documentation (8)

| Skill | Description |
|-------|-------------|
| [jimdroid-doc-apps](jimdroid-doc-apps/SKILL.md) | Maintain app management, APK, and snapshot documentation. |
| [jimdroid-doc-custom-images](jimdroid-doc-custom-images/SKILL.md) | Maintain custom image and UAS bundle docs. |
| [jimdroid-doc-install](jimdroid-doc-install/SKILL.md) | Maintain the Installation & Quickstart guide. |
| [jimdroid-doc-networking](jimdroid-doc-networking/SKILL.md) | Maintain networking, bridge, DNS/DHCP, and firewall docs. |
| [jimdroid-doc-properties](jimdroid-doc-properties/SKILL.md) | Maintain the Android and Jimdroid properties reference. |
| [jimdroid-doc-rolling-release](jimdroid-doc-rolling-release/SKILL.md) | Enforce rolling release tags (yymmdd-<6hash>) and LMP policy. |
| [jimdroid-doc-troubleshooting](jimdroid-doc-troubleshooting/SKILL.md) | Maintain the troubleshooting guide for GPUs, BTRFS, AppArmor, and logs. |
| [jimdroid-pages-workflow](jimdroid-pages-workflow/SKILL.md) | Maintain the GitHub Pages Jekyll deployment workflow. |

## Form Factors (3)

| Skill | Description |
|-------|-------------|
| [jimdroid-form-factor-pc](jimdroid-form-factor-pc/SKILL.md) | Configure Jimdroid desktop PC mode (default 1280x720, freeform multi-window). |
| [jimdroid-form-factor-wear](jimdroid-form-factor-wear/SKILL.md) | Configure Jimdroid Wear mode (default 600x600 square display). |
| [jimdroid-form-factor-xr](jimdroid-form-factor-xr/SKILL.md) | Configure Jimdroid XR mode (default 1280x720 16:9 display). |

## Frontends (3)

| Skill | Description |
|-------|-------------|
| [jimdroid-tui-usage](jimdroid-tui-usage/SKILL.md) | Operate the zero-dependency ANSI/termios TUI dashboard. |
| [jimdroid-web-server](jimdroid-web-server/SKILL.md) | Maintain the embedded Cockpit-style WebUI (SUSE and SUSE Mono themes). |
| [jimdroid-webui-suse](jimdroid-webui-suse/SKILL.md) | Work on the embedded Cockpit-style WebUI with SUSE and SUSE Mono themes. |

## Graphics & NVIDIA (8)

| Skill | Description |
|-------|-------------|
| [jimdroid-frame-timing](jimdroid-frame-timing/SKILL.md) | Tune frame pacing and high-refresh vsync snap windows. |
| [jimdroid-hwc-layer](jimdroid-hwc-layer/SKILL.md) | Maintain TID:<task># multi-window layer naming rules for HWC. |
| [jimdroid-nvidia-glibc-shim](jimdroid-nvidia-glibc-shim/SKILL.md) | Configure glibc-shim mode for NVIDIA driver branch >= 550. |
| [jimdroid-nvidia-prolapse](jimdroid-nvidia-prolapse/SKILL.md) | Configure and check nvidia-prolapse mode on NVIDIA hosts. |
| [jimdroid-nvidia-support](jimdroid-nvidia-support/SKILL.md) | Configure nvidia-prolapse, glibc-shim, venus, and software fallback. |
| [jimdroid-nvidia-venus](jimdroid-nvidia-venus/SKILL.md) | Configure Venus (Virtio Vulkan over virglrenderer) mode. |
| [jimdroid-vm-swiftshader](jimdroid-vm-swiftshader/SKILL.md) | Configure automatic SwiftShader software rendering inside VMs. |
| [jimdroid-window-policy](jimdroid-window-policy/SKILL.md) | Configure freeform multi-window policies and form-factor bounds. |

## Images & Storage (8)

| Skill | Description |
|-------|-------------|
| [jimdroid-compat-ndk-houdini](jimdroid-compat-ndk-houdini/SKILL.md) | Configure libndk or libhoudini ARM translation on x86_64 hosts. |
| [jimdroid-extras-manager](jimdroid-extras-manager/SKILL.md) | Configure libndk and libhoudini ARM translation extras. |
| [jimdroid-image-manifest](jimdroid-image-manifest/SKILL.md) | Parse, validate, and serialize unified jimdroid-image.toml manifests. |
| [jimdroid-image-provider](jimdroid-image-provider/SKILL.md) | Query verified OTA image providers (waydroid, lapis, droidloom, jimdroid). |
| [jimdroid-image-store](jimdroid-image-store/SKILL.md) | Verify FIPS 180-4 SHA-256 checksums for local system/vendor images. |
| [jimdroid-ota-downloader](jimdroid-ota-downloader/SKILL.md) | Handle safe OTA channel metadata and image download planning. |
| [jimdroid-rootfs-mount](jimdroid-rootfs-mount/SKILL.md) | Preview OverlayFS and loop-mount layouts for system/vendor images. |
| [jimdroid-snapshot-manager](jimdroid-snapshot-manager/SKILL.md) | Create, list, restore, remove, and clone OverlayFS snapshots. |

## Init Systems (5)

| Skill | Description |
|-------|-------------|
| [jimdroid-init-dinit](jimdroid-init-dinit/SKILL.md) | Install and manage the dinit service file for jimdroidd. |
| [jimdroid-init-openrc](jimdroid-init-openrc/SKILL.md) | Install and manage the OpenRC service script for jimdroidd. |
| [jimdroid-init-runit](jimdroid-init-runit/SKILL.md) | Install and manage the runit service directory for jimdroidd. |
| [jimdroid-init-s6](jimdroid-init-s6/SKILL.md) | Install and manage the s6 service script for jimdroidd. |
| [jimdroid-init-systemd](jimdroid-init-systemd/SKILL.md) | Install and manage the systemd unit for jimdroidd. |

## Networking (8)

| Skill | Description |
|-------|-------------|
| [jimdroid-dhcp-server](jimdroid-dhcp-server/SKILL.md) | Debug the built-in RFC 2131/2132 DHCPv4 server bound to jimdroid0. |
| [jimdroid-dns-server](jimdroid-dns-server/SKILL.md) | Debug the built-in RFC 1035 DNS responder using SO_BINDTODEVICE. |
| [jimdroid-docker-coexist](jimdroid-docker-coexist/SKILL.md) | Generate idempotent nftables/iptables rules so Docker and LXC coexist. |
| [jimdroid-docker-iptables](jimdroid-docker-iptables/SKILL.md) | Generate idempotent iptables/DOCKER-USER coexistence rules. |
| [jimdroid-docker-nftables](jimdroid-docker-nftables/SKILL.md) | Generate and review nftables rules for Docker and LXC coexistence. |
| [jimdroid-net-manager](jimdroid-net-manager/SKILL.md) | Plan jimdroid0 bridge creation, IPv4 subnetting, and teardown. |
| [jimdroid-net-proto](jimdroid-net-proto/SKILL.md) | Parse and construct RFC 1035 DNS and RFC 2131/2132 DHCPv4 packets. |
| [jimdroid-wifi-bridge](jimdroid-wifi-bridge/SKILL.md) | Plan WLAN PHY borrowing or mac80211_hwsim namespace handoff. |

## Packaging (10)

| Skill | Description |
|-------|-------------|
| [jimdroid-pkg-alpine](jimdroid-pkg-alpine/SKILL.md) | Prepare or maintain the Alpine Linux APKBUILD recipe. |
| [jimdroid-pkg-arch](jimdroid-pkg-arch/SKILL.md) | Build or review the Arch Linux PKGBUILD for Jimdroid. |
| [jimdroid-pkg-deb](jimdroid-pkg-deb/SKILL.md) | Build or review Debian/Ubuntu .deb packaging metadata. |
| [jimdroid-pkg-gentoo](jimdroid-pkg-gentoo/SKILL.md) | Prepare or maintain the Gentoo live ebuild (jimdroid-9999.ebuild). |
| [jimdroid-pkg-nix](jimdroid-pkg-nix/SKILL.md) | Build or review Nix flake and derivation packaging for Jimdroid. |
| [jimdroid-pkg-rpm-fedora](jimdroid-pkg-rpm-fedora/SKILL.md) | Build or review the Fedora RPM spec with GTK4/libadwaita and systemd macros. |
| [jimdroid-pkg-rpm-opensuse](jimdroid-pkg-rpm-opensuse/SKILL.md) | Build or review the openSUSE RPM spec with Qt6 and service_add macros. |
| [jimdroid-pkg-rpm-universal](jimdroid-pkg-rpm-universal/SKILL.md) | Build or review the universal RPM spec for Jimdroid. |
| [jimdroid-pkg-run](jimdroid-pkg-run/SKILL.md) | Build and test the self-extracting generic Linux .run installer. |
| [jimdroid-pkg-void](jimdroid-pkg-void/SKILL.md) | Prepare or maintain the Void Linux xbps-src template. |

## Quality & Policy (3)

| Skill | Description |
|-------|-------------|
| [jimdroid-lmp-review](jimdroid-lmp-review/SKILL.md) | Apply Little Meat Proxy (LMP) and zero-slop review checks to Jimdroid changes. |
| [jims-rolling-release](jims-rolling-release/SKILL.md) | Adopt Jim's Rolling Release Policy (yymmdd-<6commitcode> UTC date + short Git hash) for any software project, build system, CI pipeline, or package recipe. |
| [little-meat-proxy](little-meat-proxy/SKILL.md) | Apply the Little Meat Proxy (LMP) policy globally to any software project — inspired by nomeatproxy.com, keeping LLM assistance and human critical thinking working together honestly. |

## Runtime Backends (7)

| Skill | Description |
|-------|-------------|
| [jimdroid-backend-registry](jimdroid-backend-registry/SKILL.md) | Register or query LXC, systemd-nspawn, and compat runtime backends. |
| [jimdroid-boot-coordinator](jimdroid-boot-coordinator/SKILL.md) | Generate and debug coordinated container boot plans. |
| [jimdroid-cpu-placement](jimdroid-cpu-placement/SKILL.md) | Tune CPU affinity and placement policies for Android containers. |
| [jimdroid-nested-container](jimdroid-nested-container/SKILL.md) | Check readiness to run Jimdroid inside Docker, Podman, or LXC. |
| [jimdroid-nested-setup](jimdroid-nested-setup/SKILL.md) | Run Jimdroid inside Docker, Podman, or LXC with host binder/Minder passthrough. |
| [jimdroid-runtime-backend](jimdroid-runtime-backend/SKILL.md) | Implement or extend the abstract RuntimeBackend C++ interface. |
| [jimdroid-session-manager](jimdroid-session-manager/SKILL.md) | Manage per-user Android session lifecycle and Waydroid aliases. |
