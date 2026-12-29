# Docker & LXC Coexistence

Jimdroid avoids breaking Docker (and vice versa) across four key areas:
1. **Firewall / `DOCKER-USER`:** Idempotent `iptables -C ... || iptables -I ...` and `nftables` `table inet jimdroid` rules plus `--teardown`.
2. **`cgroup v2` isolation:** Containers are separated under `/jimdroid.slice` instead of `docker.service`.
3. **Bridge / Subnet / MTU:** Detects `docker0` / `br-*`, checks overlap with `172.17.0.0/16`, and aligns MTU.
4. **Port 53 conflicts:** `DnsServer` binds strictly to `jimdroid0` via `SO_BINDTODEVICE`.

Inspect rules on your host:
```bash
jimdroid docker-rules
jimdroid docker-rules --iptables
jimdroid docker-rules --teardown
jimdroid docker-rules --lxc-snippet
```
