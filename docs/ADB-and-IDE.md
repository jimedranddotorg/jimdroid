# ADB Bridges for IDE / ADE

Jimdroid enables localhost-only ADB bridges by default so developers can connect Android Studio, VS Code, or agentic ADE tools without manual port juggling:
- **Container backend (`lxc` / `nspawn`):** `127.0.0.1:5505` (auto-increments `5506`, `5507`, ... for extra instances)
- **Compat backend (`compat`):** `127.0.0.1:5005` (auto-increments `5006`, `5007`, ...)

```bash
jimdroid adb list
jimdroid adb connect 5505
jimdroid adb disconnect 5505
```
