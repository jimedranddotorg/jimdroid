# App Management & Snapshots

## APK Workflow
```bash
jimdroid apk inspect app.apk
jimdroid apk install app.apk --mode compat --instance default
jimdroid apk list --mode compat --instance default
jimdroid apk rm app --mode compat --instance default
```

## Desktop Integration
Installed compat apps automatically generate XDG `.desktop` entries with app-settings actions under `~/.local/share/applications/jimdroid-*.desktop`.

## OverlayFS Snapshots & Cloning
Create instant rollback points before testing APKs across Android API levels:
```bash
jimdroid snapshot create dev1 clean-state
jimdroid snapshot list dev1
jimdroid snapshot restore dev1 clean-state
jimdroid snapshot clone dev1 dev2
jimdroid snapshot rm dev1 clean-state
```
