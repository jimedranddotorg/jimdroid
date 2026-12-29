# Troubleshooting & Known Issues

When something doesn't behave as expected, start with these two commands—they gather almost everything you or a maintainer will need:

```bash
jimdroid doctor
jimdroid bugreport > jimdroid-bugreport.txt
```

`jimdroid bugreport` includes your rolling-release version, `doctor` checks, host probe JSON, hardware bridges JSON, and Docker detection status.

## Common Issues & Fixes

### 1. Docker is Running and Containers Lose Internet

Docker sets strict `FORWARD` / `DOCKER-USER` rules. Run:

```bash
jimdroid docker-rules --iptables
```

Apply the printed idempotent rules (or the `nftables` ruleset from `jimdroid docker-rules`). Full details: [Docker & LXC Coexistence](Docker-Coexistence.md).

### 2. Dual GPUs Cause Flickering or Garbled Graphics

On hybrid laptops (for example Intel + NVIDIA or AMD + NVIDIA), picking the wrong render node causes garbled frames. Jimdroid prefers non-NVIDIA render nodes when using Mesa and selects NVIDIA nodes strictly by PCI vendor ID `0x10de`. Check what Jimdroid picked:

```bash
jimdroid probe
jimdroid nvidia
```

### 3. Android 13+ Fails to Start on BTRFS / `systemd-homed`

Starting with Android 13 (LineageOS 20), your user data directory must live on a filesystem with **ACL support**. If BTRFS is mounted with `noacl`, startup will fail.

On `systemd-homed`, create `/etc/systemd/system/systemd-homed.service.d/btrfs-acl.conf`:

```ini
[Service]
Environment=SYSTEMD_HOME_MOUNT_OPTIONS_BTRFS=acl,compress=zstd:1,user_subvol_rm_allowed
```

Then reload systemd and re-mount your home directory.

### 4. `dnsmasq` / AppArmor PID File Errors

Stock Waydroid sometimes hits AppArmor denials on `usr.sbin.dnsmasq`. Jimdroid avoids this completely by shipping its own built-in UDP DNS and DHCPv4 responders bound directly to `jimdroid0`. If you still run an older Waydroid setup in parallel, ensure `/etc/apparmor.d/local/usr.sbin.dnsmasq` allows `@{run}/waydroid-lxc/* rw,`.

### 5. High-Refresh Displays (> 333 Hz) Freeze or Stall

Stock SurfaceFlinger uses a `3 ms` vsync snap window that can collapse timeslots above ~`333 Hz`. Run:

```bash
jimdroid nvidia --refresh <your-hz>
```

Jimdroid derives `debug.sf.snap_to_same_vsync_within_ns` automatically from half your frame period. See [NVIDIA Support](NVIDIA-Support.md).

### 6. Missing Binder / Minder Device

Jimdroid checks in order: **Minder** (`/dev/minder`) → kernel **binderfs** (`/dev/binderfs/binder-control`) → legacy `/dev/binder*`. Test your device directly:

```bash
jimdroid binder-ping /dev/minder
```

Seeing `open: ok — opened /dev/minder (proto=8)` with `BR_DEAD_REPLY` simply means the kernel driver is healthy and waiting for an Android `servicemanager` to start. If you are running inside Docker or Podman, check [Running Inside Containers (Nested)](Nested-Containers.md).

### 7. `systemd-nspawn` Says Unavailable

That's expected on OpenRC, runit, s6, and dinit hosts—`systemd-nspawn` only works under systemd. Use the default `lxc` (or `compat`) backend instead, and generate matching init scripts with `jimdroid gen-init-services packaging`.

## Still Stuck?

Open an issue on [GitHub](https://github.com/jimedranddotorg/jimdroid/issues) and attach the output of `jimdroid doctor` (or `jimdroid bugreport`) along with your distro, kernel version, and init system. We'll help track it down.
