# Contributing

Thank you for contributing to Dynamic Island for KDE Plasma 6 (Wayland).

## Building

A standard user-level build requires no `sudo`:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
```

To install into `~/.local` and `~/.config`:

```bash
./install.sh --no-start
```

If you need system build dependencies installed automatically on Arch, Fedora, Ubuntu/Kubuntu/KDE Neon, or openSUSE, pass `--install-deps`.

## Testing & Linting

Run the unit and QML smoke tests before opening a pull request:

```bash
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

Check QML files for syntax and binding warnings:

```bash
qmllint qml/*.qml
```

When `compile_commands.json` is generated (`-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`), you can also run `clang-tidy` on modified C++ files.

## Coding Style

- **C++20**: Compiled with `-Wall -Wextra -Wpedantic` on GCC and Clang. Keep project code warning-free.
  - Prefer Qt logging (`qInfo()`, `qWarning()`, `qCritical()`) over raw `fprintf`/`std::cerr`.
  - Keep subprocess calls asynchronous and connect `QProcess::errorOccurred` so busy flags never stick.
  - Never interpolate untrusted strings into shell commands or KWin JS scripts.
  - Use `KWinFocusHelper` for KWin script generation (`RuntimeLocation` + `QTemporaryFile` + sanitized keys).
- **QML**:
  - Use `Theme` (`qml/Theme.qml`) for colors, spacing (`Theme.s(px)`), font sizes (`Theme.fontSize(role)`), clock formatting, and animation timings.
  - Always set `textFormat: Text.PlainText` on `Text` items displaying external or untrusted strings (notifications, MPRIS metadata, SNI titles, network names).
  - Set `asynchronous: true` on external icon/artwork `Image` elements.
  - Pause timers and `Canvas` repaints when components are hidden or inactive.

## Clean-Room Rule

Design specifications (see [DESIGN.md](DESIGN.md)) are derived strictly from public behavior descriptions and documentation. **Do not copy code, shaders, or assets** from external projects (including Windhawk mods or proprietary themes).

## Pull Request Guidelines

- Keep changes focused and small.
- Describe the user-visible impact and how you tested it on KDE Plasma 6 Wayland (include `ctest` output).
- Do not introduce silent `sudo` calls, undocumented network calls, or privileged file writes.
- Update [CHANGELOG.md](CHANGELOG.md) under `[Unreleased]` for notable changes.
