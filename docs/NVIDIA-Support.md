# NVIDIA Support (waydroid-nvidia Reimplementation)

Jimdroid integrates a clean-room C++20 reimplementation of **`waydroid-nvidia-0.4.0`**'s driver detection, mode rules, LXC device binds, and Android property generation.

## Driver Modes
| Mode | How it works | Default GLES | Notes |
|------|--------------|--------------|-------|
| `nvidia-prolapse` (default) | Open-source Mesa NVK + Rust RM inside Android talking directly to kernel module | ANGLE (`--native-gl` selects `nvrm`) | Widest GPU support + Codec2 video decode |
| `glibc-shim` | Host NVIDIA userspace driver (`>= 550`) inside Android via glibc-compat shims | ANGLE (`--native-gl` selects `nvnative`) | Requires branch `>= 550` for `sync_file` fences |
| `venus` | Guest Vulkan calls over `/run/waydroid-venus/venus.sock` to host NVIDIA driver | ANGLE only | Needs open kernel module; slowest |
| `software` | SwiftShader / llvmpipe fallback | SwiftShader | Automatic on legacy GPUs (`<= 470`), missing modeset, or VMs |

## Requirements
- `nvidia-drm.modeset=1` kernel parameter
- Matching NVIDIA kernel module & driver branch:
  - `< 535`: lacks `VK_EXT_external_memory_dma_buf` and DRM format modifiers
  - `< 550`: lacks `sync_file` fence import/export (required by `glibc-shim`)
- Render node selected strictly by PCI vendor ID (`0x10de`), never hardcoded `renderD128`.

## High-Refresh Displays (> 166.7 Hz)
Stock SurfaceFlinger uses a `3 ms` vsync snap window, which can stall above `333 Hz`. Jimdroid computes:
`debug.sf.snap_to_same_vsync_within_ns = floor(1e9 / refresh_hz) / 2`
whenever `refresh_hz > 166.7 Hz` (capped at `1000 Hz`).

## Usage
```bash
jimdroid nvidia
jimdroid nvidia --mode nvidia-prolapse --refresh 240
jimdroid nvidia --mode glibc-shim --native-gl
jimdroid nvidia --mode venus --json
```
