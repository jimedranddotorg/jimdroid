# Virtual Machines & Software Rendering

If you're running Jimdroid inside a virtual machine—or on a GPU that doesn't have supported hardware acceleration yet—you don't need to fight cryptic EGL crashes. Jimdroid automatically probes DMI vendor strings (`/sys/class/dmi/id/sys_vendor` and `product_name`) and falls back to software rendering when it sees a hypervisor or no DRM render nodes.

## Recognized Hypervisors

- `QEMU` / `KVM`
- `VMware`
- `VirtualBox` (`innotek`)
- `Xen`
- `Bochs`
- `bhyve`
- Microsoft Hyper-V (`microsoft corporation`)

When a VM or zero `/dev/dri/renderD*` nodes are detected, `PropsGenerator` automatically writes:

```ini
ro.hardware.gralloc=default
ro.hardware.egl=swiftshader
```

## Getting 3D Acceleration in QEMU / crosvm

QEMU is the most reliable VM for hardware-accelerated Android containers (and `crosvm` can work similarly):

1. Enable **`virtio-gpu` with 3D acceleration** (`virgl`) for both the virtual GPU and your display backend (Spice, SDL, or `egl-headless` on headless servers).
2. Or use **GPU passthrough** (VFIO) if your hardware supports IOMMU.

To override software mode manually, set `gpu_mode = hardware` or `gpu_mode = software` in `~/.config/jimdroid/jimdroid.conf`, then inspect the result with:

```bash
jimdroid probe
jimdroid doctor
```
