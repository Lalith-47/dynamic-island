# Dynamic Island — Pixel-Level Render Specification (`RENDER_SPEC.md`)

Derived directly from the Windhawk v1.5.0 reference source and the 12 downloaded preview PNGs in `reference/previews/` (git-ignored).  
All dimensions are **logical pixels at `sizeScale = 1.0`**. Nearest installed font on Arch Linux to `Segoe UI Variable Display` / `Segoe UI` is **`Noto Sans`** (verified via `fc-list`).

---

## 1. Preview PNG Measurements & Display Scale Factors

| Preview File | Image Size (px) | Island BBox (px) | Scale Factor | Logical Size |
|---|---|---|---|---|
| `media-v2.png` | `880 × 488` | `760 × 366` | `2.0×` | `380 × 184` |
| `calendar.png` | `880 × 488` | `760 × 366` | `2.0×` | `380 × 184` |
| `weather-v2.png` | `880 × 488` | `760 × 366` | `2.0×` | `380 × 184` |
| `hardware-monitor.png` | `880 × 488` | `760 × 366` | `2.0×` | `380 × 184` |
| `idle-v2.png` | `1104 × 460` | `813 × 169` | `~3.8–4.0×` | `~203 × 42` |
| `camera-detected-v2.png` | `1104 × 460` | `813 × 169` | `~3.8–4.0×` | `~203 × 42` |
| `mic-detected-v2.png` | `1104 × 460` | `813 × 169` | `~3.8–4.0×` | `~203 × 42` |
| `gamebar-v2.png` | `1490 × 384` | `1308 × 201` | `~2.5–3.0×` | `~436 × 67` |

---

## 2. Shell Chrome, Material & Shadow

- **Expanded surface:** `380 × 184` (`MediaLayout::kExpandedWidth`, `kExpandedHeight`).
- **Corner radii:**
  - `pill` (default): `min(h * 0.5, 44)` (so `44` on `184` tall expanded card, `22` on `44` tall collapsed pill).
  - `notch` (top-edge flush): `16` bottom corners, `0` top corners.
  - `w11` / `plasma` (rounded box): `8` (`w11`) / `14` (`plasma`).
- **Base fill:** Theme `bg` (Obsidian `#08080A` @ `0.96` default opacity).
- **Downward depth shading (`FillSurfaceDepth`):** vertical linear gradient `transparent` (`0.0`) → `rgba(0,0,0,0.25)` (`0.45`) → `black` (`1.0`), multiplied by `0.085` (`Media`/`Idle`) or `0.060` (other dashboards).
- **Accent bloom (`FillAccentBloom`):** radial gradient centered at `(w/2, 0)`, `rx = 0.75 * w`, `ry = 1.15 * h`, `accent @ 1.0 → accent @ 0.0`. Base strength: `0.115` (`Media`), `0.055` (`Idle`), `0.075` (others), multiplied by `accentBloom` (`0.0–2.0`, default `1.0`).
- **Contour border:** `0.8px` (`1.0px` for `w11`), color `borderSubtle` (`#1E1E22` on Obsidian) or `accent` @ `0.35–0.60` when active.
- **Soft drop shadow (`DrawSoftShadow`):** 7 concentric translucent rounded rects, `spread = clamp(14 * scale, 6, 18)`, `yOffset = spread * 0.35`, `alpha = 0.55 * (1 - t)^2 * 0.55 * opacity`.
- **Material tokens (dark / light):**
  - `raised`: `white @ 0.085` / `black @ 0.062`
  - `raisedStrong`: `white @ 0.150` / `black @ 0.105`
  - `hairline`: `white @ 0.100` / `black @ 0.085`
  - `textPrimary`: theme primary @ `0.98`
  - `textSecondary`: theme secondary @ `0.88`
  - `textTertiary`: blend(`sec`, `bg`, `0.35`) @ `0.72`
- **Vertical pagination dots (`DrawTabPagination`):** right edge, `dotX = w - 10`, `spacing = 9`, `r = 2.5` (`d = 5`), vertically centered. Inactive dot opacity `0.22`; active pill elongated `halfH = r + 2.2` (`h ≈ 9.4`), opacity `0.90`.

---

## 3. Per-State Exact Layouts

### A. Idle / Collapsed Pill (`idle-v2.png`) + Privacy Dots
- Pill size: `~203 × 42` logical (dynamic width `min=72, max=280`, `padX=16`), `radius = h / 2`.
- Left: time (`8:24 PM`), SemiBold `13.5px` (visually bold & crisp), `white @ 0.96`.
- Center divider: `1px` wide, `insetY = 10px`, `hairline`.
- Right: cyan sun/cloud weather icon + temp (`31°`), SemiBold `13.5px`.
- Privacy dot (when camera or mic active): `r = 4.5px` (`9px` diameter) at right edge (`margin = 16px` from right, vertically centered). Camera `#34C759`, Mic `#FF9500`.

### B. Media Expanded (`media-v2.png`) — `380 × 184`
- Album art: `64 × 64` at `(24, 20)`, `radius = 16`. Small dark play badge circle `r = 10` at bottom-right corner with accent play triangle.
- Title: `x = 24 + 64 + 18 = 106`, `y = 34`, SemiBold `13.5–15px`, white.
- Artist: `x = 106`, `y = 54`, Normal `11.5px`, `textSecondary @ 0.80`.
- Waveform: right edge `380 - 24 = 356`, `w = 32`, `h = 20`, vertically aligned with art center (`y ≈ 42`), 7 accent-colored rounded bars.
- Scrubber: `y = 114`, `margin = 24`, bar inset `48` from each side (`barX = 72..308`, width `236`), bar height `5px`, `radius = 2.5`. Elapsed (`1:42`) left, remaining (`-2:19`) right, `11px` muted. White-core thumb `r = 4.5` with `1.6px` accent ring.
- Transport buttons: `y = 148`, `spacing = 64` (`cx - 64`, `cx`, `cx + 64`):
  - Prev / Next: `32 × 32` circle (`r = 16`), fill `white @ 0.06`, accent-tinted icon.
  - Play / Pause: `44 × 44` circle (`r = 22`), fill `white @ 0.10`, accent-tinted icon.

### C. Calendar (`calendar.png`) — `380 × 184`
- Left hero card: `x = 22, y = 16, w = 93, h = 148`, `radius = 12`, fill `raised`.
  - Month (`September`): `12px` Bold, cyan accent (`#38BDF8`), top.
  - Year (`2026`): `11px` Normal, muted.
  - Day (`23`): `50–56px` Bold, white, centered.
  - Weekday (`Wednesday`): `12px` Bold, muted, bottom.
- Right 7-column grid: `x = 134, y = 16`, `colW = 28`, `headerH = 18`, `hairline` rule at `y = 37`, 5 or 6 rows filling down to `y = 170`.
  - Day initials: `12px` Bold, muted `0.55`.
  - Dates: `13px` Bold; weekdays white `0.88`, weekends muted `0.55`, today solid cyan circle (`r = min(colW, rowH)/2 - 1.5`) with white bold text.

### D. Weather (`weather-v2.png`) — `380 × 184`
- Left column (`x = 24..186`):
  - City (`Ahmedabad`): `12px` Normal, muted.
  - Icon + Temp (`31°`): `42px` Bold white next to layered cyan sun+cloud vector icon.
  - Condition (`Partly cloudy`): `13px` SemiBold white.
- Vertical hairline divider at `x = 194`, `y = 26..158`.
- Right column (`x = 212..354`): 3 stacked flat `raised` rounded pills (`h = 40`, `gap = 9`, `radius = 10`):
  - `Wind` / `11 km/h ↗`
  - `Feels Like` / `34°`
  - `Humidity` / `42%`

### E. Hardware Monitor (`hardware-monitor.png`) — `380 × 184`
- Title: `Hardware Monitor`, `13.5px` Bold white at `(22, 14)`.
- 2×3 grid starting `y = 38`, `padX = 22`, `colGap = 9`, `rowGap = 6`, `rowH = 38`, `cardRadius = 9`, fill `raised`.
- Left col: `CPU`, `RAM`, `GPU`; Right col: `NET UP`, `NET DOWN`, `DISK`.
- Each card: `15px` tinted vector icon left (`x+16`), label `10.5px` muted top, value `13.5px` SemiBold white middle, optional `2.5px` rounded load bar at bottom (`>=75%` amber `#FFB021`, `>=90%` red `#FF5952`, else cyan accent).

### F. Game Bar Strip (`gamebar-v2.png`) — `436 × 67` (horizontal capsule)
- Horizontal pill (`radius = 33.5`) containing 5 flat rounded cards side by side (`gap = 8`, `pad = 10`, `cardRadius = 12`, fill `raised`):
  - `FPS` (`144`), `CPU` (`34%`, cyan bar), `RAM` (`78%`, amber bar), `GPU` (`93%`, red bar), `DISK` (`61%`, cyan bar).

### G. Lyrics (`lyrics.png`) — `380 × 184`
- Header: `26 × 26` circular art at `(38, 12)` + `Title · Artist` `11.5px` muted `0.70`.
- 3 centered lines (`y = 42..112`): prev dim `0.45`, current `15px` Bold white (with word-progress fade), next dim `0.45`.
- Scaled compact scrubber + transport controls below (`y = 114..176`).

---

## 4. Spring Animation Constants

- Frame dt clamp: `0.001..0.050s`.
- Base springs:
  - Expanding: `stiffness = 380`, `damping = 26`
  - Collapsing: `stiffness = 200`, `damping = 28`
  - Steady: `stiffness = 280`, `damping = 24`
  - Tab carousel: `stiffness = 250`, `damping = 31`
  - Lyrics scroll: `stiffness = 190`, `damping = 26`
- Style multipliers:
  - `default`: `(stiff × 1.0, damp × 1.0)`
  - `smooth`: `(stiff × 1.0, damp × 1.35)`
  - `bouncy`: `(stiff × 1.1, damp × 0.70)`
  - `snappy`: `(stiff × 1.5, damp × 1.25)`
