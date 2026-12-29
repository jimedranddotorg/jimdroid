# Custom Images & UAS Bundles

## Supported Providers
- `waydroid` — official OTA channels (`https://ota.waydro.id/system` & `/vendor`)
- `lapis` — reuses Waydroid OTA channels
- `droidloom` — local import (no live OTA channel yet)
- `jimdroid` — local import / future `jimedranddotorg/uas` releases
- `local-custom` — user-supplied `system.img` + `vendor.img`

## Unified Manifest (`jimdroid-image.toml`)
Produced by `uas-build --emit-manifest`:
```toml
[image]
provider = "jimdroid"
api_level = 34
arch = "x86_64"
flavor = "vanilla-foss"
form_factor = "pc"
version = "api34-261229-7141be"
system_img = "system.img"
vendor_img = "vendor.img"
binder_mode = "auto"
```

## Verification & Mount Planning
```bash
jimdroid verify-image system.img vendor.img
jimdroid mount-plan demo system.img vendor.img
jimdroid boot-plan demo system.img vendor.img
```
