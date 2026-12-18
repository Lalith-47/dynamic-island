# Dynamic Island

A standalone floating "Dynamic Island" for KDE Plasma 6 on Wayland.

It is **not** a plasmoid and does not need a panel: it runs as its own
process, draws a layer-shell overlay at the top centre of your primary
display, and starts automatically at login.

![Collapsed island](docs/screenshot-collapsed.jpg)

![Expanded island with notifications](docs/screenshot-expanded.jpg)

![System tray audio panel](docs/screenshot-tray.jpg)

![Appearance settings](docs/screenshot-settings.jpg)

For the codebase audit, clean-room design specification, feature parity matrix, and
user guide, see [AUDIT.md](AUDIT.md), [DESIGN.md](DESIGN.md),
[PARITY.md](PARITY.md), and [USAGE.md](USAGE.md).

## Behaviour

- **Collapsed** — a top-attached notch/pill overlay with a circular album cover,
  configurable date/time formatting (`Theme.formatTime` / `Theme.formatDate`),
  and an audio-reactive waveform. Scroll on the pill to adjust volume, or
  middle-click to play/pause.
- **Hover** — gently swells and springs with a small bounce on contact, then
  smoothly blooms into the compact expanded island when "open on hover" is
  enabled. With "open on hover" disabled, the island opens on click.
- **Click outside** — a transparent full-screen catcher beneath the island
  dismisses it immediately. `Esc` collapses it too.
- **Media** — reads any MPRIS2 player on the session bus (browser YouTube,
  Spotify, VLC, mpv, Elisa…): title, artist, album art (with ambient rim glow
  and click-to-focus window), smooth interpolated progress/seeking, multi-player
  switching, and transport controls.
- **Live Activities (toggleable in Settings → Activities)** — temporary
  Volume/Brightness HUD bar, Quick Timer countdown (`1m`–`25m`), and
  Battery/Charger/Bluetooth status pills.
- **System tray (Settings → Tray)** — five category buttons dock to the
  **below**, **left** or **right** side of the island:
  - **Audio Volume** — output/input devices, per-app streams, mute, sliders,
    and "Raise maximum volume".
  - **Bluetooth** — enable toggle, Connected and Available device lists with
    battery, type, Connect and Disconnect.
  - **Networks** — Wi-Fi toggle, search, connected network with interface and
    live ↓/↑ rates plus Disconnect, and nearby networks to connect to.
  - **Power & Battery** — Power Profile slider (when PowerDevil/PPD is
    available), battery bar and state, battery health/threshold hint, Bluetooth
    battery, manual sleep blocking, and sleep inhibitors list.
  - **Status and Notifications** — Do Not Disturb plus the StatusNotifier icon
    grid (passive notification monitoring by default; server fallback is
    opt-in).
- **Theming & Scaling** — centralized `Theme` singleton (`qml/Theme.qml`) with
  8 built-in themes (`obsidian`, `graphite`, `slate`, `nord`, `evergreen`,
  `espresso`, `plum`, `porcelain`), shape styles (`pill`, `notch`, `plasma`),
  independent `uiScale` (`0.8`–`1.5`) and `fontScale` (`0.8`–`2.0`), custom
  `fontFamily`, clock/date format options, and animation speed/presets.
- **Placement** — follows the primary display chosen in System Settings
  (KScreen priority 1), resolved via `kscreen-doctor`.
- **No overlap** — the collapsed height can be reserved at the top edge
  (`exclusionZone`), so maximized windows do not run underneath the island.
- **Compositor blur (optional)** — links `KF6::WindowSystem` for Wayland blur
  behind the island via `KWindowEffects::enableBlurBehind`.
- **Visible in captures** — the island is a normal layer-shell overlay, so it
  appears in screenshots and screen recordings like any other window.

## Stack

- **UI:** QML (`qml/`), compiled into the binary as a Qt resource, centered
  around `qml/Theme.qml`.
- **Logic:** C++20 Qt 6 / KF6 (`src/`):
  - `CompatCheck` — startup runtime/version/dependency checks
  - `KWinFocusHelper` — secure KWin scripting helper (`RuntimeLocation`, `QTemporaryFile`, sanitized keys)
  - `MprisController` — MPRIS2 discovery, multi-player switching, interpolation, seeking, window focus
  - `AudioMonitor` — 5-band PipeWire/PulseAudio spectrum via `parec`
  - `AudioController` — output/input devices and per-app streams via `pactl -f json`
  - `NetworkController` — Wi-Fi state, nearby networks, rates and connecting via NetworkManager (`nmcli`)
  - `BluetoothController` — adapter power and paired devices via BlueZ (`bluetoothctl`)
  - `PowerController` — battery/health via UPower, profiles and sleep inhibitors via PowerDevil
  - `NotificationController` — passive `BecomeMonitor` notification feed & DND inhibition
  - `StatusNotifierController` — StatusNotifier (tray icon) grid, including pixmap icons
  - `JobProgressController` — KIO / `LauncherEntry` copy progress tracking
  - `FullscreenController` — KWin fullscreen watcher via D-Bus
  - `BrightnessMonitor` — sysfs backlight + PowerDevil D-Bus
  - `SystemMonitor` — UPower & BlueZ alerts + desktop notifications
  - `SessionController` — Plasma Logout/Restart/Shutdown prompts
  - `VolumeMonitor` — `wpctl`, falling back to `pactl`
  - `IslandScreen` — primary screen via KScreen priority & Wayland input masking
  - `IslandConfig` — `~/.config/dynamicislandrc` persistence & live reload
  - `WallpaperColor` — wallpaper colour via Plasma D-Bus

## Requirements

- KDE Plasma 6 on Wayland with KWin (tested against Plasma 6.8.4)
- Qt 6.5+ (Core, Gui, Qml, Quick, DBus; Test optional for unit tests)
- KF6Config & KF6WindowSystem
- LayerShellQt & Kirigami (QML runtime)
- PipeWire or PulseAudio utils for volume controls & spectrum
- NetworkManager (`nmcli`), BlueZ (`bluetoothctl`), UPower, and PowerDevil for
  optional system tray modules (each degrades gracefully when missing)

## Quick install / uninstall

`./install.sh` performs a **pure user-level build and install** into `~/.local`
and `~/.config` with **no `sudo`**:

```bash
./install.sh
```

Optional flags:

- `--install-deps` — install missing system build/runtime packages via `sudo`
  (`pacman`, `dnf`, `apt`, or `zypper`).
- `--install-polkit` — install the optional polkit Wi-Fi scan rule via `sudo`.
- `--no-start` — build and install without launching immediately.
- `--prefix PATH` — override the install prefix (default: `~/.local`).

To remove Dynamic Island (pass `--purge-config` to also remove
`~/.config/dynamicislandrc`):

```bash
./uninstall.sh
```

## Build, test & install manually

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
cmake --install build
```

The install prefix defaults to `~/.local`, so nothing needs root.

Installs (user-level default):

| Path | Contents |
|---|---|
| `~/.local/bin/dynamic-island` | executable |
| `~/.local/share/applications/dynamic-island.desktop` | app launcher |
| `~/.config/autostart/dynamic-island.desktop` | start at login |
| `~/.local/share/systemd/user/dynamic-island.service` | optional `systemd --user` unit |

On Arch Linux, a clean `PKGBUILD` is also provided at
[packaging/PKGBUILD](packaging/PKGBUILD).

## Optional Wi-Fi scanning polkit rule

NetworkManager may require authentication for active Wi-Fi scans initiated by
background/helper processes. By default Dynamic Island does **not** touch
`/etc/polkit-1/rules.d/`.

If you want passwordless Wi-Fi rescans for active local members of the
`wheel` group, opt in explicitly:

```bash
./install.sh --install-polkit
```

The rule (`packaging/polkit/50-dynamic-island-wifi-scan.rules`) requires
`subject.isInGroup("wheel") && subject.local && subject.active`.

## Run

Launch directly or enable the `systemd --user` unit:

```bash
~/.local/bin/dynamic-island
# or
systemctl --user enable --now dynamic-island.service
```

Testing / debug environment variables:

| Variable | Effect |
|---|---|
| `DYNAMIC_ISLAND_EXPANDED=1` | start with the island expanded |
| `DYNAMIC_ISLAND_NO_HOVER=1` | disable hover-to-open (click still opens) |
| `DYNAMIC_ISLAND_SCREENSHOT=/path/out.png` | grab the island surface and quit |
| `DYNAMIC_ISLAND_PAGE=0..3` | page to show for the screenshot (0 media, 1 timer, 2 settings, 3 tray) |
| `DYNAMIC_ISLAND_SETTINGS_TAB=0..1` | settings tab for the screenshot |
| `DYNAMIC_ISLAND_TRAY_SECTION=1..5` | open tray panel section (audio, Bluetooth, Wi-Fi, power, status) |
| `DYNAMIC_ISLAND_TRAY_DIRECTION=0..2` | button dock side for the screenshot (0 below, 1 left, 2 right) |
| `DYNAMIC_ISLAND_SCREENSHOT_TARGET=tray` | grab the tray panel window instead of the island |

## Configuration

Settings are stored in `~/.config/dynamicislandrc` under `[General]`, including
theme/appearance (`themeId`, `shapeStyle`, `colorMode`, `customColor`,
`customAccent`, `customTextColor`, `opacity`, `darkOutline`, `blurEnabled`),
scaling & typography (`uiScale`, `fontScale`, `fontFamily`, `clock24Hour`,
`clockShowSeconds`, `datePattern`), behavior (`hoverToOpen`, `pinnedOpen`,
`alignTopPanel`, `reserveSpace`, `topGap`, `animationStyle`, `animationSpeed`,
`targetFps`), and modules (`hudEnabled`, `timerEnabled`, `systemAlertsEnabled`,
`trayEnabled`, `trayDirection`, `notificationsEnabled`,
`notificationDirection`, `disableNotificationPopups`,
`allowNotificationServerFallback`).

## v0.2.0 Feature Matrix

| Feature | Status | Why / Notes |
|---|---|---|
| **Core overlay, 8 themes + Porcelain, custom `#RRGGBBAA`, `Pill`/`Notch`/`Plasma` shapes** | done | Flat-material `Theme.qml` singleton on `LayerShellQt`. |
| **Independent `uiScale` / `fontScale`, fonts, clock/date, animation presets** | done | Persisted in `~/.config/dynamicislandrc` with live reload. |
| **Global shortcuts (`Ctrl+Alt+D` hide/show, `Ctrl+Alt+Space` Quick Lookup)** | done | Via `KF6::GlobalAccel` (`HotkeyController`). |
| **MPRIS2 media, progress/seeking, ambient art glow, 5-bar waveform** | done | `MprisController`, `AudioMonitor`, `KWinFocusHelper`. |
| **Calendar, Hardware monitor (`i915`/`xe`), File Tray, Clipboard, Privacy dots** | done | Event-driven clipboard with in-memory thumbnails; ref-only file tray. |
| **Lyrics (`lrclib.net`), Weather (`wttr.in`), Quick Lookup** | done | Strictly **opt-in (OFF by default)**; zero network traffic while disabled. |
| **Developer Live Activities D-Bus + `dynamic-island-cli`** | done | `org.kde.DynamicIsland` `/Activities` (`push`, `update`, `dismiss`, `clear`). |
| **System tray (Audio, BT, Wi-Fi, Power/`tlp`/PPD, StatusNotifier)** | done | Graceful degradation when optional services are missing. |
| **Notifications feed & DND** | done | Passive `BecomeMonitor` default; server fallback opt-in. |
| **Standalone `SettingsWindow` (6 tabs + live preview)** | done | Alongside compact `ExpandedView` tabs. |
| **Backdrop blur / Acrylic** | partial | KWin `org_kde_kwin_blur` (`KWindowEffects::enableBlurBehind`), not Windows DWM acrylic. |
| **Target FPS setting** | partial | Wayland compositor-paced (`60 Hz` on `eDP-1`); acts as a cap only. |
| **Battery charge limit (`60 / 80 / 95`)** | partial | Reads `BAT0`/`BAT1`; writing requires user-configured `chargeLimitCommand` (no silent `sudo`). |
| **12-locale i18n `.ts` scaffolding** | partial | Qt Linguist files under `translations/`; runtime loader pending. |
| **Shazam / audio fingerprinting** | skipped | Unofficial/undocumented API; omitted for reliability and ToS. |
| **Steam game cover fetching** | skipped | External scraping/API outside core desktop scope. |
| **Windows-specific APIs (DWM, WinRT, `SetWindowDisplayAffinity`)** | skipped | Not applicable on KDE Plasma 6 / Wayland; island stays visible in captures. |

See [PARITY.md](PARITY.md) for full details.

## Developer CLI (`dynamic-island-cli`)

Push, update, or dismiss Live Activities from any script or terminal:

```bash
dynamic-island-cli push --id build --title "Compiling" --progress 0.4 --icon utilities-terminal
dynamic-island-cli update --id build --title "Linking" --progress 0.85
dynamic-island-cli dismiss --id build
dynamic-island-cli clear
```

## Documentation

- [AUDIT.md](AUDIT.md) — Phase 0 full codebase & environment audit
- [DESIGN.md](DESIGN.md) — Clean-room design specification
- [PARITY.md](PARITY.md) — Feature-by-feature parity matrix vs. Windhawk v1.5.0
- [USAGE.md](USAGE.md) — Settings, themes, shortcuts, CLI, privacy, systemd & rollback guide
- [DECISIONS.md](DECISIONS.md) — Autonomous engineering decisions and rationale
- [CREDITS.md](CREDITS.md) — Upstream attributions and licenses
- [CHANGELOG.md](CHANGELOG.md) — Release notes
- [CONTRIBUTING.md](CONTRIBUTING.md) — Build, test, style, and PR guidelines
- [SECURITY.md](SECURITY.md) — Threat model and vulnerability reporting
