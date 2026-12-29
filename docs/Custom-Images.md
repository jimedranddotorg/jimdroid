# Custom Images & UAS Bundles

Jimdroid supports multiple Android image sources behind a single provider interface, so you aren't locked into one upstream channel.

## Supported Providers

Check live status straight from the CLI:

```bash
jimdroid providers
```

| Provider | Live OTA Today? | Details |
|----------|----------------|---------|
| `waydroid` | Yes | Official Waydroid channels (`https://ota.waydro.id/system` and `https://ota.waydro.id/vendor`) |
| `lapis` | Yes | Reuses the Waydroid OTA channels (verified against `lapis-0.7.0`) |
| `droidloom` | No (local/future) | Local import only until an official OTA channel exists |
| `jimdroid` | No (local/future) | Local import today; future releases from `jimedranddotorg/uas` |
| `local-custom` | No (local only) | Any user-supplied `system.img` and `vendor.img` |

To initialize config for a provider:

```bash
jimdroid init --provider waydroid
```

## Unified Manifest (`jimdroid-image.toml`)

Custom bundles and **Universal Android Subsystem (`jimedranddotorg/uas`)** builds describe themselves with a simple `jimdroid-image.toml` file:

```toml
# Unified Jimdroid / UAS image manifest
[image]
provider = "jimdroid"
api_level = 34
arch = "x86_64"
flavor = "vanilla-foss"
form_factor = "pc"
version = "api34-261229-7141be"
system_img = "system.img"
vendor_img = "vendor.img"
system_sha256 = ""
vendor_sha256 = ""
binder_mode = "auto"
```

Jimdroid validates that `api_level >= 20` (Android 4.4 KitKat through Android 17 / API 37). You can generate manifests—and verified ext4/sparse `system.img` & `vendor.img` overlay images (or full rootfs images with `--system-dir`/`--vendor-dir`)—directly from the [UAS repo](https://github.com/jimedranddotorg/uas) ([Docs](https://jimedranddotorg.github.io/uas/), [Wiki](https://github.com/jimedranddotorg/uas/wiki)):

```bash
/path/to/uas/scripts/uas-build --api 34 --flavor vanilla-foss --target pc --arch x86_64 --emit-manifest --out out
/path/to/uas/scripts/uas-build --api 37 --flavor vanilla-foss --target tv --arch x86_64 --sparse --min-free-gb 0 --step all --out out-api37
```

UAS covers **API 20–37** (`lineage-14.1` through `lineage-23.0` and `lineage-24.0`), VINTF FCM levels `7`/`8`/`202404`/`202504`/`202604`, a low-storage one-by-one build mode, and optional `tv` and `automotive` HAL metadata from `waydroid-atv/android_hardware_interfaces`.

## Verifying, Mounting & Planning a Boot

Before booting a pair of images, you can verify their SHA-256 checksums and preview every mount and config step without needing root:

```bash
jimdroid verify-image system.img vendor.img
jimdroid mount-plan demo system.img vendor.img
jimdroid boot-plan demo system.img vendor.img
```

Jimdroid supports both **OverlayFS** (default, keeps base images read-only and enables instant snapshots) and plain **loop-mounted** layouts (`overlayfs = false` in `jimdroid.conf`).

## ARM Translation Extras (`libndk` / `libhoudini`)

Need to run ARM-only APKs on an `x86_64` host? Inspect the built-in catalog and generated properties:

```bash
jimdroid extras
jimdroid extras libndk
jimdroid extras libhoudini
```

In general, `libndk` tends to perform well on AMD CPUs, while `libhoudini` often covers a broader set of older games and apps.
