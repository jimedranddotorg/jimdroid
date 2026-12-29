# Properties Reference

Jimdroid honors standard Waydroid/Lapis properties (configured via `jimdroid prop` or `/vendor/waydroid.prop`) alongside Jimdroid extensions.

## Behavior Properties
- `persist.waydroid.multi_windows` (`true`/`false`) — desktop per-app window integration
- `persist.waydroid.width` / `persist.waydroid.height` (`0–9999`) — resolution override (Wear defaults to `600x600`, XR to `1280x720`)
- `persist.waydroid.width_padding` / `persist.waydroid.height_padding` (`0–9999`) — window padding
- `persist.waydroid.suspend` (`true`/`false`) — allow container sleep when idle
- `persist.waydroid.uevent` (`true`/`false`) — allow Android access to hotplugged devices
- `persist.waydroid.reverse_scrolling` (`true`/`false`) — invert scroll direction

## App Compatibility Properties
- `persist.waydroid.fake_touch` (comma-separated packages, wildcard `*`, 91-char limit) — treat mouse clicks as touch
- `persist.waydroid.fake_wifi` (comma-separated packages, wildcard `*`, 91-char limit) — spoof Wi-Fi connected state

## Graphics & Debug Properties
- `gralloc.gbm.device` — DRM render node path (e.g. `/dev/dri/renderD128`)
- `ro.hardware.gralloc` / `ro.hardware.egl` / `ro.hardware.vulkan` — GPU HAL selection (`gbm`/`mesa`, `default`/`swiftshader`, or NVIDIA mode props)
- `persist.waydroid.no_presentation` — disable `wp_presentation`
- `persist.waydroid.invert_colors` — swap RGBA ↔ BGRA
- `persist.waydroid.cursor_on_subsurface` / `cursor_force_shm` — Wayland cursor workarounds
- `persist.waydroid.use_subsurface` / `no_background_subsurface` — subsurface composition controls
- `debug.sf.snap_to_same_vsync_within_ns` — auto-derived by Jimdroid for high-refresh NVIDIA displays

## Jimdroid Extensions
- `service.adb.tcp.port` — default `5505` (container) / `5005` (compat)
- `ro.jimdroid.instance`, `ro.jimdroid.backend`, `ro.jimdroid.form_factor`, `ro.jimdroid.flavor`, `ro.jimdroid.wifi_mode`
