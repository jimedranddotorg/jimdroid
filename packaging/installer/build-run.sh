#!/usr/bin/env bash
set -euo pipefail

# Builds a self-extracting, Inno-like .run installer for generic GNU/Linux
# without requiring Flatpak, AppImage, or makeself.

BUILD_DIR="${1:-build}"
DIST_DIR="${2:-dist}"
VERSION="${3:-rolling}"
ARCH="${4:-$(uname -m)}"

if [[ ! -x "${BUILD_DIR}/jimdroid" || ! -x "${BUILD_DIR}/jimdroidd" ]]; then
  echo "Error: built binaries not found in '${BUILD_DIR}'. Run 'make build' first." >&2
  exit 1
fi

STAGE="$(mktemp -d)"
trap 'rm -rf "${STAGE}"' EXIT

mkdir -p "${DIST_DIR}"
make install BUILD_DIR="${BUILD_DIR}" PREFIX="" DESTDIR="${STAGE}/payload" >/dev/null

TARBALL="${STAGE}/payload.tar.gz"
tar -C "${STAGE}/payload" -czf "${TARBALL}" .
SHA256="$(sha256sum "${TARBALL}" | awk '{print $1}')"
OUT_RUN="${DIST_DIR}/jimdroid-${VERSION}-${ARCH}.run"

cat > "${OUT_RUN}" <<EOF
#!/usr/bin/env bash
set -euo pipefail

PREFIX="/usr/local"
UNINSTALL=0
VERIFY_ONLY=0
VERSION="${VERSION}"
EXPECTED_SHA256="${SHA256}"

while [[ \$# -gt 0 ]]; do
  case "\$1" in
    --prefix) PREFIX="\$2"; shift 2 ;;
    --uninstall) UNINSTALL=1; shift ;;
    --verify) VERIFY_ONLY=1; shift ;;
    -h|--help)
      echo "Jimdroid \${VERSION} self-extracting installer"
      echo "Usage: \$0 [--prefix <dir>] [--uninstall] [--verify]"
      exit 0
      ;;
    *) echo "Unknown option: \$1" >&2; exit 1 ;;
  esac
done

if (( UNINSTALL )); then
  rm -f "\${PREFIX}/bin/jimdroid" "\${PREFIX}/bin/jimdroidd" "\${PREFIX}/bin/jimdroid-tui" \
        "\${PREFIX}/bin/jimdroid-gtk" "\${PREFIX}/bin/jimdroid-gui" \
        "\${PREFIX}/lib/systemd/system/jimdroidd.service" \
        "\${PREFIX}/share/dbus-1/system.d/org.jimdroid.Container.conf" \
        "\${PREFIX}/share/dbus-1/system-services/org.jimdroid.Container.service" \
        "\${PREFIX}/share/polkit-1/actions/org.jimdroid.Container.policy"
  rm -rf "\${PREFIX}/share/jimdroid"
  echo "Removed Jimdroid from \${PREFIX}"
  exit 0
fi

MARKER_LINE="\$(awk '/^__JIMDROID_PAYLOAD_BELOW__\$/ { print NR + 1; exit 0 }' "\$0")"
ACTUAL_SHA256="\$(tail -n +"\${MARKER_LINE}" "\$0" | sha256sum | awk '{print \$1}')"
if [[ "\${ACTUAL_SHA256}" != "\${EXPECTED_SHA256}" ]]; then
  echo "Error: installer payload checksum mismatch (expected \${EXPECTED_SHA256}, got \${ACTUAL_SHA256})" >&2
  exit 1
fi

if (( VERIFY_ONLY )); then
  echo "OK: Jimdroid \${VERSION} installer payload verified (\${ACTUAL_SHA256})"
  exit 0
fi

mkdir -p "\${PREFIX}"
tail -n +"\${MARKER_LINE}" "\$0" | tar -C "\${PREFIX}" -xzf -
echo "Installed Jimdroid \${VERSION} to \${PREFIX}"
echo "To remove later, run: \$0 --prefix \${PREFIX} --uninstall"
exit 0
__JIMDROID_PAYLOAD_BELOW__
EOF

cat "${TARBALL}" >> "${OUT_RUN}"
chmod +x "${OUT_RUN}"
echo "Created ${OUT_RUN} (sha256: ${SHA256})"
