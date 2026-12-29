# Copyright 2026 Jimdroid Maintainers
# Distributed under the terms of the GNU General Public License v2 or later

EAPI=8

inherit cmake git-r3

DESCRIPTION="C++20/23 Android runtime for GNU/Linux (LXC, systemd-nspawn, compat, Minder/binderfs)"
HOMEPAGE="https://github.com/jimedranddotorg/jimdroid"
EGIT_REPO_URI="https://github.com/jimedranddotorg/jimdroid.git"

LICENSE="GPL-2+"
SLOT="0"
KEYWORDS="~amd64 ~arm64"
IUSE="gtk qt test"
RESTRICT="!test? ( test )"

RDEPEND="
	sys-apps/dbus
	app-containers/lxc
	gtk? ( gui-libs/gtk:4 gui-libs/libadwaita:1 )
	qt? ( dev-qt/qtbase:6[widgets] )
"
DEPEND="${RDEPEND}"
BDEPEND="virtual/pkgconfig"

src_configure() {
	local mycmakeargs=(
		-DJIMDROID_ENABLE_GTK=$(usex gtk)
		-DJIMDROID_ENABLE_QT=$(usex qt)
		-DJIMDROID_ENABLE_WEBUI=ON
		-DJIMDROID_BUILD_TESTS=$(usex test)
	)
	cmake_src_configure
}

src_install() {
	emake install BUILD_DIR="${BUILD_DIR}" PREFIX=/usr DESTDIR="${D}"
}
