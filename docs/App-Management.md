# App Management & Snapshots

Jimdroid lets you inspect APKs before installing them, organize apps cleanly inside `compat` prefixes, sync `.desktop` entries automatically, and take OverlayFS snapshots when you want a safe rollback point.

## Inspecting an APK First

Before you install an unknown APK, check what's inside it with the built-in pure-C++ ZIP/DEX/ABI scanner:

```bash
jimdroid apk inspect app.apk
```

Jimdroid tells you:
- Whether `AndroidManifest.xml` is present.
- How many `.dex` files and native `.so` libraries it contains.
- Which ABIs it ships (`arm64-v8a`, `armeabi-v7a`, `x86_64`, `x86`).
- A compatibility hint (`native-x86_64`, `native-x86-32bit`, `needs-arm-translation`, or `pure-dex`) and which translator (`none`, `libndk`, `libhoudini`, `box64`, or `qemu`) fits best.

If you also want to inspect an individual native `.so` library or Linux binary to check whether it links against **Bionic** (`libc.so`, `liblog.so`) or **glibc** (`libc.so.6`):

```bash
jimdroid elf-scan libexample.so
```

## Installing, Listing, and Removing Apps (`compat` Mode)

```bash
# Initialize a compat prefix (choose FOSS, MICROG, or GAPPS)
jimdroid compat init default --flavor FOSS

# Install an APK into the compat prefix and create an XDG .desktop entry
jimdroid apk install app.apk --mode compat --instance default

# List installed apps in that prefix
jimdroid apk list --mode compat --instance default

# Check the launch plan (translator, DEX runtime, display backend, ADB port)
jimdroid compat plan app.apk --instance default

# Remove the app, its sandbox dirs, and its .desktop launcher
jimdroid apk rm app --mode compat --instance default
```

Installed apps get `.desktop` launchers under `~/.local/share/applications/jimdroid-<instance>-<app>.desktop`, including an **App Settings** action entry.

> **Note:** Container-mode APK installation uses the container's ADB endpoint (`127.0.0.1:5505` by default). Check `jimdroid adb list` once your container is booted.

## Bionic Runtime Shim Status

To see all 31 mapped Bionic-to-host symbols (init, properties, logcat logging, memory/file I/O, pthreads, and `dlopen`/`dlsym`/`dlclose` redirects):

```bash
jimdroid compat shim
```

## Managing Instances & Form Factors

You can keep separate instances for different screens or testing setups:

```bash
jimdroid instance create desktop1 --backend lxc --provider waydroid --form-factor pc
jimdroid instance create watch1 --backend lxc --provider jimdroid --form-factor wear
jimdroid instance create xr1 --backend compat --provider jimdroid --form-factor xr
jimdroid instance list
```

Default resolutions:
- `pc` — `1280x720` (160 dpi)
- `phone` — `480x800` (280 dpi)
- `tablet` — `1280x800` (160 dpi)
- `tv` — `1920x1080` (240 dpi)
- `automotive` — `1280x720` (160 dpi)
- `wear` — `600x600` (320 dpi, adjustable)
- `xr` — `1280x720` 16:9 (240 dpi, adjustable)

Inspect generated configs and Android properties without touching the running system:

```bash
jimdroid instance lxc-config desktop1
jimdroid instance props desktop1
```

## OverlayFS Snapshots & Cloning

Snapshots are a lifesaver when testing APKs or upgrades—save a clean state once, break things freely, and jump back in seconds:

```bash
# Save the current overlay directory
jimdroid snapshot create desktop1 clean-state

# List snapshots and file counts
jimdroid snapshot list desktop1

# Roll back to a saved snapshot
jimdroid snapshot restore desktop1 clean-state

# Clone an entire instance (gets a fresh IPv4 lease automatically)
jimdroid snapshot clone desktop1 desktop2

# Delete an old snapshot
jimdroid snapshot rm desktop1 clean-state
```

If a snapshot or clone command ever rejects a name, stick to letters, numbers, `-`, and `_` (don't start with `-` or `_`).
