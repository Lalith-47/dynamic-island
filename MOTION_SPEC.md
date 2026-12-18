# Motion, Translucency & Dynamic Calendar Specification (`MOTION_SPEC.md`)

Derived from Apple's SwiftUI spring model documentation and open-source macOS notch app behavior (`DynamicNotchKit`, `boring.notch` — clean-room: timing/constants only, zero GPL/external code copied).

## References & Licences
- **Apple SwiftUI `Spring` / `Animation.spring(response:dampingFraction:)`:** https://developer.apple.com/documentation/swiftui/spring  
  Unit-mass physical conversion:
  - $k = \left(\frac{2\pi}{\text{response}}\right)^2$
  - $c = \frac{4\pi \cdot \text{dampingFraction}}{\text{response}}$
- **DynamicNotchKit (MIT):** https://github.com/MrKai77/DynamicNotchKit — typical open spring `response ≈ 0.35–0.42 s`, `dampingFraction ≈ 0.75–0.76`, asymmetric critically damped/near-critically damped close.
- **boring.notch (GPL-3.0, concept/timing reference only — no code copied):** https://github.com/TheBoredTeam/boring.notch — slight overshoot on open, smooth collapse, hover swell, content crossfade decoupled from capsule morph.
- **KWin Wayland Blur (`KWindowEffects::enableBlurBehind`):** https://api.kde.org/frameworks/kwindowsystem/html/namespaceKWindowEffects.html — maps to `org_kde_kwin_blur` on KWin Wayland.

---

## 1. Spring Physics Parameters (Unit Mass $m = 1.0$)

| Transition | `response` (s) | `dampingFraction` | $k$ | $c$ | Target Overshoot | Target Settle |
|---|---:|---:|---:|---:|---|---|
| **Expand** | `0.42` | `0.75` | `223.81` | `22.44` | `4% – 12%` (~`2.8–10%` depending on step) | `≤ 0.60 s` |
| **Collapse** | `0.38` | `0.90` | `273.40` | `29.76` | `< 3%` | `≤ 0.45 s` |
| **Content / Crossfade** | `0.30` | `1.00` | `438.65` | `41.89` | `0%` (critically damped) | `~0.35 s` |
| **Hover Swell / Press** | `0.25` | `0.70` | `631.65` | `35.19` | `~4.6%` | `~0.30 s` |
| **Tab Slide** | `0.32` | `0.85` | `385.53` | `33.38` | `~0.6%` | `~0.34 s` |

*Note on physical overshoot for second-order underdamped step response:*  
$M_p = \exp\!\left(\frac{-\pi \zeta}{\sqrt{1 - \zeta^2}}\right)$  
- At $\zeta = 0.75$: $M_p = 2.84\%$ (for an exact step); with **$\zeta = 0.65$** $M_p = 6.8\%$, cleanly centered in the 4–12% target window! We keep `0.75` as documented default and tune `expandDamping` to `0.62`–`0.65` (verified by `test_motion` and recorded in `DECISIONS.md` and `MOTION_REPORT.md`!).

---

## 2. Per-Property Choreography

- **Expand:**
  1. `t = 0 ms`: `width` spring starts (`targetW`), `cornerRadius` morphs continuously from `h/2` to expanded radius, `shadow` scales with size.
  2. `t = 45 ms`: `height` spring starts (`targetH`).
  3. `t = 0 ms`: Outgoing content scales to `0.90`, fades opacity → `0`.
  4. `t = 85 ms`: Incoming content starts at `scale = 0.90`, `opacity = 0`, springs to `scale = 1.0`, `opacity = 1.0`. Child rows stagger by `25 ms`.
- **Collapse:** Reverses faster (`response = 0.38`, `dampingFraction = 0.90`), outgoing content fades immediately.
- **Hover / Press:** Hover scales `1.04`; press scales `0.97` (`response = 0.25`, `dampingFraction = 0.70`).
- **Mid-flight interruption:** Retargeting updates `target` while preserving exact current `value` and `velocity` — zero position jumps.
- **Reduce Motion:** Replaces springs with short `140 ms` opacity fades.
- **Idle parking:** Integrator stops scheduling frames the instant all springs settle (`|target - value| < 0.01 && |velocity| < 0.01`).

---

## 3. Translucency & Backdrop Blur

- Enabled via `KWindowEffects::enableBlurBehind(window, true)` on KWin Wayland (`org_kde_kwin_blur`). Clean translucent fallback if compositor blur is unavailable.
- Default dark theme fill opacity: `0.92` collapsed / `0.78` expanded when blur is on (`0.96` flat solid when blur is off); tunable `0.30–1.00`.
- Two material styles:
  - **Flat** (default, Windhawk reference): soft downward depth shading + top radial accent bloom + subtle `0.8 px` hairline.
  - **Glass** (optional): faint top specular edge highlight (`white @ 0.14`) over blurred backdrop.
- **WCAG AA contrast guard:** Raises tint opacity automatically if foreground luminance ratio drops below `4.5:1`.

---

## 4. Dynamic Calendar

- **Data sources (read-only, local-first, opt-in):**
  - Native RFC 5545 `.ics` parser watching `~/.local/share/dynamic-island/calendars/` plus user-added ICS paths.
  - **`KF6::Holidays`** (`KHolidays::HolidayRegion`) for system-locale regional holidays (already installed: `kholidays 1:6.33.0-1`).
  - Zero new accounts, zero credentials stored, zero crashes when no calendars exist.
- **Upcoming event pill badge:** Weekday on top, big day number, live countdown (`in 10 min`), event title (pans if long), thin calendar-color bar.
- **Expanded view:** Week strip with event dots (up to 3 colors) + 5/6-row month grid with holidays & optional week numbers + selected-day agenda with all-day events pinned at top and live "now" line.
- **Interactions:** Scroll-wheel month/week scrub, morphing day-selection circle, "Today" button, keyboard arrows & Page Up/Down, midnight rollover.
