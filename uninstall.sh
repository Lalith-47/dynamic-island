#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PREFIX="${HOME}/.local"
PURGE_CONFIG=0

usage() {
    cat <<EOF
Usage: $(basename "$0") [options]

Stops and removes Dynamic Island, its desktop/autostart entries, its
systemd user unit, and temporary KWin helper scripts.

Options:
  --prefix PATH    Install prefix used during install (default: \$HOME/.local)
  --purge-config   Also delete ~/.config/dynamicislandrc
  -h, --help       Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --prefix)
            PREFIX="${2:?Missing path for --prefix}"
            shift 2
            ;;
        --purge-config)
            PURGE_CONFIG=1
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Unknown option: $1" >&2
            usage
            exit 1
            ;;
    esac
done

log() {
    printf '\033[1;34m==>\033[0m %s\n' "$*"
}

log "Stopping any running Dynamic Island instance"
if command -v systemctl >/dev/null 2>&1; then
    systemctl --user disable --now dynamic-island.service 2>/dev/null || true
    systemctl --user stop dynamic-island-live 2>/dev/null || true
    systemctl --user reset-failed dynamic-island.service dynamic-island-live 2>/dev/null || true
fi
pkill -x dynamic-island 2>/dev/null || true

if command -v gdbus >/dev/null 2>&1; then
    gdbus call --session --dest org.kde.KWin --object-path /Scripting \
        --method org.kde.kwin.Scripting.unloadScript dynamic-island-capture-guard \
        >/dev/null 2>&1 || true
fi

if command -v kwriteconfig6 >/dev/null 2>&1; then
    kwriteconfig6 --file kwinrc --group Plugins \
        --key dynamic-island-capture-guardEnabled --delete --notify 2>/dev/null || true
fi

CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}"
AUTOSTART_FILE="${CONFIG_DIR}/autostart/dynamic-island.desktop"

log "Removing installed files"
if [[ -f "${SCRIPT_DIR}/build/install_manifest.txt" ]]; then
    while IFS= read -r file; do
        [[ -n "$file" && -e "$file" ]] && rm -f "$file"
    done < "${SCRIPT_DIR}/build/install_manifest.txt"
fi

rm -f \
    "${PREFIX}/bin/dynamic-island" \
    "${PREFIX}/share/applications/dynamic-island.desktop" \
    "${PREFIX}/share/systemd/user/dynamic-island.service" \
    "${PREFIX}/lib/systemd/user/dynamic-island.service" \
    "${AUTOSTART_FILE}" \
    /tmp/dynamic-island-*.js

rm -rf "${PREFIX}/share/kwin/scripts/dynamic-island-capture-guard"

if command -v systemctl >/dev/null 2>&1; then
    systemctl --user daemon-reload 2>/dev/null || true
fi

RC_FILE="${CONFIG_DIR}/dynamicislandrc"
if [[ $PURGE_CONFIG -eq 1 ]]; then
    rm -f "$RC_FILE"
    log "Removed configuration (${RC_FILE})"
elif [[ -f "$RC_FILE" ]]; then
    log "Kept configuration at ${RC_FILE} (pass --purge-config to remove it)"
fi

if [[ -e /etc/polkit-1/rules.d/50-dynamic-island-wifi-scan.rules ]]; then
    log "Optional polkit rule is still installed. To remove it manually, run:"
    echo "  sudo rm -f /etc/polkit-1/rules.d/50-dynamic-island-wifi-scan.rules"
fi

log "Note: Plasma panel hiding settings were left untouched to preserve your manual preferences."
log "Dynamic Island uninstalled."
