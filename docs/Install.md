# Installation & Quickstart

This guide walks you through building Jimdroid from source, checking your system, and starting the daemon and frontends.

## Requirements

Jimdroid keeps mandatory dependencies deliberately small:

- **Core build (`jimdroid`, `jimdroidd`, `jimdroid-tui`):** C++20 compiler (GCC or Clang), CMake >= 3.20, POSIX threads.
- **Optional (auto-detected):**
  - `libdbus-1` — enables live D-Bus checks, `logind` sleep inhibitor, and desktop notifications.
  - Minder UAPI headers at `/home/jimedrand/Git/minder/include` (override with `-DJIMDROID_MINDER_INCLUDE_DIR=...`) — enables live `/dev/minder` ioctl support.
- **Optional desktop GUIs:**
  - GTK4 + libadwaita (`-DJIMDROID_ENABLE_GTK=ON`) for GNOME (`jimdroid-gtk`).
  - Qt6 Widgets (`-DJIMDROID_ENABLE_QT=ON`) for KDE (`jimdroid-gui`).
- **Runtime tools (used when needed):** `lxc-start`/`lxc-stop`/`lxc-info`, `systemd-nspawn` (systemd hosts only), `adb`, `curl`, `wl-clipboard` or `xclip`.

> **Packaging note:** We ship native distribution packaging recipes (Arch, Debian/Ubuntu, Fedora/openSUSE/universal RPM, Nix, Alpine, Void Linux, Gentoo) and a self-extracting `.run` installer for generic Linux under [packaging/](../packaging/README.md). We do **not** adopt Flatpak or AppImage for the daemon.

## Build from Source

### Using the Makefile (Quickest)

```bash
git clone https://github.com/jimedranddotorg/jimdroid.git
cd jimdroid
make help
make headless          # daemon, CLI, TUI, and WebUI
make gui               # adds GTK4/libadwaita + Qt6 GUIs
make test              # runs ctest unit tests
make install PREFIX=/usr DESTDIR=/tmp/stage
```

For native packages or the generic Linux installer:

```bash
make pkg-run           # builds self-extracting .run installer
make pkg-rpm           # universal RPM (also: pkg-rpm-fedora, pkg-rpm-opensuse)
make pkg-deb           # Debian/Ubuntu .deb
make pkg-arch          # Arch Linux PKGBUILD
make pkg-nix           # Nix flake
```

### Using CMake Directly

#### Headless / Minimal Build (No GUI Toolkits)

```bash
git clone https://github.com/jimedranddotorg/jimdroid.git
cd jimdroid
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

#### Full Build (with GTK4/libadwaita and Qt6 GUIs)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DJIMDROID_ENABLE_GTK=ON -DJIMDROID_ENABLE_QT=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

You should see `100% tests passed` from `jimdroid_unit_tests`.

## First-Time Checkup

Before creating containers, ask Jimdroid what it sees on your machine:

```bash
./build/jimdroid version
./build/jimdroid doctor
./build/jimdroid probe
./build/jimdroid nested-check
./build/jimdroid nvidia
```

- `doctor` prints `[ok]`, `[warn]`, or `[fail]` for binder/Minder, LXC, `systemd-nspawn`, Docker, firewall tools, cgroup v2, GPU, display, audio, camera, WLAN, and ADB—along with a plain hint whenever something needs attention.
- `probe` shows your kernel, init system, VM detection, GPU render nodes, cameras, WLAN interfaces, Bluetooth adapters, Wayland/X11, and PipeWire/PulseAudio sockets.

## Starting the Daemon & WebUI

For local testing without touching `/run`:

```bash
./build/jimdroidd --socket /tmp/jimdroid.sock --web-port 7780
```

Open `http://127.0.0.1:7780` in your browser to use the Cockpit-inspired console. You can switch between the **SUSE** (pine green) and **SUSE Mono** (monochrome) themes in the top bar—your choice is saved automatically in `localStorage`.

You can talk to the running daemon over its Unix socket too:

```bash
./build/jimdroid ctl /tmp/jimdroid.sock ping
./build/jimdroid ctl /tmp/jimdroid.sock status
./build/jimdroid ctl /tmp/jimdroid.sock services.list
```

## Starting the TUI or Desktop GUIs

```bash
# Terminal UI (press 1..6 to switch pages, q to quit)
./build/jimdroid-tui

# Non-interactive snapshot of a specific page (handy for scripts)
./build/jimdroid-tui --snapshot --page 2

# GNOME (GTK4 / libadwaita)
./build/jimdroid-gtk

# KDE (Qt6 Widgets)
./build/jimdroid-gui
```

## Setting Up Init Services (systemd & non-systemd)

Not on systemd? No problem. Jimdroid generates ready-to-use service definitions for **systemd**, **OpenRC**, **runit**, **s6**, and **dinit**:

```bash
./build/jimdroid gen-init-services packaging
```

On non-systemd init systems, `systemd-nspawn` is automatically disabled and Jimdroid sticks to **LXC** (and `compat` mode).

## Next Steps

- Create your first instance with [App Management & Snapshots](App-Management.md).
- If Docker is already running on this host, check [Docker & LXC Coexistence](Docker-Coexistence.md).
- Running an NVIDIA card? Read [NVIDIA Support](NVIDIA-Support.md).
