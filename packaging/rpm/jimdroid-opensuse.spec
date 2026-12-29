%{!?jimdroid_ver:%define jimdroid_ver 261229.000000}
%{!?tar_ver:%define tar_ver %{jimdroid_ver}}

Name:           jimdroid
Version:        %{jimdroid_ver}
Release:        0
Summary:        C++20/23 Android runtime for GNU/Linux (openSUSE build)
License:        GPL-2.0-or-later
Group:          System/Emulators/Other
URL:            https://github.com/jimedranddotorg/jimdroid
Source0:        jimdroid-%{tar_ver}.tar.gz

BuildRequires:  cmake >= 3.20
BuildRequires:  gcc-c++
BuildRequires:  systemd-rpm-macros
BuildRequires:  pkgconfig(dbus-1)
BuildRequires:  pkgconfig(Qt6Widgets)
Requires:       lxc
Recommends:     nftables
Recommends:     android-tools
%{?systemd_ordering}

%description
Jimdroid Android runtime for openSUSE (Tumbleweed/Leap), built with the native
Qt6 Widgets GUI, Cockpit-style SUSE/SUSE Mono WebUI, zero-dep TUI, LXC (Docker
coexistence), systemd-nspawn, and Minder/binderfs support.

%prep
%autosetup -n jimdroid-%{tar_ver}

%build
cmake -B build -DCMAKE_BUILD_TYPE=Release \
      -DJIMDROID_ENABLE_GTK=OFF \
      -DJIMDROID_ENABLE_QT=ON \
      -DJIMDROID_ENABLE_WEBUI=ON \
      -DJIMDROID_BUILD_TESTS=ON
cmake --build build -j%{?_smp_build_ncpus:%{_smp_build_ncpus}}%{!?_smp_build_ncpus:2}

%check
ctest --test-dir build --output-on-failure

%install
make install BUILD_DIR=build PREFIX=%{_prefix} DESTDIR=%{buildroot}

%pre
%service_add_pre jimdroidd.service

%post
%service_add_post jimdroidd.service

%preun
%service_del_preun jimdroidd.service

%postun
%service_del_postun jimdroidd.service

%files
%license LICENSE
%doc README.md PLAN.md DESIGN.md
%{_bindir}/jimdroid
%{_bindir}/jimdroidd
%{_bindir}/jimdroid-tui
%{_bindir}/jimdroid-gui
%{_unitdir}/jimdroidd.service
%{_datadir}/jimdroid/
%{_datadir}/dbus-1/system.d/org.jimdroid.Container.conf
%{_datadir}/dbus-1/system-services/org.jimdroid.Container.service
%{_datadir}/polkit-1/actions/org.jimdroid.Container.policy

%changelog
* Tue Dec 29 2026 Jimdroid Maintainers <dev@jimedrand.org> - %{version}-0
- openSUSE RPM spec with Qt6 Widgets and service_add macros
