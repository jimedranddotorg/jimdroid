%{!?jimdroid_ver:%define jimdroid_ver 261229.000000}
%{!?tar_ver:%define tar_ver %{jimdroid_ver}}

Name:           jimdroid
Version:        %{jimdroid_ver}
Release:        1%{?dist}
Summary:        C++20/23 Android runtime for GNU/Linux (Fedora build)
License:        GPL-2.0-or-later
URL:            https://github.com/jimedranddotorg/jimdroid
Source0:        jimdroid-%{tar_ver}.tar.gz

BuildRequires:  cmake >= 3.20
BuildRequires:  gcc-c++
BuildRequires:  systemd-rpm-macros
BuildRequires:  pkgconfig(dbus-1)
BuildRequires:  pkgconfig(gtk4)
BuildRequires:  pkgconfig(libadwaita-1)
Requires:       lxc
Recommends:     nftables
Recommends:     android-tools
%{?systemd_requires}

%description
Jimdroid Android runtime for Fedora Linux, built with the native GTK4 /
libadwaita desktop frontend, Cockpit-style WebUI, zero-dep TUI, LXC (Docker
coexistence), systemd-nspawn, and Minder/binderfs support.

%prep
%autosetup -n jimdroid-%{tar_ver}

%build
cmake -B build -DCMAKE_BUILD_TYPE=Release \
      -DJIMDROID_ENABLE_GTK=ON \
      -DJIMDROID_ENABLE_QT=OFF \
      -DJIMDROID_ENABLE_WEBUI=ON \
      -DJIMDROID_BUILD_TESTS=ON
cmake --build build -j%{?_smp_build_ncpus:%{_smp_build_ncpus}}%{!?_smp_build_ncpus:2}

%check
ctest --test-dir build --output-on-failure

%install
make install BUILD_DIR=build PREFIX=%{_prefix} DESTDIR=%{buildroot}

%post
%systemd_post jimdroidd.service

%preun
%systemd_preun jimdroidd.service

%postun
%systemd_postun_with_restart jimdroidd.service

%files
%license LICENSE
%doc README.md PLAN.md DESIGN.md
%{_bindir}/jimdroid
%{_bindir}/jimdroidd
%{_bindir}/jimdroid-tui
%{_bindir}/jimdroid-gtk
%{_unitdir}/jimdroidd.service
%{_datadir}/jimdroid/
%{_datadir}/dbus-1/system.d/org.jimdroid.Container.conf
%{_datadir}/dbus-1/system-services/org.jimdroid.Container.service
%{_datadir}/polkit-1/actions/org.jimdroid.Container.policy

%changelog
* Tue Dec 29 2026 Jimdroid Maintainers <dev@jimedrand.org> - %{version}-1
- Fedora RPM spec with GTK4/libadwaita and systemd macros
