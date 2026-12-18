#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PREFIX="${HOME}/.local"
INSTALL_DEPS=0
INSTALL_POLKIT=0
START_AFTER=1

usage() {
    cat <<EOF
Usage: $(basename "$0") [options]

Builds and installs Dynamic Island for KDE Plasma 6 (Wayland).
By default this performs a pure user-level install to \$HOME/.local and
\$HOME/.config without running sudo or modifying system directories.

Options:
  --prefix PATH      Install prefix (default: \$HOME/.local)
  --install-deps     Install system build/runtime dependencies via sudo
  --no-deps          Deprecated no-op (dependency install is now opt-in)
  --install-polkit   Install optional polkit Wi-Fi scan rule via sudo
  --no-start         Do not launch Dynamic Island after installing
  -h, --help         Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --prefix)
            PREFIX="${2:?Missing path for --prefix}"
            shift 2
            ;;
        --install-deps)
            INSTALL_DEPS=1
            shift
            ;;
        --no-deps)
            INSTALL_DEPS=0
            shift
            ;;
        --install-polkit)
            INSTALL_POLKIT=1
            shift
            ;;
        --no-start)
            START_AFTER=0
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

warn() {
    printf '\033[1;33mWarning:\033[0m %s\n' "$*" >&2
}

install_dependencies() {
    if command -v pacman >/dev/null 2>&1; then
        log "Detected pacman (Arch / CachyOS / EndeavourOS / Manjaro)"
        sudo pacman -S --needed \
            cmake ninja gcc extra-cmake-modules \
            qt6-base qt6-declarative \
            kconfig kwindowsystem layer-shell-qt kirigami \
            pipewire-pulse wireplumber
    elif command -v dnf >/dev/null 2>&1; then
        log "Detected dnf (Fedora / Nobara)"
        sudo dnf install \
            cmake ninja-build gcc-c++ extra-cmake-modules \
            qt6-qtbase-devel qt6-qtdeclarative-devel \
            kf6-kconfig-devel kf6-kwindowsystem-devel layer-shell-qt-devel kf6-kirigami \
            pipewire-utils pulseaudio-utils wireplumber
    elif command -v apt-get >/dev/null 2>&1; then
        log "Detected apt (Ubuntu / Kubuntu / KDE Neon / Debian)"
        sudo apt-get update

        local layer_pkg="layer-shell-qt-dev"
        if ! apt-cache show layer-shell-qt-dev >/dev/null 2>&1; then
            if apt-cache show liblayershellqtinterface-dev >/dev/null 2>&1; then
                layer_pkg="liblayershellqtinterface-dev"
            else
                warn "Could not find Plasma 6 LayerShellQt dev package (KDE Plasma 6 / Kubuntu 24.10+ is required)."
                exit 1
            fi
        fi

        local kirigami_pkg="qml6-module-org-kde-kirigami"
        if ! apt-cache show "$kirigami_pkg" >/dev/null 2>&1 && apt-cache show qml6-module-org-kde-kirigami2 >/dev/null 2>&1; then
            kirigami_pkg="qml6-module-org-kde-kirigami2"
        fi

        local extra_pkgs=()
        for pkg in qml6-module-qtquick-shapes qml6-module-qtquick-layouts qml6-module-qtquick-window; do
            if apt-cache show "$pkg" >/dev/null 2>&1; then
                extra_pkgs+=("$pkg")
            fi
        done

        sudo apt-get install \
            cmake ninja-build extra-cmake-modules g++ \
            qt6-base-dev qt6-declarative-dev \
            libkf6config-dev libkf6windowsystem-dev "$layer_pkg" "$kirigami_pkg" \
            pulseaudio-utils wireplumber \
            "${extra_pkgs[@]}"
    elif command -v zypper >/dev/null 2>&1; then
        log "Detected zypper (openSUSE)"
        sudo zypper install \
            cmake ninja gcc-c++ extra-cmake-modules \
            qt6-base-devel qt6-qtdeclarative-devel \
            kf6-kconfig-devel kf6-kwindowsystem-devel layer-shell-qt6-devel kf6-kirigami-imports \
            pulseaudio-utils wireplumber
    else
        warn "Unsupported package manager. Install Qt6 (Core, Gui, Qml, Quick, DBus, Shapes), KF6Config, KF6WindowSystem, LayerShellQt6, Kirigami6, ECM, CMake, C++20 compiler, and PipeWire/PulseAudio utils manually, then re-run ./install.sh."
        exit 1
    fi
}

if [[ "${XDG_SESSION_TYPE:-}" != "wayland" ]]; then
    warn "Current session is '${XDG_SESSION_TYPE:-unknown}'. Dynamic Island requires a KDE Plasma 6 Wayland session at runtime."
fi

if [[ $INSTALL_DEPS -eq 1 ]]; then
    log "Installing system dependencies (--install-deps)"
    install_dependencies
else
    log "User-level install (pass --install-deps to install missing system packages via sudo)"
fi

log "Configuring Dynamic Island (prefix: ${PREFIX})"
cmake -S "$SCRIPT_DIR" -B "$SCRIPT_DIR/build" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX"

log "Building Dynamic Island"
cmake --build "$SCRIPT_DIR/build" -j"$(nproc)"

log "Installing Dynamic Island"
cmake --install "$SCRIPT_DIR/build"

if [[ $INSTALL_POLKIT -eq 1 ]]; then
    if [[ -f "$SCRIPT_DIR/packaging/polkit/50-dynamic-island-wifi-scan.rules" \
          && -d /etc/polkit-1/rules.d ]]; then
        log "Installing optional polkit Wi-Fi scan rule (--install-polkit)"
        cat <<'EOF'
This installs /etc/polkit-1/rules.d/50-dynamic-island-wifi-scan.rules, allowing
active local members of the 'wheel' group to trigger NetworkManager Wi-Fi scans
without a password prompt. You can remove it later with:
  sudo rm -f /etc/polkit-1/rules.d/50-dynamic-island-wifi-scan.rules
EOF
        sudo install -D -m 0644 \
            "$SCRIPT_DIR/packaging/polkit/50-dynamic-island-wifi-scan.rules" \
            /etc/polkit-1/rules.d/50-dynamic-island-wifi-scan.rules
    else
        warn "Polkit rules directory (/etc/polkit-1/rules.d) or rule file not found; skipping."
    fi
else
    log "Skipping optional polkit Wi-Fi scan rule (pass --install-polkit to install it via sudo)"
fi

# Clean up any legacy KWin capture-guard script from older releases.
if command -v kwriteconfig6 >/dev/null 2>&1; then
    kwriteconfig6 --file kwinrc --group Plugins \
        --key dynamic-island-capture-guardEnabled false --notify || true
fi
rm -rf "${HOME}/.local/share/kwin/scripts/dynamic-island-capture-guard"

BIN_PATH="${PREFIX}/bin/dynamic-island"

if [[ $START_AFTER -eq 1 && "${XDG_SESSION_TYPE:-}" == "wayland" ]]; then
    log "Starting Dynamic Island"
    if command -v systemctl >/dev/null 2>&1; then
        systemctl --user daemon-reload 2>/dev/null || true
        systemctl --user stop dynamic-island.service dynamic-island-live 2>/dev/null || true
    fi
    pkill -x dynamic-island 2>/dev/null || true
    sleep 0.3

    if command -v systemd-run >/dev/null 2>&1; then
        systemctl --user reset-failed dynamic-island-live 2>/dev/null || true
        systemd-run --user --unit=dynamic-island-live "$BIN_PATH" >/dev/null
    else
        nohup "$BIN_PATH" >/dev/null 2>&1 &
        disown || true
    fi
    log "Dynamic Island is now running (${BIN_PATH})"
else
    log "Installed to ${BIN_PATH}. Launch it from your app menu, systemd --user, or run: ${BIN_PATH}"
fi
