%{!?jimdroid_ver:%define jimdroid_ver 261229.000000}
%{!?tar_ver:%define tar_ver %{jimdroid_ver}}

Name:           jimdroid
Version:        %{jimdroid_ver}
Release:        1%{?dist}
Summary:        C++20/23 Android runtime for GNU/Linux (LXC, systemd-nspawn, compat, Minder/binderfs)
License:        GPL-2.0-or-later
URL:            https://github.com/jimedranddotorg/jimdroid
Source0:        jimdroid-%{tar_ver}.tar.gz

BuildRequires:  cmake >= 3.20
BuildRequires:  gcc-c++
BuildRequires:  pkgconfig(dbus-1)
Requires:       lxc
Recommends:     nftables
Recommends:     android-tools

%description
Jimdroid is a clean-room C++20/23 Android runtime for GNU/Linux supporting LXC
(with Docker coexistence rules), systemd-nspawn (systemd hosts only), a parallel
compat backend, Minder and kernel binder/binderfs IPC, an embedded Cockpit-style
WebUI, and a zero-dependency TUI.

%prep
%autosetup -n jimdroid-%{tar_ver}

%build
cmake -B build -DCMAKE_BUILD_TYPE=Release \
      -DJIMDROID_ENABLE_GTK=OFF \
      -DJIMDROID_ENABLE_QT=OFF \
      -DJIMDROID_ENABLE_WEBUI=ON \
      -DJIMDROID_BUILD_TESTS=ON
cmake --build build -j%{?_smp_build_ncpus:%{_smp_build_ncpus}}%{!?_smp_build_ncpus:2}

%check
ctest --test-dir build --output-on-failure

%install
make install BUILD_DIR=build PREFIX=%{_prefix} DESTDIR=%{buildroot}

%files
%license LICENSE
%doc README.md PLAN.md DESIGN.md
%{_bindir}/jimdroid
%{_bindir}/jimdroidd
%{_bindir}/jimdroid-tui
%{_prefix}/lib/systemd/system/jimdroidd.service
%{_datadir}/jimdroid/
%{_datadir}/dbus-1/system.d/org.jimdroid.Container.conf
%{_datadir}/dbus-1/system-services/org.jimdroid.Container.service
%{_datadir}/polkit-1/actions/org.jimdroid.Container.policy

%changelog
* Tue Dec 29 2026 Jimdroid Maintainers <dev@jimedrand.org> - %{version}-1
- Universal RPM spec for rolling Jimdroid builds
