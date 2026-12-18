# Dynamic Island — Clean-Room Design Specification (`DESIGN.md`)

> **Reference & clean-room note:** This specification is derived from the public feature descriptions, settings documentation, and architectural behavior of the "Dynamic Island for Windows" Windhawk mod (`devcode90/dynamic-island-for-windows`). **No code, shaders, or assets are copied.**  
> **Visual verification caveat:** At the time of writing, Chrome remote debugging was unavailable (`DevToolsActivePort` not found at `/home/lalith/.config/google-chrome/DevToolsActivePort`), so preview screenshots on Windhawk/GitHub could not be inspected pixel-by-pixel via `/browser`. Before coding each Phase 2 module, interactive mockups (collapsed, minimal, expanded; dark & light themes) will be generated via `/generative_ui` and refined with user feedback.

---

## 1. Visual Material & Philosophy

**Flat material** (no rim light, no specular glass highlights, no outlined cards):
- **Surface base:** Soft downward linear depth gradient (top slightly lighter than bottom, ~3–6% luminance delta).
- **Drop shadow:** Soft, wide ambient shadow behind the floating surface (scaled by shape style; subtle on Notch, pronounced on Pill/Plasma).
- **Accent wash:** Low-opacity radial/top-biased wash tinted live from active album art (strength configurable `0%–200%`, default `35%`).
- **Backdrop blur (optional):** Real compositor blur via `KWindowEffects::enableBlurBehind(window, true)` (KDE Wayland `org_kde_kwin_blur` protocol). When blur is disabled or unsupported, falls back seamlessly to a plain translucent fill using the theme's alpha channel.
- **No hard borders:** Separation between sections relies on spacing and subtle surface-tint shifts (4–8% white on dark themes, 4–6% black on Porcelain), never 1px/1.5px card outlines.

---

## 2. Shape Styles

All dimensions are expressed in **logical pixels at `uiScale = 1.0`** and scaled through the central `Theme` singleton.

| Shape | Anchor | Top Corner Radius | Bottom Corner Radius | Top Gap |
|---|---|---|---|---|
| **Pill** | Floating capsule | `height / 2` (collapsed), `24` (expanded) | `height / 2` (collapsed), `24` (expanded) | `topGap` (default `8` px; panel-aware) |
| **Notch** | Flush to top screen edge | Concave ear fillets (`10` px) | `18` (collapsed), `22` (expanded) | `0` px |
| **Plasma** | Rounded floating dock/panel feel | `14` (collapsed), `20` (expanded) | `14` (collapsed), `20` (expanded) | `topGap` (default `6` px) |

---

## 3. Built-in Themes & Custom Palette

All 8 themes define: `bgTop`, `bgBottom`, `surfaceTint`, `textPrimary`, `textSecondary`, `textMuted`, `accentDefault`, `danger`, `warning`, `success`, `shadowColor`. Support `#RRGGBBAA` custom hex overrides.

| Theme | Kind | Background Top → Bottom | Primary Text | Secondary Text | Default Accent |
|---|---|---|---|---|---|
| **Obsidian** | Dark | `#0F0F13EB` → `#070709F0` | `#F5F5F7` | `#A1A1AA` | `#60A5FA` |
| **Graphite** | Dark | `#24262BEB` → `#181A1FF0` | `#F4F4F5` | `#A1A1AA` | `#818CF8` |
| **Slate** | Dark | `#1E293BEB` → `#0F172AF0` | `#F8FAFC` | `#94A3B8` | `#38BDF8` |
| **Nord** | Dark | `#2E3440EB` → `#242933F0` | `#ECEFF4` | `#D8DEE9` | `#88C0D0` |
| **Evergreen** | Dark | `#16241FEB` → `#0D1613F0` | `#ECFDF5` | `#A7F3D0` | `#34D399` |
| **Espresso** | Dark | `#261E1AEB` → `#181210F0` | `#FAF5F0` | `#D6C7BC` | `#F59E0B` |
| **Plum** | Dark | `#261B2EEB` → `#17101CF0` | `#FAF5FF` | `#D8B4FE` | `#C084FC` |
| **Porcelain** | Light | `#F8F9FBEB` → `#ECEEF2F2` | `#18181B` | `#52525B` | `#2563EB` |

*(Semantic status colors: amber `#F59E0B` above 75% load, red `#EF4444` above 90% load, privacy mic `#F97316` pulsing orange, privacy camera `#22C55E` pulsing green.)*

---

## 4. Typography & Scaling

Two **independent** scale factors persisted in `~/.config/dynamicislandrc`:
- **`uiScale`** (`0.8` – `1.5`, default `1.0`): scales layout widths, heights, paddings, radii, icon sizes, and hit targets.
- **`fontScale`** (`0.8` – `2.0`, default `1.0`): scales font pixel sizes **while containers use `implicitHeight`/`Layout.preferredHeight` derived from `max(minHitTarget, textMetrics.height + padding)`**, guaranteeing zero clipping at any scale.
- **`fontFamily`**: user-selectable (defaults to system font).
- **Clock/date**: `clock24Hour` (follows locale by default, overrideable), `clockShowSeconds` (default `false`), `datePattern` (default locale short date, customizable).

Base type ramp (multiplied by `fontScale` only):
- `caption`: `11` px (badges, timestamps, pagination labels)
- `bodySmall`: `12` px (metadata, secondary rows, chip labels)
- `body`: `13` px (primary row labels, notifications)
- `title`: `15` px (track title, panel headers)
- `clockCollapsed`: `13` px (collapsed pill clock)
- `display`: `28` px (timer, idle clock)

---

## 5. Layout Proportions & States

| State | Logical Width | Logical Height | Key Layout Rules |
|---|---|---|---|
| **Idle Collapsed** | `168–210` (content-fit) | `34` | Left: battery/status ring or privacy dots; Center: digital clock; Right: subtle pagination dots (visible on hover or when multiple dashboards enabled). |
| **Media Collapsed** | `220–320` (content-fit) | `36` | Left: `22px` circular album art; Center (optional): clock or scrolling lyric line; Right: 5-bar waveform/spectrum (`24×16`). |
| **Minimal / Alert / Flyout** | `240–300` | `38` | Icon (`18px`) + label + animated level bar (`height: 4px`, full radius) or status text. Auto-dismisses after `2.2s` (HUD) / `4.5s` (alert). |
| **Expanded Media** | `420` | `176` (auto-grows with `fontScale`) | Top row: `68px` art, title/artist/player chip, optional quick controls; Middle: scrubbable progress bar (`height: 4px`, hover `6px`) with timestamps; Bottom: transport controls + optional volume/lyrics toggle. |
| **Expanded Lyrics** | `420` | `210` | Current line centered/highlighted in `textPrimary`, prev/next lines dimmed (`textMuted`), smooth vertical scroll + karaoke progress wipe when word-timing exists. |
| **Expanded Dashboard (Calendar / Weather / Hardware / File Tray)** | `420` | `190–240` | Consistent `14px` outer padding, `10px` internal gaps, tab/dot indicator along bottom edge. |
| **Settings Window** | `640` | `500` | Left sidebar tabs (`Modules`, `Themes`, `Typography`, `Shortcuts`, `Position`, `Animation`) + live preview header + scrollable form area. |

---

## 6. Animation & Refresh-Rate Model

- **Target FPS:** Follows display refresh rate (`60 Hz` on `eDP-1`) by default, with user cap setting.
- **Zero-cost hidden state:** When the island is hidden (hotkey or fullscreen non-peek) or collapsed & idle (no playback, no active timer, no pulse), **all timers, `parec` capture, and `Canvas` repaints stop completely** (~0% CPU).
- **Presets** (scaled by `animationSpeed` slider `0.5×–2.0×`):
  - **Smooth:** critically damped (`damping: 1.0`, `duration: 320ms`), calm no-overshoot morph.
  - **Default:** mild spring (`OutCubic` / subtle overshoot `~1.04`, `duration: 280ms`).
  - **Bouncy:** expressive spring (`OutBack`, overshoot `~1.12`, `duration: 340ms`).
  - **Snappy:** fast ease-out (`OutQuint`, `duration: 180ms`).
- **Reduced motion:** Honors system accessibility / `speed = 0` instant transition.

---

## 7. Official APIs Cited & Verified

- **Layer Shell:** `LayerShellQt::Window` (`org.kde.layershell`, `zwlr_layer_shell_v1`).
- **KWin Wayland Blur:** `KWindowEffects::enableBlurBehind(QWindow*, true, const QRegion&)` (maps to `org_kde_kwin_blur` on KWin Wayland; never use obsolete `winId()`).
- **Notifications:** Passive monitoring via `org.freedesktop.DBus.Monitoring.BecomeMonitor` on a dedicated session bus connection matching `interface='org.freedesktop.Notifications'`. Owning `org.freedesktop.Notifications` is **strictly opt-in**.
- **Global Shortcuts:** `KGlobalAccel` (Wayland-compatible via `KF6::GlobalAccel`).
- **Audio / Privacy:** PipeWire / WirePlumber (event-driven, replacing `wpctl`/`pactl` polling) + PulseAudio/PipeWire stream list and `/dev/video*` open-handle check for mic/camera indicators.
- **Power & Charge Limit:** `org.freedesktop.UPower` (`DisplayDevice`) with corrected `Device.State` mapping (`2 = Discharging`, `5 = Pending charge`, `6 = Pending discharge`). Power profile backend abstracted behind an interface supporting **`tlp`** (detected on this host) and **`power-profiles-daemon`**. Charge limit presets (`60 / 80 / 95`) invoke a user-approved, configurable command without silent privilege escalation.
- **Hardware Monitoring:** `/proc/stat`, `/proc/meminfo`, `/sys/class/net/*/statistics/*`, `/sys/class/drm/card*/` (`i915` / `xe` freq & busy metrics where exposed).
