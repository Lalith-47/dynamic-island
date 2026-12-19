# Dynamic Island for KDE Plasma 6 (Wayland)

A lightweight, native Qt 6 / QML Dynamic Island overlay built with `LayerShellQt` for **KDE Plasma 6 on Wayland**. It sits centered at the top of your primary display with real KWin backdrop blur, smooth spring/bounce morphing, and click-through input masking.

<p align="center">
  <img src="docs/demo.gif" alt="Dynamic Island Demo — AI/SSH Bubbles, Completion Pop-Up, Wispr Flow & Hardware Monitor" width="640" />
</p>

## Features

### Core Collapsed Pill
- **Idle View:** Displays the current clock (or upcoming calendar countdown) and live weather temperature.
- **Active Media:** Smoothly transitions to album artwork, track title, and a live 5-bar PipeWire/PulseAudio spectrum when media is playing.
- **Privacy Indicators:** Shows colored status dots when the camera or microphone is active.

### Expanded Dashboards
Scroll vertically/horizontally (or use the right-click context menu) to switch between pages:
- **Media Player** — MPRIS album art, track info, progress seek bar, live waveform, and playback controls.
- **Calendar** — Clean monthly calendar view with today highlight.
- **Weather** — Current conditions, feels-like temperature, humidity, and wind speed (`wttr.in`).
- **Hardware Monitor** — Live CPU, RAM, GPU, disk, and network up/down metrics.
- **AI Services** *(conditional)* — Only appears in the island carousel and context menu when Antigravity, ChatGPT, OpenCode, or another supported AI process is running; hidden otherwise.

### Detached Status Bubbles
Circular 42×42 status bubbles appear cleanly beside the collapsed pill (with individual KWin blur regions and zero blur in the gap), and disappear immediately when the app closes:
- **Antigravity** — Logo badge with a **pulsing yellow dot** while executing a task and a **green dot** when finished.
- **ChatGPT / Codex** — Logo badge with yellow (working) / green (finished) indicators.
- **OpenCode** — Terminal `>_` badge tracking interactive OpenCode sessions (ignoring the idle `opencode serve --service` background daemon) with yellow (working) / green (finished) indicators.
- **SSH Sessions** — Displays a detached `SSH` bubble with a green dot whenever an outbound `ssh` connection is active.

Clicking an AI bubble jumps directly to the AI Services card. When a task transitions from working to finished, a compact **1-second completion pop-up** expands showing the service icon and green **`Completed`** label, then minimizes back automatically.

### Native Linux Wispr Flow Integration
- Non-invasively detects Wispr Flow's configured shortcut (e.g. `Ctrl+Space`) from `~/.config/Wispr Flow/linux-helper-approved-shortcuts` and `~/.config/Wispr Flow/linux-helper-keys-down` (without stealing the global hotkey) alongside PipeWire `pactl` microphone capture.
- Automatically expands into a compact **Wispr Flow** capsule with the Wispr Flow icon on the left, live status text, and an animated 9-bar voice waveform while audio is being captured.
- Collapses immediately when the voice session ends, `Esc` is pressed, or the shortcut is released.

### Customization & Controls
- **Right-click context menu** for pinning open, switching dashboards, shapes (`Pill`, `Notch`, `Plasma`), themes (`Obsidian`, `Graphite`, `Slate`, `Nord`, `Evergreen`, `Espresso`, `Plum`, `Porcelain`), transparency, and settings.
- **Global shortcuts** via `KGlobalAccel` (`Ctrl+Alt+D` to toggle visibility, `Ctrl+Alt+Space` for settings/quick lookup).
- **Multi-monitor aware** via `kscreen-doctor` priority resolution.

## Requirements

- KDE Plasma 6 on Wayland (KWin)
- Qt 6.5+ (`Core`, `Gui`, `Qml`, `Quick`, `DBus`, `Network`)
- KDE Frameworks 6 (`KF6Config`, `KF6GlobalAccel`, `KF6Holidays`, `KF6WindowSystem`)
- `LayerShellQt`
- CMake 3.20+ and a C++20 compiler
- Runtime tools (optional): `pipewire` / `parec` / `pactl`, `nmcli`, `bluetoothctl`, `kscreen-doctor`

## Build, Test & Install

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
cmake --install build
```

By default, this installs binaries to `~/.local/bin/dynamic-island` and `~/.local/bin/dynamic-island-cli`, along with the desktop entry and user systemd service.

## Running as a Service

```bash
systemctl --user enable --now dynamic-island.service
systemctl --user restart dynamic-island.service
systemctl --user status dynamic-island.service
```

To inspect logs:

```bash
journalctl --user -u dynamic-island.service -f
```

## Project Structure

```text
dynamic-island/
├── CMakeLists.txt
├── install.sh / uninstall.sh
├── packaging/          # Desktop and systemd unit templates
├── qml/                # Qt Quick UI (Island, cards, bubbles, Wispr Flow, menu, settings)
├── src/                # C++ backend controllers and system/AI/Wispr monitors
├── tests/              # Unit and QML smoke tests (ctest)
├── golden/             # Golden motion curves for spring tests
├── translations/       # Localization files
├── docs/               # Project screenshots
└── tools/              # Developer helper scripts
```

## License

See [LICENSE](LICENSE).
