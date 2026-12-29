# Networking & Firewall

Jimdroid uses a shared `jimdroid0` bridge (`192.168.240.1/24`) with persistent IPv4 leases (`.10`–`.250`) and built-in DNS/DHCP.

## Firewall Setup
### nftables (default / preferred)
```bash
jimdroid docker-rules
```

### iptables (with idempotent Docker `DOCKER-USER` rules)
```bash
jimdroid docker-rules --iptables
jimdroid docker-rules --teardown
```

### firewalld
```bash
sudo firewall-cmd --zone=trusted --add-interface=jimdroid0 --permanent
sudo firewall-cmd --reload
```

### UFW
```bash
sudo ufw allow 53
sudo ufw allow 67
sudo ufw default allow FORWARD
```

## Wi-Fi vs Ethernet
- **Containers:** Default Ethernet on `jimdroid0`. Optional host WLAN borrowing or `mac80211_hwsim` via `jimdroid wifi-plan <netns_pid> [wlan]`.
- **Compat mode:** Mandatory virtual Wi-Fi bridging (`--mandatory`).
