# Installation & Quickstart

## Build from Source
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DJIMDROID_ENABLE_GTK=ON -DJIMDROID_ENABLE_QT=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Leave `-DJIMDROID_ENABLE_GTK=OFF -DJIMDROID_ENABLE_QT=OFF` for headless / zero-GUI-dependency server builds.

## First Steps
1. Check host readiness: `./build/jimdroid doctor`
2. Check binder/Minder & nested support: `./build/jimdroid nested-check`
3. List image providers: `./build/jimdroid providers`
4. Start daemon + WebUI: `./build/jimdroidd --socket /tmp/jimdroid.sock --web-port 7780`
5. Open `http://127.0.0.1:7780` (switch between **SUSE** and **SUSE Mono** in the top bar).

## Non-systemd Init Services
Generate service templates under `packaging/` for `systemd`, `OpenRC`, `runit`, `s6`, and `dinit`:
```bash
./build/jimdroid gen-init-services packaging
```
