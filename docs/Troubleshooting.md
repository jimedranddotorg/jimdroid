# Troubleshooting & Known Issues

## First Diagnostic Step
Run:
```bash
jimdroid doctor
jimdroid bugreport > jimdroid-bugreport.txt
```

## Common Issues
### Dual GPUs (flickering or garbled display)
Jimdroid prefers non-NVIDIA render nodes for Mesa when hybrid GPUs exist, and selects NVIDIA render nodes strictly by PCI vendor ID `0x10de`. Check `jimdroid probe` and `jimdroid nvidia`.

### Android 13+ on BTRFS / `systemd-homed`
Android 13 (LineageOS 20) requires filesystem ACLs on user data directories. Ensure BTRFS is **not** mounted with `noacl`. For `systemd-homed`, add:
```ini
[Service]
Environment=SYSTEMD_HOME_MOUNT_OPTIONS_BTRFS=acl,compress=zstd:1,user_subvol_rm_allowed
```

### AppArmor & DNS/DHCP
Jimdroid ships a built-in zero-`dnsmasq` UDP DNS/DHCP responder bound strictly to `jimdroid0`, avoiding AppArmor `usr.sbin.dnsmasq` PID-file failures and port-53 conflicts.

### High-Refresh Display Stalls (> 333 Hz)
Use `jimdroid nvidia --refresh <hz>` to calculate the proper `debug.sf.snap_to_same_vsync_within_ns` half-period window.

### Missing Binder / Minder
Run `jimdroid nested-check` or `jimdroid binder-ping /dev/minder`. Jimdroid checks Minder → `binderfs` → legacy `/dev/binder*`.
