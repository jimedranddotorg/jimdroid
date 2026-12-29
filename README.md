# Jimdroid

Jimdroid is a clean-room Android container runtime that runs on GNU/Linux. It started from a simple frustration: running Android on Linux shouldn't force you to choose between a proprietary cloud product, a heavy AVD virtual machine, or a container setup that breaks Docker the moment you start it. Also, it's Jim's solution to run Android subsystems on GNU/Linux.

Under the hood, Jimdroid pulls together ideas from Waydroid, lapis, droidloom, waydroid-nvidia, waydroid-helper, Waydroid-Remote-Web, Android Translation Layer, and WineDroid into one CMake codebase licensed under **GPL-2.0-or-later**.

## What It Gives You

- **Three runtime backends behind one CLI and daemon:**
  - `lxc` — container runtime linked to LXC tools, built with Docker coexistence rules across firewall, cgroup v2, bridge/MTU, and DNS port 53.
  - `nspawn` — `systemd-nspawn` backend for systemd hosts (automatically hidden/disabled on OpenRC, runit, s6, and dinit).
  - `compat` — a parallel compatibility layer direction (inspired by ATL and WineDroid) with a 31/31 Bionic-to-host runtime shim table, APK ZIP/DEX/ABI inspector, ELF32/ELF64 scanner, and per-app sandbox layout.
- **Minder and kernel binder support:** Automatically probes **Minder** (`/dev/minder`), then kernel **binderfs** (`/dev/binderfs/binder-control`), then legacy `/dev/binder*`, using real protocol version ioctls.
- **Multiple containers & snapshots:** Per-instance configs, persistent IPv4 leases on `jimdroid0` (`192.168.240.0/24`), OverlayFS snapshot/rollback/clone, and form-factor presets (`pc`, `phone`, `tablet`, `tv`, `automotive`, `wear` at `600x600`, `xr` at `1280x720`).
- **Default ADB bridges for developers:** Localhost-only ADB on port `5505` (containers) and `5005` (compat), auto-incrementing for extra instances so your IDE or agentic ADE can attach without extra port juggling.
- **NVIDIA support (`waydroid-nvidia` reimplementation):** Detects `/proc/driver/nvidia/version`, `nvidia-drm.modeset=1`, and PCI vendor `0x10de` render nodes; supports `nvidia-prolapse`, `glibc-shim` (branch `>= 550`), `venus`, and automatic `software` (SwiftShader) fallback, plus high-refresh SurfaceFlinger vsync snap tuning.
- **Built-in DNS & DHCP:** Zero-`dnsmasq` UDP responders bound directly to `jimdroid0` with `SO_BINDTODEVICE`.
- **Frontends for every setup:**
  - **CLI:** `jimdroid` (includes Waydroid-compatible `session`, `prop`, and `show-full-ui` aliases)
  - **TUI:** `jimdroid-tui` (zero-dependency ANSI/`termios`)
  - **GNOME GUI:** `jimdroid-gtk` (native GTK4 / libadwaita)
  - **KDE GUI:** `jimdroid-gui` (native Qt6 Widgets)
  - **WebUI:** Embedded Cockpit-style console inside `jimdroidd` with **SUSE** and **SUSE Mono** themes

## Quick Start

```bash
git clone https://github.com/jimedranddotorg/jimdroid.git
cd jimdroid
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

To also build the native desktop apps (when GTK4/libadwaita or Qt6 dev packages are installed):

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DJIMDROID_ENABLE_GTK=ON -DJIMDROID_ENABLE_QT=ON
cmake --build build -j
```

Then check what your host supports:

```bash
./build/jimdroid doctor
./build/jimdroid probe
./build/jimdroid nested-check
./build/jimdroid nvidia
```

## Makefile & Packaging

Prefer `make` over typing CMake flags? A root [Makefile](Makefile) wraps builds, tests, installs, and native distro packaging (no Flatpak or AppImage):

```bash
make help
make headless          # daemon, CLI, TUI, WebUI
make gui               # adds GTK4/libadwaita + Qt6 GUIs
make test              # runs ctest
make install           # respects PREFIX=/usr and DESTDIR
make pkg-run           # builds self-extracting .run installer
```

Packaging recipes live under [packaging/](packaging/README.md): **RPM** (universal, Fedora, openSUSE), **DEB** (Debian/Ubuntu), **Arch** (`PKGBUILD`), **Nix** (`flake.nix`), **Void** (`xbps-src`), **Alpine** (`APKBUILD`), **Gentoo** (`.ebuild`), and the self-extracting **`.run`** installer.

## AgentSkills (`skills.sh`) & Companion Repo

Jimdroid ships **112 dedicated AgentSkills** under [skills/](skills/README.md) (including reusable [jims-rolling-release](skills/jims-rolling-release/SKILL.md) and [little-meat-proxy](skills/little-meat-proxy/SKILL.md)):

```bash
npx skills add jimedranddotorg/jimdroid
npx skills add jimedranddotorg/uas
```

For full walkthroughs, see [docs/Home.md](docs/Home.md), [docs/Install.md](docs/Install.md), the [GitHub Wiki](https://github.com/jimedranddotorg/jimdroid/wiki), and companion repo [jimedranddotorg/uas](https://github.com/jimedranddotorg/uas).

## Current Status (Honest Snapshot)

All core libraries, CLI commands, unit tests (`345 checks` passing with `-Wall -Wextra -Wpedantic`, ASan, and UBSan), TUI, Qt6 GUI, GTK4/libadwaita GUI, and the embedded Cockpit WebUI build and run today. Full live booting of a downloaded `system.img`/`vendor.img` to a desktop Android window and full AOSP-framework APK execution inside `compat` mode are still active work in progress.

## Versioning

Jimdroid uses a rolling release format:

`yymmdd-<6commitcode>` (for example, `261229-583500`)

CMake reads the current UTC date and short Git hash automatically during configuration. See [docs/Rolling-Release.md](docs/Rolling-Release.md).

## Contributing & LLM Policy

Contributions are welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md) and [AGENTS.md](AGENTS.md) before sending a pull request. We allow LLM-assisted commits as long as a human actually reviews, understands, and tests them—no broken stubs or AI slop.

## Legal Notice

Jimdroid is made for consumers and developers who want an open, local alternative to Android's AVD emulator. We do **not** condone subsystem farming or any illegal use, and we provide no legal warranty. If you break the law with this software, that responsibility is yours alone.

## License

GNU General Public License v2.0 or later (**GPL-2.0-or-later**). See [LICENSE](LICENSE).
