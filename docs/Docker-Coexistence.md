# Docker & LXC Coexistence

One of the most common frustrations with stock Android container tools is that starting Docker silently cuts off Android's internet (or vice versa). Jimdroid checks for Docker automatically and generates coexistence rules across four problem areas.

## What Jimdroid Checks

Run `jimdroid doctor` or `jimdroid docker-rules` to inspect live findings on your machine:

1. **Firewall `FORWARD` policy & `DOCKER-USER` chain:**
   When Docker's socket (`/run/docker.sock` or `/var/run/docker.sock`) is detected, Jimdroid emits idempotent `DOCKER-USER` allow rules for `jimdroid0` (and `nftables` `table inet jimdroid` rules at `forward priority filter - 5`).
2. **`cgroup v2` hierarchy isolation:**
   On unified `cgroup v2` systems, Jimdroid keeps container cgroups separated under `/jimdroid.slice` instead of fighting `docker.service`.
3. **Bridge, `br_netfilter`, subnet overlap & MTU:**
   Jimdroid checks `/proc/sys/net/bridge/bridge-nf-call-iptables`, `net.ipv4.ip_forward`, existing `docker0`/`br-*` interfaces, interface MTU, and whether your bridge subnet overlaps Docker's default `172.17.0.0/16` (Jimdroid defaults to `192.168.240.0/24`).
4. **DNS port 53 conflicts:**
   Jimdroid scans `/proc/net/udp` and `/proc/net/tcp` for listeners on port 53 (`:0035`) and binds its built-in `DnsServer` strictly to `jimdroid0` using `SO_BINDTODEVICE`, so it won't collide with `systemd-resolved` or Docker's `127.0.0.11:53`.

## Useful Commands

```bash
# Show findings + nftables ruleset
jimdroid docker-rules

# Idempotent iptables + DOCKER-USER commands
jimdroid docker-rules --iptables

# Clean teardown commands (safe to re-run)
jimdroid docker-rules --teardown

# LXC config snippet aligned with your host's Docker/cgroup/MTU setup
jimdroid docker-rules --lxc-snippet
```

## Example LXC Coexistence Snippet

```ini
lxc.net.0.link = jimdroid0
lxc.net.0.mtu = 1500
lxc.cgroup2.devices.allow = a
# Isolate under /sys/fs/cgroup/jimdroid.slice (separate from docker.service)
lxc.apparmor.profile = unconfined
lxc.mount.auto = proc:mixed sys:ro cgroup:mixed
```

You can also view the live `nftables` ruleset and conflict flags inside the Cockpit WebUI under **Networking & Docker**, or in the **Docker & Nested** tab of `jimdroid-gtk` and `jimdroid-gui`.
