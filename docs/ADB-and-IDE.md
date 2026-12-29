# ADB Bridges for IDE & ADE Workflows

One of the most annoying parts of testing Android apps in containers is digging up an IP address every time you want to attach a debugger. Jimdroid fixes that by enabling **localhost-only ADB bridges by default** so Android Studio, VS Code, IntelliJ, or agentic ADE tools can connect right away.

## Default Ports

| Backend | Default Address | Extra Instances |
|---------|----------------|-----------------|
| Container (`lxc` / `nspawn`) | `127.0.0.1:5505` | `5506`, `5507`, ... |
| Compatibility (`compat`) | `127.0.0.1:5005` | `5006`, `5007`, ... |

Ports bind to `127.0.0.1` by default so you don't accidentally expose ADB on a public network. Each instance also reserves a Unix socket path under `/run/jimdroid/adb-<backend>-<id>.sock`.

## Common Commands

```bash
# List devices visible to host adb
jimdroid adb list

# Connect or disconnect the default container port (5505)
jimdroid adb connect 5505
jimdroid adb disconnect 5505

# Connect or disconnect the default compat port (5005)
jimdroid adb connect 5005
jimdroid adb disconnect 5005
```

You can also query active ADB devices through the daemon socket:

```bash
jimdroid ctl /tmp/jimdroid.sock adb.list
```

## Changing Defaults

In `~/.config/jimdroid/jimdroid.conf`:

```ini
[jimdroid]
adb_enabled = true
adb_container_port = 5505
adb_compat_port = 5005
adb_expose_lan = false
```

If `adb` isn't found in your `PATH`, install `android-tools` (Arch/Fedora) or `adb` (Debian/Ubuntu) and run `jimdroid doctor` to confirm.

## Tips for Developers & ADEs

- Prefer `127.0.0.1:5505` / `127.0.0.1:5005` in your IDE run configurations so scripts stay portable across restarts.
- Keep `adb_expose_lan = false` on untrusted Wi-Fi networks.
- If you run multiple containers at once, `AdbRegistrar` automatically picks the next free port in the range so instances never collide.
