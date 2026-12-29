# Running Jimdroid Inside Containers (Nested)

If you want to run Jimdroid inside **Docker**, **Podman**, or **LXC**—for CI runners, isolated dev boxes, or server experiments—it works as long as the host passes through **Minder** (`/dev/minder`) or Linux **binder/binderfs** (`/dev/binderfs/binder-control` or `/dev/binder`).

## Check Your Environment First

```bash
jimdroid nested-check
# Or as JSON (also served at GET /api/nested on the WebUI):
jimdroid nested-check --json
```

Jimdroid detects:
- Whether it is running inside Docker (`/.dockerenv`), Podman (`/run/.containerenv`), LXC, `systemd-nspawn`, or directly on the host.
- Which binder device is available (`/dev/minder`, `/dev/binderfs/binder-control`, or `/dev/binder`).
- Whether `/dev/dri` is passed through (without it, software rendering is used automatically).
- Effective `CAP_NET_ADMIN` and `CAP_SYS_ADMIN` capabilities from `/proc/self/status`.

## Example `docker run` Flags

`jimdroid nested-check` prints tailored flags for your host; a typical command looks like:

```bash
docker run \
  --cap-add=SYS_ADMIN \
  --cap-add=NET_ADMIN \
  --device=/dev/minder:/dev/minder \
  --device=/dev/dri:/dev/dri \
  -v /run/user/1000/wayland-0:/run/xdg/wayland-0 \
  -v /run/user/1000/pipewire-0:/run/xdg/pipewire-0 \
  --security-opt seccomp=unconfined \
  <your-image>
```

For **Podman**, add `--security-opt label=disable` on SELinux hosts (Fedora/RHEL/openSUSE).

## Notes

- You do **not** need `--privileged` just to pass `/dev/minder` and `/dev/dri`—explicit `--device` and `--cap-add` flags keep the blast radius smaller.
- If your host uses `binderfs` instead of Minder, replace `/dev/minder` with `/dev/binderfs/binder-control`.
- Inside `jimdroidd`, `compat` mode can also run non-binder checks even when container mounts aren't allowed.
