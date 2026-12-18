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
- `CHANGELOG.md`, `CONTRIBUTING.md`, and `SECURITY.md`.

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
