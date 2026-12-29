# Running Jimdroid Inside Containers

Jimdroid can run inside Docker, Podman, or LXC as long as the host passes through `/dev/minder` (or `/dev/binderfs/binder-control` / `/dev/binder`) and required capabilities.

Run the check to get copy-ready flags for your host:
```bash
jimdroid nested-check
```
