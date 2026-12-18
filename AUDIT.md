# Dynamic Island — Phase 0 Full Audit

**Date:** 2026-12-19  
**Target repo:** `/home/lalith/dynamic-island` (`HEAD` at `007c2d5`, MIT License)  
**Target environment:** Arch Linux (kernel `7.3.9-arch1-1`), KDE Plasma `6.8.4`, KWin Wayland `6.8.4`, Qt `6.12.1`, `layer-shell-qt 6.8.4-1`, `kconfig 6.33.0-1`, `kirigami 6.33.0-1`, PipeWire `1.6.12-1`, WirePlumber `0.5.21-1`.  
**Hardware:** ASUS Vivobook X1605ZA, `eDP-1` `1920x1200@60.00` (scale `1`), Intel Iris Xe (`8086:46a6`, driver **`i915`**; `xe` module also available).  
**Active system services:** `upower` (active, D-Bus activated), `bluetooth`, `NetworkManager`, `pipewire`/`wireplumber`/`pipewire-pulse`, **`tlp.service`** (enabled/active; **`power-profiles-daemon` is NOT installed**), `/etc/systemd/system/battery-charge-limit.service` (enabled oneshot writing `60` to `/sys/class/power_supply/BAT0/charge_control_end_threshold`).

> **Uncommitted local changes observed:** 17 files modified (`qml/` 14/15 files + `src/islandconfig.{h,cpp}` + `src/main.cpp`). Base `font.pixelSize` values were bumped by **~1.55x** (not 1.3x) and multiplied by `fontScale` (clamped `[0.75, 1.5]`), while chip/row heights remained fixed at 16–22px, causing clipping even at `fontScale = 1.0`. `src/main.cpp` also replaced `qWarning()` with raw `fprintf(stderr, ...)`.

---

## 1. Architecture Map

### Processes & Threads
- **Single process:** `dynamic-island` running a single `QGuiApplication` event loop (`src/main.cpp:33,141`).
- **No worker threads** spawned by project code. All D-Bus calls, file I/O, image decoding, and `QProcess::waitForFinished` calls run on the GUI thread.
- **External long-lived child process:** `parec` (`AudioMonitor`) for `@DEFAULT_MONITOR@` PCM audio spectrum capture.
- **Short-lived child processes:** `pactl`, `wpctl`, `brightnessctl`, `bluetoothctl`, `nmcli`, `kscreen-doctor`, `kcmshell6`, `pkill`, `systemctl`, `loginctl`.

### Layer-Shell Windows (`qml/Island.qml`, `org.kde.layershell`)
1. `win` (main island): `LayerOverlay`, `AnchorTop`, `scope: "dynamic-island"`, dynamic `exclusionZone`, pinned to `screenInfo.primaryScreen` (`wantsToBeOnActiveScreen: false`), `keyboardInteractivity` switches to `OnDemand` only when editing custom hex colors.
2. `trayWindow`: `LayerOverlay`, `AnchorTop | AnchorLeft`, `exclusionZone: -1`, `scope: "dynamic-island-tray"`, `keyboardInteractivity: OnDemand`, full width × `min(screen.height, 720)`.
3. `notificationWindow`: `LayerOverlay`, `AnchorTop | AnchorLeft`, `exclusionZone: -1`, `scope: "dynamic-island-notifications"`, `keyboardInteractivity: OnDemand`, full width × `min(screen.height, 720)`.
4. `clickCatcher`: `LayerTop`, all 4 edges anchored, `scope: "dynamic-island-catcher"`, `KeyboardInteractivityNone`, armed after 120ms to dismiss open panels.

Click-through masking is driven from QML via `IslandScreen::setInputMask()` (`QWindow::setMask(QRegion)`).

### Backend-to-QML State Flow
- `src/main.cpp:40-56` registers **17 C++ types** via `qmlRegisterType` under `org.kde.dynamicisland 1.0` (no singletons). One context property (`hoverToOpen`).
- `qml/Island.qml` instantiates all 17 controllers and passes them down to `ExpandedView.qml`, `TrayPanel.qml`, and `NotificationPanel.qml` via `required property var`. `CollapsedPill.qml` receives primitives/arrays and emits signals.
- Transient UI state (`expanded`, `traySection`, `notificationPanelOpen`, `fullscreenPeek`, `hudActive`, `alertActive`, `hoverSwell`, `quickTimer`) lives in `Island.qml`.
- Config lives at `~/.config/dynamicislandrc` (`[General]`, 19 keys read by `IslandConfig` with live `KConfigWatcher` reload).

### D-Bus Interfaces Exposed
| Bus | Service | Path | Interface / Member | Source |
|---|---|---|---|---|
| Session | `org.kde.DynamicIsland` | `/Fullscreen` | `org.kde.DynamicIsland.Fullscreen.setActive(b)` | `src/fullscreencontroller.cpp:13-62` |
| Session | `org.freedesktop.Notifications` (**fallback only**, after 5s if no owner) | `/org/freedesktop/Notifications` | `Notify`, `CloseNotification`, `GetCapabilities`, `GetServerInformation`, signals `NotificationClosed`, `ActionInvoked` | `src/notificationcontroller.cpp:329-346` |

### D-Bus Interfaces Used
| Bus | Service / Interface | Purpose | Source |
|---|---|---|---|
| Session | `org.freedesktop.DBus.Monitoring.BecomeMonitor` | Passive observation of `org.freedesktop.Notifications` (`Notify`, `CloseNotification`) on a dedicated connection | `src/notificationcontroller.cpp:307-327` |
| Session | `org.freedesktop.Notifications` | `Inhibit`/`UnInhibit` (DND & popup suppression), `Notify` (alerts, Wi-Fi failure) | `notificationcontroller.cpp`, `systemmonitor.cpp`, `networkcontroller.cpp` |
| Session | `org.freedesktop.DBus.Properties` / `/org/mpris/MediaPlayer2` | MPRIS playback, metadata, position, seek, player discovery | `src/mpriscontroller.cpp` |
| Session | `org.kde.StatusNotifierWatcher` / `StatusNotifierItem` / `org.ayatana.StatusNotifierItem` | Tray item listing, icons, `Activate(0, 0)` | `src/statusnotifiercontroller.cpp` |
| Session | `org.kde.kuiserver` / `com.canonical.Unity.LauncherEntry` | KIO job progress percentage | `src/jobprogresscontroller.cpp` |
| Session | `org.kde.KWin` `/Scripting` | Load/run temp JS scripts for fullscreen watching & window focus | `fullscreencontroller.cpp`, `mpriscontroller.cpp`, `notificationcontroller.cpp`, `jobprogresscontroller.cpp` |
| Session | `org.kde.PlasmaShell` | `evaluateScript` (panel dodge/height), `wallpaper(0u)` | `islandconfig.cpp`, `wallpapercolor.cpp` |
| Session | `org.kde.Solid.PowerManagement` | `BrightnessControl`, `Actions.PowerProfile`, `PolicyAgent` | `brightnessmonitor.cpp`, `powercontroller.cpp` |
| Session | `org.kde.ksmserver`, `org.kde.LogoutPrompt`, `org.kde.Shutdown` | Logout / restart / shutdown | `src/sessioncontroller.cpp` |
| System | `org.freedesktop.UPower` (`DisplayDevice`) | Battery state, %, health, time | `systemmonitor.cpp`, `powercontroller.cpp` |
| System | `org.bluez` | Device connect/disconnect & battery alerts | `systemmonitor.cpp` |

---

## 2. Security & Trust

| Area | Location | Status | Finding & Fix |
|---|---|---|---|
| **KWin JS injection + predictable `/tmp` files** | `mpriscontroller.cpp:308-336`, `notificationcontroller.cpp:746-776`, `jobprogresscontroller.cpp:59-90`, `fullscreencontroller.cpp:91-96` | **RISKY (High)** | Writes fixed filenames in world-writable `/tmp` (symlink/TOCTOU risk, never deleted). Worse, only strips `"` and `\` before interpolating untrusted `desktop-entry`/`appName`/MPRIS `DesktopEntry`/LauncherEntry into `var key = "...";` — newlines or `\u2028`/`\u2029` allow arbitrary KWin JS execution. **Fix:** Use `QStandardPaths::RuntimeLocation` + `QTemporaryFile` (`0600`), unload+delete after run, strictly JSON-encode or allowlist `[a-z0-9._-]`. |
| **`sudo` in `install.sh`** | `install.sh` | **RISKY (Medium)** | Runs `sudo` for package installs (unless `--no-deps`) and **unconditionally** runs `sudo install ... /etc/polkit-1/rules.d/50-dynamic-island-wifi-scan.rules` even with `--no-deps`. **Fix:** Default to pure user-level install (`~/.local`, `~/.config`); make polkit rule strictly opt-in with explicit prompt. |
| **Installed binary ownership** | `/home/lalith/.local/bin/dynamic-island` | **RISKY (Medium)** | Currently owned by `root:root` (from a prior privileged install). **Fix:** Clean reinstall under user ownership. |
| **Polkit rule scope** | `packaging/polkit/50-dynamic-island-wifi-scan.rules` | **RISKY (Low–Med)** | Grants `YES` for `org.freedesktop.NetworkManager.wifi.scan` to all `wheel` members without `subject.local` or `subject.active` checks; `uninstall.sh` never removes it. **Fix:** Require `subject.active && subject.local` (or ship as optional docs/script) and remove on uninstall. |
| **PlasmaShell `evaluateScript` mutation** | `src/islandconfig.cpp:163-189` | **RISKY (Medium)** | Silently mutates **all** top Plasma panels to `hiding='dodgewindows'` and `height=34`, and `uninstall.sh` resets all `'dodgewindows'` panels to `'none'` even if set by the user. **Fix:** Make opt-in and snapshot/restore exact previous values. |
| **Notification `BecomeMonitor` + unredacted history** | `src/notificationcontroller.cpp:307-327,545-572` | **RISKY (Medium)** | Stores 30 full notification bodies/icons in memory with no handling of `transient` or `x-kde-passwordManagerHint` hints. **Fix:** Skip password/transient notifications by default; add configurable terminal/app filter list. |
| **Rich-text XSS / HTML unescape** | `src/notificationcontroller.cpp:107-126`, `qml/NotificationPanel.qml:265,275` | **RISKY (Medium)** | Strips `<...>` *before* decoding `&lt;`/`&gt;`, and QML `Text` defaults to `AutoText`. **Fix:** Set `textFormat: Text.PlainText` on all untrusted `Text` items (`summary`, `body`, `appName`, MPRIS/SNI titles). |
| **`pkill -x plasma-shutdown`** | `src/sessioncontroller.cpp:45` | **RISKY (Low–Med)** | Synchronously kills desktop shutdown dialog by name. **Fix:** Rely on `org.kde.LogoutPrompt` / `ksmserver` lifecycle. |
| **Subprocess argument injection** | `networkcontroller.cpp:331-333`, `bluetoothcontroller.cpp:302-315` | **RISKY (Low–Med)** | SSID and BT address passed without `--` separator or regex validation against leading `-`. **Fix:** Validate MAC regex and pass `--` / reject leading `-`. |
| **Instant power actions** | `qml/ExpandedView.qml:263,275,288` | **RISKY (Low–Med)** | Single-click logout/restart/shutdown with no confirmation. **Fix:** Require inline confirm or let `LogoutPrompt` confirm. |
| **Unbounded `file://` & image dims** | `mpriscontroller.cpp:528-534`, `notificationcontroller.cpp:83-98,494-523` | **RISKY (Low)** | External icon/art URLs passed directly to `Image.source` / `QImageReader` with no max dimension cap. **Fix:** Restrict schemes in C++ and cap decoded image dimensions. |
| **Debug screenshot env var** | `src/main.cpp:89,131` | **OK (caveat)** | `DYNAMIC_ISLAND_SCREENSHOT` saves to arbitrary path. Gate behind debug/opt-in flag in release builds. |
| **Network calls** | Entire repo | **OK** | Zero network calls (`QNetwork*`, `http://`, `https://`, `curl`, `wget`) in `src/` or `qml/`. |
| **Clipboard access** | Entire repo | **OK** | Zero clipboard access today. |
| **Window-title access** | `fullscreencontroller.cpp:98-128` | **OK** | Reads only `workspace.activeWindow.fullScreen` and window IDs. |
| **Sysfs backlight write** | `brightnessmonitor.cpp:85` | **OK** | Writes numeric value only to `/sys/class/backlight/*/brightness`. |
| **D-Bus `org.freedesktop.Notifications` ownership** | `notificationcontroller.cpp:329-365` | **OK (improve)** | Uses `BecomeMonitor` first, only claims ownership after 5s if nobody owns it. **Fix:** Make ownership fallback explicitly opt-in (default passive monitor only). |

---

## 3. Maintainability

- **Plasma private QML/C++ modules:** **NONE.** Zero `org.kde.plasma.private.*` imports in QML and zero private Plasma/KF headers in C++.
  - *Non-standard/semi-private IPC to isolate behind interfaces:* `org.kde.kuiserver` + `com.canonical.Unity.LauncherEntry`, `org.kde.KWin /Scripting`, `org.freedesktop.DBus.Monitoring.BecomeMonitor`, `org.kde.PlasmaShell.evaluateScript`.
- **QML imports:** `QtQuick`, `QtQuick.Layouts`, `QtQuick.Window`, `QtQuick.Controls` (only for `ToolTip` in `IconButton.qml`), `QtQuick.Shapes`, `org.kde.kirigami`, `org.kde.layershell`, `org.kde.dynamicisland 1.0`.
- **Build & hygiene gaps:** No `VERSION` in `CMakeLists.txt`, no compiler warning flags (`-Wall -Wextra -Wpedantic`), no `tests/` or CTest, no `qmllint`/`clang-tidy`, no `.github/` CI, no `PKGBUILD`, no `CHANGELOG.md`, `CONTRIBUTING.md`, or `SECURITY.md`.
- **Magic numbers & missing Theme singleton:** Hardcoded colors (`#050507`, `#f5f5f7`, `#f87171`, `#4ade80`, `#f59e0b`, `#ece6c8`), hardcoded `font.pixelSize` across all QML files, hardcoded delays/intervals/panel heights (`34`, `38`, `26`, `700ms`, `2500ms`, `4000ms`, `10000ms`).
- **Duplication:**
  - Spinning album art `Image + Canvas + Timer(40ms)` duplicated in `CollapsedPill.qml` and `ExpandedView.qml`.
  - `runProcess()` helper duplicated in `audiocontroller.cpp`, `bluetoothcontroller.cpp`, `networkcontroller.cpp`.
  - KWin window-focus JS generator duplicated 3× (`mpriscontroller.cpp`, `notificationcontroller.cpp`, `jobprogresscontroller.cpp`), and MPRIS/Notification append timestamps without calling `unloadScript`, **leaking KWin scripts on every click**.
  - `unwrapVariant` and PNG data-URL helpers duplicated across `notificationcontroller.cpp`, `statusnotifiercontroller.cpp`, `mpriscontroller.cpp`.
  - Pill/chip pattern repeated ~10× in `ExpandedView.qml`; `buttonGeometry` duplicated in `TrayBar.qml` & `TraySideBar.qml`.
- **Dead / personal / broken code:**
  - `AudioController::m_raiseMaxVolume` never checked (always clamps to `150`).
  - `VolumeMonitor::runWpctl` and `IslandScreen::attachWindow` unused.
  - `NotificationBell.qml:14` `rimColor` unused.
  - `bluetoothcontroller.cpp:55-57` hardcodes personal device strings (`"studio"`, `"eb700"`, `"ep210"`).
  - `notificationcontroller.cpp:241` hardcodes vendor `"opencode"`.
  - `QProcess::errorOccurred` never connected → `m_busy` / `m_scanning` lock permanently `true` if a CLI binary is missing.
- **Documentation drift:** `README.md` claims `dynamic-island-capture-guard` / `excludeFromCapture = true` is installed, whereas `install.sh:148-154` actively deletes it. Config keys list documents 8 keys vs 19 in `islandconfig.cpp`. `uninstall.sh` misses 3 `/tmp/dynamic-island-*.js` files and the polkit rule.

---

## 4. Performance (Intel Iris Xe, 60 Hz)

- **Idle subprocess storm (~170–250 spawns/min) + ~120+ D-Bus calls/min:**
  - `VolumeMonitor`: `wpctl get-volume` every **700ms** + `wpctl inspect` every 6s (~95 spawns/min).
  - `AudioController`: `pactl -f json list` + `pactl info` every **2.5s** (~48 spawns/min).
  - `BluetoothController`: 1–4 `bluetoothctl` calls every **4s** (~15–60 spawns/min).
  - `NetworkController`: 1–3 `nmcli` calls every **4s** (~15–45 spawns/min), **PLUS an infinite `refresh ↔ rescan` loop** (`networkcontroller.cpp:349-353,374-377`).
  - `MprisController`: `m_timer` (500ms) **never stops** when paused or empty; when empty it calls `refresh()` (`ListNames` + scanning all players) **120×/min**.
  - `PowerController`: redundant 10s polls for `UPower` and `PolicyAgent` (800ms blocking timeout) despite already subscribing to `PropertiesChanged`.
  - `StatusNotifierController`: full blocking `GetAll` sweep every 15s on top of signals.
- **GUI-thread blocking calls:** `kscreen-doctor -o` (`waitForFinished(3000)` × 3 per screen event), `VolumeMonitor::runPactl` (`waitForFinished(1500)` × 2), `AudioMonitor::stopCapture`, sync D-Bus calls across `MprisController`, `StatusNotifierController`, `PowerController`, `NotificationController`, `WallpaperColor` (`QImageReader` on UI thread).
- **QML idle wakeups & Iris Xe rendering:**
  - `CollapsedPill.qml:145-153` runs a **40ms (25 Hz) `Timer` calling `Canvas::requestPaint()` even when nothing is playing**!
  - `CollapsedPill.qml:215-220` runs a 1s clock timer unconditionally even when hidden/suspended.
  - `ExpandedView.qml:185-193` runs a second 40ms `Canvas` timer even when paused.
  - `Image { asynchronous: false; cache: false }` blocks render thread on art URL changes.
  - `AudioMonitor`: `parec` runs whenever `m_active` is true with no silence auto-stop; recomputes `std::cos` Hann window inside inner loop.
  - `WaterdropShape.qml`: uses `Shape.CurveRenderer` (re-tessellates every morph frame; fine on Iris Xe if parked when idle, worth profiling).
  - **Memory leak:** `fullscreencontroller.cpp:103-118` never removes closed windows from `watched[id]`.
- **Rendering when hidden:** Only partially parked (40ms canvas stops after 260ms fade; clock timer, polling timers, and D-Bus sweeps never stop).

---

## 5. UX Bugs

- **Font scaling & clipping (local uncommitted diff):** Base `font.pixelSize` bumped ~1.55× while chip/row heights remained 16–22px; `IconButton`, `Slider`, `ToggleSwitch`, `TextButton` are not passed `fontScale`; `trayWindow`/`notificationWindow` height hardcoded to `720`; input-mask offsets hardcoded.
- **UPower `Device.State` enum mismatch:** `powercontroller.cpp:140-169` maps `2` → `"Not charging"` and `6` → `"Discharging"` (wrong per UPower spec; `2` is `Discharging`).
- **Multi-monitor bugs:** All 4 windows pinned to `primaryScreen` (no Follow Mouse / per-monitor picker); fullscreen on *any* monitor hides the island on the primary; `wallpaper(0u)` hardcoded to screen 0; `line.contains("priority 1")` matches `"priority 10"`; rapid screen changes race `300ms`/`1500ms` timers.
- **Fractional scaling:** Integer `QRect` input mask rounding vs logical geometry; 2D `Canvas` without DPR awareness; `border.width: 1.5`.
- **Top gap / panel alignment:** Hardcodes panel height `34`; destroys user's prior hiding mode on disable.
- **Persistence & locale bugs:** `reserveSpace` marked `CONSTANT` yet mutated; `setHoverToOpen()` ignores `DYNAMIC_ISLAND_NO_HOVER`; `CollapsedPill` hardcodes US 12-hour `"h:mm AP"` / `"ddd, MMM d"`; `quickTimer` state lost on restart; hue picker locks saturation/value so grayscale/pastels can't be chosen.
- **IPC UX gaps:** MPRIS non-active player hijacks focus; `CanSeek == false` overridden when `length > 0`; Bluetooth only shows battery for 1st device; Wi-Fi has no WPA password prompt and rescans while disabled; notification `externalId` uses `replacesId` (`0`) in monitor mode; DND is one-way (ignores Plasma `InhibitedChanged`); KIO copy tracks only 1 job; `StatusNotifier` hardcodes `org.kde.StatusNotifierItem` even for Ayatana items; `VolumeMonitor::setVolume` caps at `100` while UI allows `150`.
- **Desktop file mismatch:** App desktop entry declares `org_kde_plasma_shell` while autostart declares `zwlr_layer_shell_v1`.

---

## 6. Gap Analysis vs. "Dynamic Island for Windows" Reference

| Reference Feature | Status | Current Repo State | Target / Notes |
|---|---|---|---|
| **Core Navigation** | | | |
| Hover to expand | Done | `hoverToOpen` config + `Island.qml` | Keep & fix persistence/env handling |
| Scroll wheel switch dashboards | Partial | Scroll wheel adjusts volume on collapsed pill | Add wheel/swipe tab switching |
| Pagination dots (idle view) | Missing | — | Add in Phase 2 |
| Right-click menu (persisted) | Missing | Middle-click play/pause only | Add context menu; persist all choices to `dynamicislandrc` |
| Hide/show global hotkey | Missing | — | `Ctrl+Alt+D` via `KGlobalAccel` + UI warning |
| Pin open | Missing | Only click-outside dismiss | Add double-click / right-click pin, persisted |
| **Modules** | | | |
| 1. Media Player (MPRIS, art, controls, scrub, spectrum, accent) | Partial | MPRIS, art, controls, scrub, 5-band waveform, accent, player switcher | Add spectrum/progress styles, optional track-change anims, collapsed clock toggle, stop idle canvas |
| 2. Live Lyrics (LRCLIB, inline, BT offset, LRU cache) | Missing | — | Opt-in online module (off by default) |
| 3. Calendar (month grid, locale, accent today) | Missing | Only clock/date text on pill | Add Calendar tab |
| 4. Weather (wttr.in, wind/humidity/feels-like) | Missing | — | Opt-in online module (off by default) |
| 5. Hardware Monitor (CPU/RAM/GPU i915/disk/net, amber/red bars) | Partial | Only net rx/tx in `NetworkController` | Add `/proc`/`/sys` i915/xe monitor, pause when hidden |
| 6. Game/Performance Overlay (+ Wayland FPS if feasible) | Missing | — | Compact metric overlay; document Wayland FPS limit (MangoHud check) |
| 7. Idle View (battery, clock, dots, power profile, charge limit 60/80/95) | Partial | Clock/date + UPower battery; PowerDevil profile UI | **Adapt for `tlp` + fallback to PPD**; user-approved configurable command for `battery-charge-limit` (60/80/95) |
| 8. Privacy Indicators (mic orange, cam green, app name) | Missing | — | Event-driven PipeWire/Pulse + `/dev/video*` |
| 9. Clipboard & Notifications (text/image thumbs, terminal filter, DND) | Partial | Notifications (`BecomeMonitor` + 5s fallback), DND (one-way) | Add clipboard history/thumbs, terminal filter list, two-way DND, password-hint skip |
| 10. File Tray (drag-in shelf, open, drag-out, no copy) | Missing | — | Reference-only shelf |
| 11. Quick Lookup (Ctrl+Alt+Space, Wiktionary/Wiki/dict fallback) | Missing | — | Opt-in online module (off by default), in-memory recents |
| 12. System Flyouts (volume, brightness, kbd backlight, mic mute) | Partial | Volume + brightness HUD, audio device/stream panel | Add kbd backlight + mic mute flyouts; replace polling with PipeWire/WirePlumber events |
| 13. Focus Timer (Pomodoro, stopwatch, hover clock) | Partial | Single countdown timer (lost on restart) | Add Pomodoro, stopwatch, hover clock, persistence |
| 14. Bluetooth/Connectivity (battery, popups, Wi-Fi status) | Partial | BT list/connect (battery 1st device only), Wi-Fi list/connect | All-device batteries, connect/disconnect popups, fix Wi-Fi rescan loop |
| 15. Developer Live Activities (D-Bus API + `dynamic-island-cli` + KIO) | Partial | Single KIO copy progress ring | Add multi-job KIO + D-Bus API + CLI tool |
| **Appearance & Behaviour** | | | |
| Shape styles (Pill, Notch, Plasma) | Partial | Single waterdrop/notch shape | Add Pill, Notch, Plasma rounded styles |
| 8 built-in themes + Porcelain + `#RRGGBBAA` | Partial | 3 modes (`dark`, `wall`, `custom`) + hex | Add Obsidian, Graphite, Slate, Nord, Evergreen, Espresso, Plum, Porcelain + `#RRGGBBAA` |
| Flat material (depth shade, shadow, accent wash) | Partial | Has rim outline + waterdrop curve | Remove rim light/glass highlights/outlined cards |
| Optional KWin backdrop blur + fallback | Missing | — | `KWindowEffects::enableBlurBehind(QWindow*, true)` (Wayland `org_kde_kwin_blur`) |
| Spring animations, 4 styles, speed, target FPS, 0% hidden | Partial | Fixed OutBack/InOutCubic; timers don't park | Add Smooth/Default/Bouncy/Snappy, speed, target FPS, full park when hidden |
| Placement (pos, offset X/Y, topGap, per-monitor, Follow Mouse, fullscreen peek) | Partial | `topGap` + primary screen + fullscreen peek | Add offset X/Y, per-monitor, Follow Mouse, fix multi-monitor fullscreen |
| Font/UI scale, custom font, 12/24h, seconds, date pattern | Partial | Broken 1.55x uncommitted `fontScale` hack | Independent font scale (0.8–2.0x) + UI scale + clock/date options |
| i18n (Qt Linguist, ≥12 languages) | Missing | Hardcoded English strings | Full `qsTr()` / `tr()` scaffolding + translations |
| Settings panel (Modules, Themes, Typography, Shortcuts, Position, Animation) | Partial | 4 sub-tabs inside ExpandedView | Tabbed settings with live preview, a11y, keyboard nav |
| **Packaging & Engineering** | | | |
| User-level install/uninstall, `systemd --user`, PKGBUILD | Partial | `install.sh` uses `sudo` + polkit; uninstall leaves files | Pure user-level install, unit file, PKGBUILD |
| Version, CHANGELOG, CONTRIBUTING, SECURITY, CI, tests | Missing | None | SemVer, docs, unit tests, `qmltestrunner`, Arch GitHub Actions CI, startup compat check |
