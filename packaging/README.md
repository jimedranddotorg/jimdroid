# Jimdroid Packaging

Jimdroid prioritizes **native Linux distro packages** and a **self-extracting `.run` installer** for generic Linux. Flatpak and AppImage are intentionally not adopted for daemon/container software.

## Quick Targets (via root `Makefile`)

| Target | Format | Recipe |
|--------|--------|--------|
| `make pkg-rpm` | Universal RPM | [rpm/jimdroid.spec](rpm/jimdroid.spec) |
| `make pkg-rpm-fedora` | Fedora RPM (GTK4/libadwaita + systemd) | [rpm/jimdroid-fedora.spec](rpm/jimdroid-fedora.spec) |
| `make pkg-rpm-opensuse` | openSUSE RPM (Qt6 + `service_add` macros) | [rpm/jimdroid-opensuse.spec](rpm/jimdroid-opensuse.spec) |
| `make pkg-deb` | Debian / Ubuntu `.deb` | [debian/control](debian/control), [debian/rules](debian/rules) |
| `make pkg-arch` | Arch Linux (`makepkg`) | [arch/PKGBUILD](arch/PKGBUILD) |
| `make pkg-nix` | Nix flake (`nix build`) | [nix/flake.nix](nix/flake.nix), [nix/default.nix](nix/default.nix) |
| `make pkg-void` | Void Linux (`xbps-src`) | [void/template](void/template) |
| `make pkg-alpine` | Alpine Linux (`abuild`) | [alpine/APKBUILD](alpine/APKBUILD) |
| `make pkg-gentoo` | Gentoo (`emerge`) | [gentoo/jimdroid-9999.ebuild](gentoo/jimdroid-9999.ebuild) |
| `make pkg-run` | Generic Linux `.run` installer | [installer/build-run.sh](installer/build-run.sh) |

Init service templates live under `systemd/`, `openrc/`, `runit/`, `s6/`, and `dinit/`. D-Bus and Polkit policy files live under `dbus/`.

## Testing the `.run` Installer Locally

```bash
make build
make pkg-run
./dist/jimdroid-*.run --verify
./dist/jimdroid-*.run --prefix /tmp/jimdroid-test
./dist/jimdroid-*.run --prefix /tmp/jimdroid-test --uninstall
```
