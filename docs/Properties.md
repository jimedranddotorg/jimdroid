# Properties Reference

Jimdroid keeps full compatibility with the properties LineageOS/Waydroid Android images already expect (`/vendor/waydroid.prop`), and adds a few clear `ro.jimdroid.*` properties on top.

To inspect generated properties for an instance:

```bash
jimdroid instance props <instance-id>
# Or use the Waydroid-compatible shortcut:
jimdroid prop get ro.hardware.egl
```

Most property changes take effect after restarting the session or container.

## Display & Window Behavior

| Property | Values | What it does |
|----------|--------|--------------|
| `persist.waydroid.multi_windows` | `true` / `false` | Enables or disables per-app desktop windows |
| `persist.waydroid.width` | `0–9999` | Overrides display width (Wear defaults to `600`, XR to `1280`) |
| `persist.waydroid.height` | `0–9999` | Overrides display height (Wear defaults to `600`, XR to `720`) |
| `persist.waydroid.width_padding` | `0–9999` | Reserves horizontal padding around the window |
| `persist.waydroid.height_padding` | `0–9999` | Reserves vertical padding around the window |
| `ro.sf.lcd_density` | integer DPI | Android display density (e.g. `160`, `240`, `280`, `320`) |
| `persist.waydroid.suspend` | `true` / `false` | Allows Android to sleep when idle (default `true` on kernel >= 4.9) |
| `persist.waydroid.uevent` | `true` / `false` | Allows Android direct access to hotplugged devices |
| `persist.waydroid.reverse_scrolling` | `true` / `false` | Inverts mouse wheel scrolling direction |

## Per-App Compatibility Helpers

Both properties accept comma-separated package names (with `*` wildcards) and are limited to 91 characters by Android's property limit:

- **`persist.waydroid.fake_touch`** — makes mouse clicks behave like finger touches. Helpful for mobile games that ignore mouse events. Example: `"com.rovio.*"`.
- **`persist.waydroid.fake_wifi`** — reports Wi-Fi as connected to apps that refuse to download assets over Ethernet. Example: `"com.gameloft.*"`.

## Graphics & Wayland Debug Properties

| Property | Purpose |
|----------|---------|
| `gralloc.gbm.device` | DRM render node path (for example `/dev/dri/renderD128`) |
| `ro.hardware.gralloc` | `gbm` on hardware GPU, `default` on software rendering |
| `ro.hardware.egl` | `mesa`, `swiftshader`, `angle`, `nvrm`, or `nvnative` |
| `ro.hardware.vulkan` | `nvidia` (`nvidia-prolapse`/`glibc-shim`) or `virtio` (`venus`) |
| `ro.zygote.disable_gl_preload` | Set to `true` in native NVIDIA modes |
| `mesa.vn.debug` / `mesa.vtest.socket.name` | Set automatically in `venus` mode (`/dev/venus/venus.sock`) |
| `debug.stagefright.ccodec` | Set to `0` for desktop container compatibility |
| `debug.sf.snap_to_same_vsync_within_ns` | Derived automatically on high-refresh displays (`> 166.7 Hz`) so SurfaceFlinger doesn't stall |
| `persist.waydroid.no_presentation` | Disables the `wp_presentation` Wayland protocol |
| `persist.waydroid.invert_colors` | Swaps RGBA and BGRA color channels |
| `persist.waydroid.cursor_on_subsurface` | Draws the pointer on a subsurface instead of the cursor surface |
| `persist.waydroid.cursor_force_shm` | Always uses `wl_shm` buffers for the cursor |
| `persist.waydroid.use_subsurface` | Submits overlay subsurfaces instead of letting Android compose everything |
| `persist.waydroid.no_background_subsurface` | Skips submitting the black background subsurface |

## Jimdroid Extensions

- `service.adb.tcp.port` — default `5505` for containers and `5005` for `compat` mode.
- `ro.jimdroid.instance` — instance ID.
- `ro.jimdroid.backend` — `lxc`, `nspawn`, or `compat`.
- `ro.jimdroid.form_factor` — `pc`, `phone`, `tablet`, `tv`, `automotive`, `wear`, or `xr`.
- `ro.jimdroid.flavor` — `vanilla-foss`, `microg`, or `gapps-ready`.
- `ro.jimdroid.wifi_mode` — `ethernet` or `wlan-bridge`.
- `waydroid.updater.disabled` — set to `true` (updates go through Jimdroid rather than the in-guest updater).
- `waydroid.tools_version` — `1.6.3` for compatibility with current Waydroid/lapis images.
- `sys.use_memfd` — set to `true` automatically when `/dev/ashmem` is not present.
