{ lib
, stdenv
, cmake
, pkg-config
, dbus
, enableGtk ? false
, gtk4 ? null
, libadwaita ? null
, enableQt ? false
, qt6 ? null
}:

stdenv.mkDerivation rec {
  pname = "jimdroid";
  version = "rolling";

  src = ../..;

  nativeBuildInputs = [ cmake pkg-config ];
  buildInputs = [ dbus ]
    ++ lib.optionals enableGtk [ gtk4 libadwaita ]
    ++ lib.optionals enableQt [ qt6.qtbase ];

  cmakeFlags = [
    "-DCMAKE_BUILD_TYPE=Release"
    "-DJIMDROID_ENABLE_GTK=${if enableGtk then "ON" else "OFF"}"
    "-DJIMDROID_ENABLE_QT=${if enableQt then "ON" else "OFF"}"
    "-DJIMDROID_ENABLE_WEBUI=ON"
    "-DJIMDROID_BUILD_TESTS=ON"
  ];

  doCheck = true;
  checkPhase = ''
    ctest --output-on-failure
  '';

  installPhase = ''
    runHook preInstall
    make -C .. install BUILD_DIR="$(pwd)" PREFIX="$out"
    runHook postInstall
  '';

  meta = with lib; {
    description = "C++20/23 Android runtime for GNU/Linux (LXC, systemd-nspawn, compat, Minder/binderfs)";
    homepage = "https://github.com/jimedranddotorg/jimdroid";
    license = licenses.gpl2Plus;
    platforms = platforms.linux;
    mainProgram = "jimdroid";
  };
}
