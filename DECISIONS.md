# Engineering Decisions (`DECISIONS.md`)

Concise record of autonomous engineering decisions made during the v0.2.0 Linux/Wayland rebuild of Dynamic Island.

| # | Decision | Reason |
|---|---|---|
| 1 | Clean-room reimplementation for KDE Plasma 6 / Wayland | Derive feature parity and design specs from public behavior without copying Windows code, shaders, or assets. |
| 2 | Pure user-level install by default (`~/.local`, `~/.config`) | Avoid silent `sudo` or root-owned artifacts; package installs (`--install-deps`) and polkit rules (`--install-polkit`) require explicit opt-in. |
| 3 | Passive `BecomeMonitor` default over owning `org.freedesktop.Notifications` | Avoid hijacking Plasma's native notification daemon; server fallback is strictly opt-in (`allowNotificationServerFallback`). |
| 4 | All online modules (`Lyrics`, `Weather`, `Quick Lookup`) default to OFF | Guarantee zero outbound network requests until the user explicitly enables a module (and Quick Lookup sends nothing until searched). |
| 5 | `tlp` supported alongside `power-profiles-daemon` | Many Arch/Linux laptops run `tlp` without `power-profiles-daemon`; abstracting both avoids broken power controls. |
| 6 | Battery charge limit (`60 / 80 / 95`) via user-configured `chargeLimitCommand` | Reading `/sys/class/power_supply/BAT0/charge_control_end_threshold` (or `BAT1`) is unprivileged, while writing requires root; never run privileged commands silently. |
| 7 | `Unix Makefiles` fallback when `ninja` is missing | Allows clean builds on systems without `ninja-build` while keeping Ninja as the fast default. |
| 8 | KWin `org_kde_kwin_blur` (`KWindowEffects::enableBlurBehind`) instead of DWM acrylic | Native Wayland compositor blur API with seamless translucent fallback when disabled or unsupported. |
| 9 | Wayland compositor-paced rendering for FPS setting | Wayland clients cannot override the compositor's vblank/refresh rate (`60 Hz` on `eDP-1`); `targetFps` acts as a cap rather than forcing higher refresh rates. |
| 10 | Flat material (`Theme.qml` singleton, no rim light / outlined cards) | Keeps visual contrast crisp across all 8 built-in themes (including light Porcelain) and eliminates QML shader overhead on Intel Iris Xe. |
| 11 | Independent `uiScale` (`0.8–1.5`) and `fontScale` (`0.8–2.0`) | Lets users enlarge text for readability without blowing up panel dimensions or clipping labels. |
| 12 | `KWinFocusHelper` using `RuntimeLocation` + `QTemporaryFile` (`0600`) | Replaces predictable world-writable `/tmp` scripts and prevents JS string injection from untrusted window/app identifiers. |
| 13 | In-memory clipboard image thumbnails (`160×120` PNG data URL) | Avoids writing unencrypted screenshots to disk; caps history at 20 items and uses event-driven `QClipboard::dataChanged()`. |
| 14 | In-memory `Quick Lookup` recents only | Prevents leaking search queries to disk; clears on restart. |
| 15 | Reference-only File Tray shelf | Stores file paths/URIs in `dynamicislandrc` `[FileTray]` and never copies or duplicates user files. |
| 16 | Standalone `SettingsWindow.qml` alongside `ExpandedView` tabs | Keeps the expanded pill compact while giving 6 full settings tabs (`Modules`, `Themes`, `Typography`, `Shortcuts`, `Position`, `Animation`) with a live preview. |
| 17 | `dynamic-island-cli` as a tiny `Qt6::Core` + `Qt6::DBus` binary | Enables shell scripts, CI hooks, and editors to drive Live Activities over `org.kde.DynamicIsland` `/Activities` without GUI overhead. |
| 18 | Global shortcuts via `KF6::GlobalAccel` (`Ctrl+Alt+D`, `Ctrl+Alt+Space`) | Native Wayland global shortcut integration using `Qt6::Gui`'s `QAction` (no `Qt6::Widgets` dependency). |
| 19 | `textFormat: Text.PlainText` on all external/untrusted strings | Prevents accidental HTML/rich-text injection from notifications, MPRIS metadata, lyrics, weather, lookup, clipboard, or CLI activity titles. |
| 20 | Zero-cost hidden / idle state | Stops timers, `parec` capture, and `Canvas` repaints when hidden or idle to keep CPU/GPU wakeups near zero on laptops. |

## Motion, Translucency & Dynamic Calendar Additions
- **Tuned Expand Spring (`response=0.31s`, `dampingFraction=0.65`):** `0.42s` settled in `0.77s` (> `0.60s` target); `0.31s` keeps the ~6.8% Apple-style overshoot while settling inside `0.60s` (verified by `test_motion`).
- **Native RFC 5545 `.ics` Parser + `KF6::Holidays`:** `kholidays 6.33.0` is already installed while `kcalendarcore`/`akonadi` are not; supporting `.ics` natively avoids root installs and works immediately with `~/.local/share/dynamic-island/calendars/`.
- **Clean-room Spring Constants:** Studied Apple SwiftUI `Spring` docs and `DynamicNotchKit` / `boring.notch` timing concepts only; zero GPL code copied.
