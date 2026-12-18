# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.2.0] - 2026-12-19

### Added
- Project versioning (`0.2.0`) and strict GCC/Clang warnings (`-Wall -Wextra -Wpedantic`) in `CMakeLists.txt`.
- `KF6::WindowSystem` dependency for compositor blur hooks (`KWindowEffects::enableBlurBehind`).
- Shared `KWinFocusHelper` (`src/kwinfocushelper.{h,cpp}`) and runtime `CompatCheck` (`src/compatcheck.{h,cpp}`).
- Centralized `qml/Theme.qml` singleton with 8 built-in themes (`obsidian`, `graphite`, `slate`, `nord`, `evergreen`, `espresso`, `plum`, `porcelain`), independent `uiScale` and `fontScale`, shape presets, clock/date helpers, and animation presets.
- Optional `BUILD_TESTING` CMake option with `Qt6::Test` unit tests (`tests/test_core.cpp`) and `qmltestrunner` smoke tests (`tests/tst_theme.qml`).
- `systemd --user` service unit (`packaging/dynamic-island.service`).
- Arch Linux `packaging/PKGBUILD`.
- GitHub Actions CI workflow (`.github/workflows/ci.yml`) running Arch Linux build, `ctest`, `qmltestrunner`, `qmllint`, and `clang-tidy`.
- `CHANGELOG.md`, `CONTRIBUTING.md`, `SECURITY.md`, `PARITY.md`, `USAGE.md`, `DECISIONS.md`, and `CREDITS.md`.
- **Phase 2 modular backends (all opt-in online modules OFF by default):**
  - `LyricsController` (`lrclib.net`, LRC parser, BT/general sync offsets, SHA-256 LRU disk cache `0/10/25/100 MB`).
  - `WeatherController` (`wttr.in`, current conditions + 6 upcoming 3-hour slots, 30-min timer active only when enabled).
  - `QuickLookupController` (Wiktionary → DictionaryAPI → Wikipedia fallback; in-memory recents only).
  - `ClipboardController` (event-driven `QClipboard::dataChanged()`, 20-item cap, in-memory `160×120` PNG image thumbnails).
  - `FileTrayController` (reference-only shelf persisted to `dynamicislandrc` `[FileTray]`).
  - `HardwareMonitor` (`/proc/stat`, `/meminfo`, `QStorageInfo`, `/sys/class/net`, Intel `i915`/`xe` DRM metrics).
  - `PrivacyMonitor` (PipeWire/PulseAudio `source-outputs` mic dot + `/dev/video*` camera dot).
  - `LiveActivityController` (`org.kde.DynamicIsland` `/Activities` D-Bus interface) and standalone `dynamic-island-cli` (`push`, `update`, `dismiss`, `clear`).
  - `HotkeyController` (`KF6::GlobalAccel` shortcuts: `Ctrl+Alt+D` hide/show, `Ctrl+Alt+Space` Quick Lookup).
  - `PowerController` `chargeLimitThreshold` (`BAT0`/`BAT1`), `tlpActive` detection, and opt-in `chargeLimitCommand`.
- **Phase 2 Theme-driven QML views:** `CalendarView.qml`, `WeatherView.qml`, `HardwareView.qml`, `LyricsView.qml`, `FileTrayView.qml`, `QuickLookupView.qml`, `PrivacyDots.qml`, `LiveActivitiesView.qml`, and standalone `SettingsWindow.qml` (6 tabs with live preview).
- Qt Linguist `.ts` translation scaffolding for 12 locales under `translations/`.

### v0.2.0 Parity Summary
- **done:** Floating Wayland overlay, 8 themes + Porcelain + custom hex, `Pill`/`Notch`/`Plasma` shapes, `uiScale`/`fontScale`, clock/date options, animation presets, `Ctrl+Alt+D`/`Ctrl+Alt+Space` hotkeys, MPRIS2 + waveform, opt-in Lyrics/Weather/Quick Lookup, Calendar, Hardware monitor, File Tray, Clipboard history, Privacy dots, Live Activities + `dynamic-island-cli`, System Tray (Audio/BT/Wi-Fi/Power/Status), passive `BecomeMonitor` notifications, standalone `SettingsWindow`.
- **partial:** KWin `org_kde_kwin_blur` (vs DWM acrylic), compositor-paced `targetFps` cap on Wayland, user-configured `chargeLimitCommand` for `BAT0`/`BAT1` charge limits, `.ts` translation scaffolding (runtime wire-up pending).
- **skipped:** Unofficial Shazam API, Steam game cover fetching, Windows-only APIs (DWM, WinRT, `SetWindowDisplayAffinity`).

See [PARITY.md](PARITY.md) for the full feature-by-feature matrix.

### Changed
- `install.sh` now defaults to a pure user-level build and install (`~/.local`, `~/.config`) with **no silent `sudo`**. Installing system packages requires `--install-deps`, and installing the optional polkit Wi-Fi scan rule requires `--install-polkit`.
- `uninstall.sh` removes the `systemd --user` unit and all `/tmp/dynamic-island-*.js` leftovers, leaves Plasma panel hiding modes untouched, and prints instructions to remove the optional polkit rule if present.
- `packaging/polkit/50-dynamic-island-wifi-scan.rules` now requires `subject.local && subject.active`.
- `packaging/dynamic-island.desktop.in` now declares `X-KDE-Wayland-Interfaces=zwlr_layer_shell_v1` to match the autostart entry.
- `CMakeLists.txt` respects `CMAKE_INSTALL_PREFIX` / `DESTDIR` for staged and system-wide installs.
- `README.md` updated to remove stale `capture-guard` / `excludeFromCapture` claims, document Phase 1 capabilities, and link `AUDIT.md` and `DESIGN.md`.

### Security
- Eliminated unconditional `sudo` and privileged polkit installation in `install.sh`.
- Hardened optional polkit Wi-Fi scan rule to require active local sessions.
- Replaced predictable `/tmp` KWin JS script generation and unsafe string interpolation with `KWinFocusHelper` (`RuntimeLocation`, `QTemporaryFile`, strict sanitization).
- Added `textFormat: Text.PlainText` to untrusted notification/media/tray text bindings in QML.
