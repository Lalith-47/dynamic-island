# Feature Parity Matrix (`PARITY.md`)

Comparison of **Dynamic Island for Linux v0.2.0** (KDE Plasma 6 / Wayland) against the **Windhawk Dynamic Island for Windows v1.5.0** public feature reference.

Status legend:
- **done** — implemented cleanly for Linux / Wayland.
- **partial** — implemented with documented Linux/Wayland platform differences or opt-in scope.
- **skipped** — intentionally omitted due to OS incompatibility, unofficial APIs, or privacy/security policy.

| Feature | Status | Notes / Linux & Wayland Difference |
|---|---|---|
| **Core floating pill / notch overlay** | done | Standalone `LayerShellQt` (`zwlr_layer_shell_v1`) overlay with click-through masking and `exclusionZone`. |
| **8 built-in themes + Porcelain (light)** | done | `obsidian`, `graphite`, `slate`, `nord`, `evergreen`, `espresso`, `plum`, `porcelain` via `qml/Theme.qml`. |
| **Custom `#RRGGBBAA` palette overrides** | done | Supports hex overrides for backgrounds, text, and accent in `SettingsWindow` and `dynamicislandrc`. |
| **Shape styles (`Pill` / `Notch` / `Plasma`)** | done | Flat-material shapes via `Theme.qml` / `WaterdropShape.qml`. |
| **Backdrop blur / Acrylic** | partial | Uses KWin Wayland `org_kde_kwin_blur` (`KWindowEffects::enableBlurBehind`) instead of Windows DWM acrylic; falls back cleanly to translucent fill when disabled/unsupported. |
| **Independent `uiScale` & `fontScale`** | done | `uiScale` (`0.8–1.5`) and `fontScale` (`0.8–2.0`) prevent clipped text across DPI/accessibility settings. |
| **Custom font & clock/date formatting** | done | `fontFamily`, `clock24Hour` (`auto`/`12h`/`24h`), `clockShowSeconds`, `datePattern`. |
| **Animation presets & speed** | done | `Smooth`, `Default`, `Bouncy`, `Snappy`, speed `0.5×–2.0×`, `0` instant/reduced motion. |
| **Custom target FPS** | partial | Wayland clients are compositor-paced (`60 Hz` on `eDP-1`); `targetFps` acts as an upper cap and cannot force a higher refresh rate than the compositor provides. |
| **Global hide/show hotkey (`Ctrl+Alt+D`)** | done | Native Wayland `KF6::GlobalAccel` shortcut (`HotkeyController`); warns user that hotkey is the only way back once hidden. |
| **Quick Lookup global hotkey (`Ctrl+Alt+Space`)** | done | Opens `QuickLookupView` via `KF6::GlobalAccel`. |
| **MPRIS2 media player, art & waveform** | done | Multi-player switching, interpolated seeking, ambient album-art glow, click-to-focus via `KWinFocusHelper`, 5-bar `parec` spectrum. |
| **Synced lyrics (LRCLIB)** | done | **Opt-in (OFF by default).** Queries `lrclib.net` with LRC timestamp parsing, BT/general sync offset, and LRU disk cache (`0/10/25/100 MB`, 90-day expiry). |
| **Calendar month grid** | done | `CalendarView.qml`: 6×7 grid, locale weekday names & first-day override, today highlight. |
| **Weather forecast (wttr.in)** | done | **Opt-in (OFF by default).** Current conditions + 6 upcoming 3-hour slots; 30-min timer runs only while enabled. |
| **Hardware monitor (CPU/RAM/GPU/Disk/Net)** | done | Reads `/proc/stat`, `/proc/meminfo`, `/sys/class/net`, `QStorageInfo`, and Intel `i915`/`xe` DRM metrics (graceful N/A if unavailable). Amber >75%, red >90%, plus compact overlay mode. |
| **File Tray shelf** | done | Reference-only `DropArea` shelf (`FileTrayController`); stores paths in `dynamicislandrc` `[FileTray]`, never copies files. |
| **Quick Lookup dictionary / wiki** | done | **Opt-in (OFF by default).** Wiktionary → DictionaryAPI → Wikipedia fallback; sends nothing until `search()` is called; in-memory recents only. |
| **Clipboard history** | done | Event-driven (`QClipboard::dataChanged()`), caps at 20 items, deduplicates consecutive copies, in-memory `160×120` PNG image thumbnails (never written to disk). |
| **Privacy indicator dots (mic / camera)** | done | Orange pulsing mic dot (PipeWire/PulseAudio `source-outputs`) and green pulsing camera dot (`/dev/video*` handles), with optional app name tooltip; stops animations when inactive. |
| **Live Activities (timer, HUD, alerts)** | done | Volume/Brightness HUD, Quick Timer (`1m–25m`), UPower/BlueZ alerts, KIO copy progress. |
| **Developer Live Activities D-Bus + CLI** | done | `org.kde.DynamicIsland` `/Activities` + standalone `dynamic-island-cli` (`push`, `update`, `dismiss`, `clear`). |
| **System tray panel** | done | Audio (PipeWire/PulseAudio), Bluetooth (BlueZ), Wi-Fi (NetworkManager), Power (UPower + `tlp` / PPD), StatusNotifier icon grid. |
| **Battery charge limit (`60 / 80 / 95`)** | partial | Reads `BAT0`/`BAT1` `charge_control_end_threshold`. Writing requires root, so `applyChargeLimit()` invokes a user-configured `chargeLimitCommand` only — never silent `sudo`. |
| **Notifications feed & DND** | done | Passive `BecomeMonitor` by default; server fallback strictly opt-in; filters password-manager and transient hints; `Text.PlainText` rendering. |
| **Standalone Settings window** | done | `SettingsWindow.qml` (`640×500` scaled) with 6 tabs (`Modules`, `Themes`, `Typography`, `Shortcuts`, `Position`, `Animation`) and live preview. |
| **i18n translation scaffolding** | partial | 12 Qt Linguist `.ts` files created under `translations/` covering core UI labels; full runtime translation loading/wire-up pending. |
| **Shazam / audio fingerprinting** | skipped | Relies on unofficial/undocumented Shazam endpoints; omitted for reliability and terms-of-service compliance. |
| **Steam game cover fetching** | skipped | Requires external scraping/API calls outside core desktop scope; omitted to keep privacy footprint minimal. |
| **Windows-specific APIs (DWM, WinRT, Explorer hooks, `SetWindowDisplayAffinity`)** | skipped | No equivalent or intentionally excluded on KDE Plasma 6 / Wayland; island stays visible in captures by design. |
