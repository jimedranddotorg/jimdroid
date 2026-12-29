# Running in Virtual Machines & Software Rendering

When Jimdroid detects a VM (`QEMU`, `KVM`, `VMware`, `VirtualBox`, `Xen`, `Bochs`, `bhyve`) or no DRM render node, it automatically switches to software rendering:
```ini
ro.hardware.gralloc=default
ro.hardware.egl=swiftshader
```

## Hardware 3D in QEMU / crosvm
QEMU supports hardware-accelerated rendering with `virtio-gpu` + 3D (`virgl`) or GPU passthrough. Run `jimdroid probe` to verify detected hypervisor and DRM nodes.
