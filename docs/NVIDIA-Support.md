# NVIDIA Support (`waydroid-nvidia` Reimplementation)

Getting Android GPU acceleration working on NVIDIA cards has historically been the single hardest part of running Waydroid. Jimdroid includes a clean-room C++20 reimplementation of **`waydroid-nvidia-0.4.0`**'s driver detection, mode selection, LXC device bind entries, and Android property generation.

## Driver Modes

| Mode | How it works | Default GLES | When to pick it |
|------|--------------|--------------|-----------------|
| `nvidia-prolapse` (default) | Open-source Mesa NVK + Rust RM backend inside Android talking to the NVIDIA kernel module | ANGLE (`--native-gl` selects `nvrm`) | Almost always: widest GPU support plus hardware Codec2 video decode |
| `glibc-shim` | Runs your host's own NVIDIA userspace driver (`>= 550`) inside Android through glibc-compat shims | ANGLE (`--native-gl` selects `nvnative`) | When you want NVIDIA's own driver and shader compiler |
| `venus` | Sends guest Vulkan calls over `/run/waydroid-venus/venus.sock` to the host NVIDIA driver | ANGLE only (no native GL) | Fallback if the default mode misbehaves (requires open kernel module) |
| `software` | SwiftShader software rendering | SwiftShader | Automatic on legacy GPUs (`<= 470`), missing modeset, or virtual machines |

## Requirements & Branch Rules

- **Kernel modesetting:** `nvidia-drm.modeset=1` must be enabled (`/sys/module/nvidia_drm/parameters/modeset` reads `Y`).
- **Driver branches:**
  - **Below `535` (for example `470` / `390`):** lacks `VK_EXT_external_memory_dma_buf` and DRM format modifiers, so Android cannot share buffers with the compositor. Jimdroid falls back to `software`.
  - **`535`–`549`:** has dma-buf support, but lacks `sync_file` fence import/export (`VK_EXTERNAL_FENCE_HANDLE_TYPE_SYNC_FD_BIT`). `glibc-shim` refuses these branches cleanly with a clear explanation.
  - **`550+`:** supported by `glibc-shim` and `nvidia-prolapse`.
- **Render node selection:** Jimdroid selects the NVIDIA DRM render node strictly by PCI vendor ID (`0x10de`), never by guessing `renderD128` or `renderD129`.

## High-Refresh Monitors (> 166.7 Hz)

Stock Android SurfaceFlinger uses a `3 ms` vsync snap window. On high-refresh monitors above roughly `333 Hz`, that window can collapse predicted vsyncs and stall frames.

Jimdroid computes the safer half-period window automatically when you pass `--refresh <hz>` (or set `refresh_rate_hz` in `jimdroid.conf`):

```text
debug.sf.snap_to_same_vsync_within_ns = floor(1e9 / refresh_hz) / 2
```

If your display is `166.7 Hz` or lower, the stock `3 ms` window is already fine so the property is omitted. Values above `1000 Hz` are ignored to match `hwcomposer`.

## Inspecting Your Setup

```bash
# Auto-detect GPU, kernel module, modeset, and recommended mode
jimdroid nvidia

# Machine-readable JSON (also served at GET /api/nvidia on the WebUI)
jimdroid nvidia --json

# Preview properties for a specific mode and refresh rate
jimdroid nvidia --mode nvidia-prolapse --refresh 240
jimdroid nvidia --mode glibc-shim --native-gl
jimdroid nvidia --mode venus
```

If no NVIDIA GPU or kernel module is present on your machine, Jimdroid honestly reports `gpu present: no` and `selected mode: disabled` instead of emitting bogus device mounts.

## Generated LXC Mount Entries

- **`nvidia-prolapse` / `glibc-shim`:** binds `/dev/nvidiactl`, `/dev/nvidia-modeset`, `/dev/nvidia0`, and the `0x10de` `/dev/dri/renderD*` node when present.
- **`venus`:** binds `/run/waydroid-venus` to `dev/venus`.

## Configuration Keys (`~/.config/jimdroid/jimdroid.conf`)

```ini
[jimdroid]
nvidia_mode = auto
nvidia_native_gl = false
refresh_rate_hz = 0
```
