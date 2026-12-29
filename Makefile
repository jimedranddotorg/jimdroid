# Jimdroid Makefile — simple wrapper around CMake builds, tests, installs, and native distro packaging.
# License: GPL-2.0-or-later

PREFIX       ?= /usr
DESTDIR      ?=
BUILD_DIR    ?= build
DIST_DIR     ?= dist
BUILD_TYPE   ?= Release
JOBS         ?= $(shell nproc 2>/dev/null || echo 2)
ENABLE_GTK   ?= OFF
ENABLE_QT    ?= OFF
ENABLE_WEBUI ?= ON
ENABLE_TESTS ?= ON

BUILD_DATE   := $(shell date -u +%y%m%d)
GIT_HASH     := $(shell git rev-parse --short=6 HEAD 2>/dev/null || echo nogit0)
VERSION      ?= $(BUILD_DATE)-$(GIT_HASH)
ARCH         := $(shell uname -m)

CMAKE_FLAGS  := -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
                -DJIMDROID_ENABLE_GTK=$(ENABLE_GTK) \
                -DJIMDROID_ENABLE_QT=$(ENABLE_QT) \
                -DJIMDROID_ENABLE_WEBUI=$(ENABLE_WEBUI) \
                -DJIMDROID_BUILD_TESTS=$(ENABLE_TESTS)

.DEFAULT_GOAL := help
.PHONY: help configure build headless gtk qt gui debug asan test install uninstall clean dist \
        pkg-rpm pkg-rpm-fedora pkg-rpm-opensuse pkg-deb pkg-arch pkg-nix pkg-void \
        pkg-alpine pkg-gentoo pkg-run pkg-list

help:
	@echo "Jimdroid ($(VERSION)) — build & packaging helper"
	@echo ""
	@echo "Build targets:"
	@echo "  make build             Configure & build ($(BUILD_TYPE), GTK=$(ENABLE_GTK), QT=$(ENABLE_QT))"
	@echo "  make headless          Build daemon, CLI, TUI, and WebUI without desktop GUIs"
	@echo "  make gtk               Build with native GTK4/libadwaita GUI (jimdroid-gtk)"
	@echo "  make qt                Build with native Qt6 Widgets GUI (jimdroid-gui)"
	@echo "  make gui               Build with both GTK4 and Qt6 GUIs"
	@echo "  make debug             Build Debug configuration"
	@echo "  make asan              Build and test with ASan + UBSan"
	@echo "  make test              Run ctest unit tests"
	@echo "  make install           Install binaries & service files (PREFIX=$(PREFIX), DESTDIR)"
	@echo "  make uninstall         Remove installed files"
	@echo "  make clean             Remove $(BUILD_DIR) and $(DIST_DIR)"
	@echo ""
	@echo "Packaging targets (no Flatpak/AppImage):"
	@echo "  make dist              Create source tarball $(DIST_DIR)/jimdroid-$(VERSION).tar.gz"
	@echo "  make pkg-rpm           Build universal RPM (packaging/rpm/jimdroid.spec)"
	@echo "  make pkg-rpm-fedora    Build Fedora RPM (packaging/rpm/jimdroid-fedora.spec)"
	@echo "  make pkg-rpm-opensuse  Build openSUSE RPM (packaging/rpm/jimdroid-opensuse.spec)"
	@echo "  make pkg-deb           Build Debian/Ubuntu .deb package"
	@echo "  make pkg-arch          Build Arch Linux package (packaging/arch/PKGBUILD)"
	@echo "  make pkg-nix           Build Nix flake package (packaging/nix/flake.nix)"
	@echo "  make pkg-void          Show/prepare Void Linux xbps-src template"
	@echo "  make pkg-alpine        Show/prepare Alpine Linux APKBUILD"
	@echo "  make pkg-gentoo        Show/prepare Gentoo ebuild"
	@echo "  make pkg-run           Build self-extracting .run installer (no external tools)"
	@echo "  make pkg-list          List all packaging files under packaging/"

configure:
	cmake -B $(BUILD_DIR) $(CMAKE_FLAGS)

build: configure
	cmake --build $(BUILD_DIR) -j$(JOBS)

headless:
	$(MAKE) build ENABLE_GTK=OFF ENABLE_QT=OFF

gtk:
	$(MAKE) build ENABLE_GTK=ON ENABLE_QT=OFF

qt:
	$(MAKE) build ENABLE_GTK=OFF ENABLE_QT=ON

gui:
	$(MAKE) build ENABLE_GTK=ON ENABLE_QT=ON

debug:
	$(MAKE) build BUILD_TYPE=Debug

asan:
	cmake -B $(BUILD_DIR)-asan -DCMAKE_BUILD_TYPE=Debug \
		-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
		-DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" \
		-DJIMDROID_ENABLE_GTK=OFF -DJIMDROID_ENABLE_QT=OFF -DJIMDROID_BUILD_TESTS=ON
	cmake --build $(BUILD_DIR)-asan -j$(JOBS)
	ctest --test-dir $(BUILD_DIR)-asan --output-on-failure

test:
	ctest --test-dir $(BUILD_DIR) --output-on-failure

install:
	@test -x "$(BUILD_DIR)/jimdroid" || (echo "Error: $(BUILD_DIR)/jimdroid not found. Run 'make build' first." >&2; exit 1)
	install -d "$(DESTDIR)$(PREFIX)/bin"
	install -m 0755 "$(BUILD_DIR)/jimdroid" "$(DESTDIR)$(PREFIX)/bin/jimdroid"
	install -m 0755 "$(BUILD_DIR)/jimdroidd" "$(DESTDIR)$(PREFIX)/bin/jimdroidd"
	install -m 0755 "$(BUILD_DIR)/jimdroid-tui" "$(DESTDIR)$(PREFIX)/bin/jimdroid-tui"
	@if [ -x "$(BUILD_DIR)/jimdroid-gtk" ]; then install -m 0755 "$(BUILD_DIR)/jimdroid-gtk" "$(DESTDIR)$(PREFIX)/bin/jimdroid-gtk"; fi
	@if [ -x "$(BUILD_DIR)/jimdroid-gui" ]; then install -m 0755 "$(BUILD_DIR)/jimdroid-gui" "$(DESTDIR)$(PREFIX)/bin/jimdroid-gui"; fi
	# Service definitions (multiple init systems)
	install -d "$(DESTDIR)$(PREFIX)/lib/systemd/system"
	install -m 0644 packaging/systemd/jimdroidd.service "$(DESTDIR)$(PREFIX)/lib/systemd/system/jimdroidd.service"
	install -d "$(DESTDIR)$(PREFIX)/share/jimdroid/init/openrc" \
	           "$(DESTDIR)$(PREFIX)/share/jimdroid/init/runit" \
	           "$(DESTDIR)$(PREFIX)/share/jimdroid/init/s6" \
	           "$(DESTDIR)$(PREFIX)/share/jimdroid/init/dinit"
	install -m 0755 packaging/openrc/jimdroidd "$(DESTDIR)$(PREFIX)/share/jimdroid/init/openrc/jimdroidd"
	install -m 0755 packaging/runit/run "$(DESTDIR)$(PREFIX)/share/jimdroid/init/runit/run"
	install -m 0755 packaging/s6/run "$(DESTDIR)$(PREFIX)/share/jimdroid/init/s6/run"
	install -m 0644 packaging/dinit/jimdroidd "$(DESTDIR)$(PREFIX)/share/jimdroid/init/dinit/jimdroidd"
	# D-Bus & Polkit compatibility files
	install -d "$(DESTDIR)$(PREFIX)/share/dbus-1/system.d" \
	           "$(DESTDIR)$(PREFIX)/share/dbus-1/system-services" \
	           "$(DESTDIR)$(PREFIX)/share/polkit-1/actions"
	install -m 0644 packaging/dbus/org.jimdroid.Container.conf "$(DESTDIR)$(PREFIX)/share/dbus-1/system.d/org.jimdroid.Container.conf"
	install -m 0644 packaging/dbus/org.jimdroid.Container.service "$(DESTDIR)$(PREFIX)/share/dbus-1/system-services/org.jimdroid.Container.service"
	install -m 0644 packaging/dbus/org.jimdroid.Container.policy "$(DESTDIR)$(PREFIX)/share/polkit-1/actions/org.jimdroid.Container.policy"
	@echo "Installed Jimdroid ($(VERSION)) to $(DESTDIR)$(PREFIX)"

uninstall:
	rm -f "$(DESTDIR)$(PREFIX)/bin/jimdroid" \
	      "$(DESTDIR)$(PREFIX)/bin/jimdroidd" \
	      "$(DESTDIR)$(PREFIX)/bin/jimdroid-tui" \
	      "$(DESTDIR)$(PREFIX)/bin/jimdroid-gtk" \
	      "$(DESTDIR)$(PREFIX)/bin/jimdroid-gui" \
	      "$(DESTDIR)$(PREFIX)/lib/systemd/system/jimdroidd.service" \
	      "$(DESTDIR)$(PREFIX)/share/dbus-1/system.d/org.jimdroid.Container.conf" \
	      "$(DESTDIR)$(PREFIX)/share/dbus-1/system-services/org.jimdroid.Container.service" \
	      "$(DESTDIR)$(PREFIX)/share/polkit-1/actions/org.jimdroid.Container.policy"
	rm -rf "$(DESTDIR)$(PREFIX)/share/jimdroid"
	@echo "Uninstalled Jimdroid from $(DESTDIR)$(PREFIX)"

clean:
	rm -rf $(BUILD_DIR) $(BUILD_DIR)-asan $(DIST_DIR)

dist:
	mkdir -p $(DIST_DIR)
	git archive --format=tar.gz --prefix=jimdroid-$(VERSION)/ -o $(DIST_DIR)/jimdroid-$(VERSION).tar.gz HEAD
	@echo "Created $(DIST_DIR)/jimdroid-$(VERSION).tar.gz"

define RUN_RPM
	@if ! command -v rpmbuild >/dev/null 2>&1; then \
		echo "rpmbuild not installed. Install rpm-build (Fedora/openSUSE) and re-run."; \
		echo "Spec file ready at: $(1)"; \
		exit 1; \
	fi
	$(MAKE) dist VERSION=$(VERSION)
	mkdir -p $(DIST_DIR)/rpmbuild/{BUILD,RPMS,SOURCES,SPECS,SRPMS}
	cp $(DIST_DIR)/jimdroid-$(VERSION).tar.gz $(DIST_DIR)/rpmbuild/SOURCES/
	rpmbuild --define "_topdir $(abspath $(DIST_DIR)/rpmbuild)" \
	         --define "jimdroid_ver $(subst -,.,$(VERSION))" \
	         --define "tar_ver $(VERSION)" \
	         -bb $(1)
	@echo "RPM output under $(DIST_DIR)/rpmbuild/RPMS/"
endef

pkg-rpm:
	$(call RUN_RPM,packaging/rpm/jimdroid.spec)

pkg-rpm-fedora:
	$(call RUN_RPM,packaging/rpm/jimdroid-fedora.spec)

pkg-rpm-opensuse:
	$(call RUN_RPM,packaging/rpm/jimdroid-opensuse.spec)

pkg-deb:
	@if ! command -v dpkg-buildpackage >/dev/null 2>&1; then \
		echo "dpkg-buildpackage not installed. Install dpkg-dev & debhelper on Debian/Ubuntu."; \
		echo "Debian metadata ready under: packaging/debian/"; \
		exit 1; \
	fi
	ln -sfn packaging/debian debian
	dpkg-buildpackage -us -uc -b
	rm -f debian

pkg-arch:
	@if ! command -v makepkg >/dev/null 2>&1; then \
		echo "makepkg not installed. Run on Arch/Manjaro/CachyOS/EndeavourOS inside packaging/arch/."; \
		echo "PKGBUILD ready at: packaging/arch/PKGBUILD"; \
		exit 1; \
	fi
	cd packaging/arch && makepkg -si

pkg-nix:
	@if ! command -v nix >/dev/null 2>&1; then \
		echo "nix not installed. Use: nix build ./packaging/nix"; \
		echo "Flake ready at: packaging/nix/flake.nix"; \
		exit 1; \
	fi
	nix build ./packaging/nix

pkg-void:
	@echo "Void Linux xbps-src template ready at: packaging/void/template"
	@echo "Copy to void-packages/srcpkgs/jimdroid/template and run: ./xbps-src pkg jimdroid"

pkg-alpine:
	@echo "Alpine APKBUILD ready at: packaging/alpine/APKBUILD"
	@echo "Run on Alpine: cd packaging/alpine && abuild -r"

pkg-gentoo:
	@echo "Gentoo ebuild ready at: packaging/gentoo/jimdroid-9999.ebuild"
	@echo "Copy to your local overlay under app-emulation/jimdroid/ and run: emerge app-emulation/jimdroid"

pkg-run:
	@test -x "$(BUILD_DIR)/jimdroid" || (echo "Error: $(BUILD_DIR)/jimdroid not found. Run 'make build' first." >&2; exit 1)
	bash packaging/installer/build-run.sh "$(BUILD_DIR)" "$(DIST_DIR)" "$(VERSION)" "$(ARCH)"

pkg-list:
	@find packaging -maxdepth 3 -type f | sort
