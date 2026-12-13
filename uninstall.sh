#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PREFIX="${HOME}/.local"
PURGE_CONFIG=0

usage() {
    cat <<EOF
Usage: $(basename "$0") [options]

Stops and removes Dynamic Island, its desktop/autostart entries, and its
KWin capture-guard script.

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
    systemctl --user stop dynamic-island-live 2>/dev/null || true
    systemctl --user reset-failed dynamic-island-live 2>/dev/null || true
fi
pkill -x dynamic-island 2>/dev/null || true

if command -v gdbus >/dev/null 2>&1; then
    # Restore top Plasma panels back to normal if Dynamic Island aligned them.
    gdbus call --session --dest org.kde.plasmashell --object-path /PlasmaShell \
        --method org.kde.PlasmaShell.evaluateScript \
        "var ps = panels(); for (var i = 0; i < ps.length; i++) { if (ps[i].location === 'top' && ps[i].hiding === 'dodgewindows') { ps[i].hiding = 'none'; } }" \
        >/dev/null 2>&1 || true

    gdbus call --session --dest org.kde.KWin --object-path /Scripting \
        --method org.kde.kwin.Scripting.unloadScript dynamic-island-capture-guard \
        >/dev/null 2>&1 || true
fi

if command -v kwriteconfig6 >/dev/null 2>&1; then
    log "Disabling KWin capture-guard plugin entry"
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
    "${AUTOSTART_FILE}" \
    "/tmp/dynamic-island-exclude.js" \
    "/tmp/dynamic-island-focus.js"

rm -rf "${PREFIX}/share/kwin/scripts/dynamic-island-capture-guard"

RC_FILE="${CONFIG_DIR}/dynamicislandrc"
if [[ $PURGE_CONFIG -eq 1 ]]; then
    rm -f "$RC_FILE"
    log "Removed configuration (${RC_FILE})"
elif [[ -f "$RC_FILE" ]]; then
    log "Kept configuration at ${RC_FILE} (pass --purge-config to remove it)"
fi

log "Dynamic Island uninstalled."
