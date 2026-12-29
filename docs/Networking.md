# Networking & Firewall

Jimdroid sets up a dedicated bridge named **`jimdroid0`** (`192.168.240.1/24`) with persistent IPv4 leases starting at `.10` (up to `.250`). Instead of depending on an external `dnsmasq` daemon, Jimdroid ships its own small UDP DNS and DHCPv4 responders bound strictly to `jimdroid0`.

## Previewing the Bridge Plan

You can see the exact `ip` and `sysctl` commands Jimdroid uses without modifying your host network:

```bash
jimdroid net plan
```

## Firewall Setup

### nftables (Default / Preferred)

```bash
jimdroid docker-rules
```

This outputs `table inet jimdroid`, allowing DHCP (UDP 67), DNS (TCP/UDP 53), forwarding for `jimdroid0`, and NAT masquerading for `192.168.240.0/24`.

### iptables (with Idempotent `DOCKER-USER` Rules)

Every rule uses `iptables -C ... || iptables -I ...` so running it twice never creates duplicate entries:

```bash
jimdroid docker-rules --iptables
```

To remove those rules cleanly later:

```bash
jimdroid docker-rules --teardown
```

### firewalld

If your distro uses `firewalld` (Fedora, openSUSE, CentOS/RHEL):

```bash
sudo firewall-cmd --zone=trusted --add-interface=jimdroid0 --permanent
sudo firewall-cmd --reload
```

### UFW

If you use `UFW` or `GUFW` (Ubuntu/Debian/Mint):

```bash
sudo ufw allow 53
sudo ufw allow 67
sudo ufw default allow FORWARD
```

### Manual `FORWARD` Policy Check

If containers still have no internet, check whether your `FORWARD` policy is set to `DROP`:

```bash
sudo iptables --list-rules | grep FORWARD
```

If Docker is running, prefer the `DOCKER-USER` rules from `jimdroid docker-rules --iptables` over changing global policies. See [Docker & LXC Coexistence](Docker-Coexistence.md).

## Wi-Fi vs Ethernet

- **Container backends (`lxc` / `nspawn`):** Default to Ethernet over `jimdroid0`, which lets the host keep its Wi-Fi connection intact. If you need real Wi-Fi inside a container, you can borrow a physical WLAN `phy` or use virtual `mac80211_hwsim` radios:
  ```bash
  jimdroid wifi-plan <netns_pid>
  jimdroid wifi-plan <netns_pid> wlan0
  ```
- **Compatibility mode (`compat`):** Wi-Fi bridging is treated as mandatory (`--mandatory`), using `mac80211_hwsim` when available or a virtual Wi-Fi state stub backed by your host network.

> **Heads up:** Moving a physical WLAN `phy` into a container namespace disconnects your host's Wi-Fi until teardown runs (`nsenter ... iw phy ... set netns 1`).
