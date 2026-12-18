# Dynamic Island Usage Guide (`USAGE.md`)

Concise guide to configuring, controlling, and running Dynamic Island v0.2.0 on KDE Plasma 6 (Wayland).

---

## 1. Quick Controls & Global Shortcuts

| Shortcut / Action | Effect |
|---|---|
| `Ctrl+Alt+D` | **Hide / Show Island** (via `KF6::GlobalAccel`). *Warning: once hidden, this hotkey is the only way back.* |
| `Ctrl+Alt+Space` | **Open Quick Lookup** (searches Wiktionary → DictionaryAPI → Wikipedia only when enabled and submitted). |
| Hover (or click if `hoverToOpen` is off) | Expand the collapsed pill. |
| Click outside / `Esc` | Collapse the expanded island or close Quick Lookup. |
| Scroll on collapsed pill | Adjust system volume. |
| Middle-click collapsed pill | Play / pause active MPRIS media player. |

Shortcuts can be customized in **System Settings → Keyboard → Shortcuts → Dynamic Island** (or via the **Shortcuts** tab in `SettingsWindow`).

---

## 2. Settings (`SettingsWindow` & `~/.config/dynamicislandrc`)

Settings live in `~/.config/dynamicislandrc` under `[General]` (plus `[FileTray]` for reference paths) and reload live via `KConfigWatcher`.

### Built-in Themes (`themeId`)

| ID | Label | Kind | Default Accent |
|---|---|---|---|
| `obsidian` | Obsidian (default) | Dark | `#4CC9F0` |
| `graphite` | Graphite | Dark | `#818CF8` |
| `slate` | Slate | Dark | `#38BDF8` |
| `nord` | Nord | Dark | `#88C0D0` |
| `evergreen` | Evergreen | Dark | `#34D399` |
| `espresso` | Espresso | Dark | `#F59E0B` |
| `plum` | Plum | Dark | `#C084FC` |
| `porcelain` | Porcelain | Light | `#2563EB` |

Custom `#RRGGBBAA` / `#RRGGBB` overrides are supported for `customColor`, `customAccent`, and `customTextColor` (plus `Theme` `customBgTop`, `customBgBottom`, `customTextPrimary`, `customTextSecondary`).

### Shape Styles (`shapeStyle`)

| Style | Description |
|---|---|
| `pill` (default) | Floating capsule with configurable `topGap`. |
| `notch` | Flush to the top screen edge (`0` px gap) with concave ear fillets. |
| `plasma` | Rounded floating dock/panel styling matching KDE Plasma. |

### Animation Presets (`animationStyle`)

| Preset | Feel |
|---|---|
| `smooth` | Critically damped, calm no-overshoot morph (`~320ms`). |
| `default` | Mild ease-out / subtle overshoot (`~280ms`). |
| `bouncy` | Expressive spring (`~340ms`). |
| `snappy` | Fast ease-out (`~180ms`). |

Set `animationSpeed` from `0.5×` to `2.0×`, or `0` for instant / reduced motion.

### All Configuration Keys (`[General]`)

| Category | Keys & Defaults |
|---|---|
| **Appearance** | `themeId` (`obsidian`), `shapeStyle` (`pill`), `colorMode` (`0`), `customColor` (`#111115`), `customAccent` (`#ff6b45`), `customTextColor` (`#f5f5f7`), `opacity` (`0.96`), `darkOutline` (`true`), `blurEnabled` (`false`) |
| **Typography & Clock** | `uiScale` (`1.0`, `0.8–1.5`), `fontScale` (`1.0`, `0.8–2.0`), `fontFamily` (system default), `clock24Hour` (`-1` auto / `0` 12h / `1` 24h), `clockShowSeconds` (`false`), `datePattern` (locale default) |
| **Behavior & Position** | `hoverToOpen` (`true`), `pinnedOpen` (`false`), `alignTopPanel` (`false`), `reserveSpace` (`true`), `topGap` (`26`), `animationStyle` (`default`), `animationSpeed` (`1.0`), `targetFps` (`0` = follow display; Wayland caps at compositor refresh rate) |
| **Modules & Tray** | `hudEnabled` (`true`), `timerEnabled` (`true`), `systemAlertsEnabled` (`true`), `trayEnabled` (`true`), `trayDirection` (`0` below / `1` left / `2` right), `notificationsEnabled` (`true`), `notificationDirection` (`0`), `disableNotificationPopups` (`false`), `allowNotificationServerFallback` (`false`) |
| **Power Charge Limit** | `chargeLimitCommand` (empty by default; optional user command with `%1` replaced by `60`, `80`, or `95` — never runs silently) |

### Settings Window Tabs

1. **Modules** — toggle HUD, Timer, System Alerts, Tray, Notifications, Clipboard, Privacy Dots, and opt-in online modules (Lyrics, Weather, Quick Lookup) with explicit privacy disclosures.
2. **Themes** — live island preview, 8 theme chips (including Porcelain), shape picker (`Pill`/`Notch`/`Plasma`), blur toggle, and `#RRGGBBAA` custom hex overrides.
3. **Typography** — independent `uiScale` (`0.8–1.5`) and `fontScale` (`0.8–2.0`) sliders, `fontFamily`, clock 12/24h/auto, seconds toggle, and date pattern.
4. **Shortcuts** — displays `Ctrl+Alt+D` (with "once hidden, this hotkey is the only way back" warning) and `Ctrl+Alt+Space`, plus button to open `kcmshell6 kcm_keys`.
5. **Position** — `topGap`, `alignTopPanel`, `pinnedOpen`, `hoverToOpen`, tray/notification dock direction.
6. **Animation** — `animationStyle` (`Smooth`/`Default`/`Bouncy`/`Snappy`), `animationSpeed` slider, and `targetFps` cap.

---

## 3. `dynamic-island-cli` (Developer Live Activities)

A lightweight CLI (`Qt6::Core` + `Qt6::DBus`) that talks to `org.kde.DynamicIsland` `/Activities` (`org.kde.DynamicIsland.Activities`) over the session bus. Up to 10 concurrent activities are kept; `id` allows `[A-Za-z0-9._:-]` (max 64 chars) and `title`/`icon` are truncated to 120 chars.

```bash
# Push a new determinate activity (progress 0.0..1.0)
dynamic-island-cli push --id build-1 --title "Compiling project" --progress 0.25 --icon utilities-terminal

# Push an indeterminate activity (omit --progress or pass < 0)
dynamic-island-cli push --id deploy --title "Waiting for CI..."

# Update title and/or progress of an existing activity
dynamic-island-cli update --id build-1 --title "Linking binary" --progress 0.85

# Dismiss one activity
dynamic-island-cli dismiss --id build-1

# Clear all active CLI activities
dynamic-island-cli clear
```

Exits `0` on success, or non-zero with a clear `stderr` error if `dynamic-island` is not running or arguments are invalid.

---

## 4. Online-Module Privacy Guarantees

Core Dynamic Island makes **zero outbound network requests**. The three online modules are **strictly opt-in** and **disabled by default**:

- **Lyrics (`lrclib.net`)** — sends track title, artist, album, and duration only when enabled. Caches hits locally under `CacheLocation/lyrics` (LRU, `0/10/25/100 MB`, default `25 MB`, 90-day expiry). Setting cache limit to `0 MB` disables disk caching completely. Never caches misses/errors.
- **Weather (`wttr.in`)** — sends your configured city (or auto-IP if blank) every 30 minutes only while enabled. Timer stops completely when disabled.
- **Quick Lookup (`wiktionary.org` → `dictionaryapi.dev` → `wikipedia.org`)** — sends nothing until you explicitly enable the module **and** submit a search query. Recent searches live **in memory only** and are never written to disk.

Other privacy safeguards:
- **Clipboard history** stores up to 20 items in memory only; image thumbnails are scaled to `160×120` PNG data URLs and never written to disk.
- **Notifications** use passive `BecomeMonitor` observation by default; password-manager (`x-kde-passwordManagerHint`) and transient notifications are excluded from history.
- **Privacy dots** pulse orange (mic, via PipeWire/PulseAudio) and green (camera, via `/dev/video*` handles) and stop animating completely when inactive.

---

## 5. `systemd --user` Service

The user unit is installed to `~/.local/share/systemd/user/dynamic-island.service`:

```bash
# Enable and start at login
systemctl --user enable --now dynamic-island.service

# Check status and logs
systemctl --user status dynamic-island.service
journalctl --user -u dynamic-island.service -f

# Stop and disable
systemctl --user disable --now dynamic-island.service
```

---

## 6. Rollback & Uninstall

To remove Dynamic Island cleanly (leaving Plasma panel settings and user config intact by default):

```bash
./uninstall.sh
# Or also delete ~/.config/dynamicislandrc:
./uninstall.sh --purge-config
```

To roll back to a previous commit (e.g. `main`):

```bash
systemctl --user disable --now dynamic-island.service || true
git checkout main
./install.sh
```

If you previously opted into the optional polkit Wi-Fi scan rule, remove it manually:

```bash
sudo rm -f /etc/polkit-1/rules.d/50-dynamic-island-wifi-scan.rules
```
