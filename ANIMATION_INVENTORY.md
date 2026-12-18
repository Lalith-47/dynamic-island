# Animation Inventory

Extracted from the reference specification (`Windhawk_Source_code_For_Windows.md`). All formulas below are mathematical descriptions of the integrators, curves, constants, and thresholds; no reference source code is reproduced.

---

## 1. Time-Stepping Models & Integrators

The reference uses **four distinct time-stepping models** across its animations:

### 1.1 Main Structural Spring (`SpringValue`)
- **Lines:** 9475–9501, 37315–37366, 37400–37405, 37820–37834
- **Outer frame `dt`:** Measured via monotonic clock, clamped to **`[0.001, 0.050]` s** (line 37318).
- **Speed scaling:** Passed to `Step(dt * animationSpeed, stiffness, damping)` (lines 37354, 37360, 37366, 37375).
- **Substepping:** Fixed max substep **`kFixedDt = 0.0005` s** (500 µs, 2000 Hz) in a `while (totalDt > 0)` loop; final substep uses `min(remaining, 0.0005)` (lines 9486–9494).
- **Integrator:** **Semi-implicit (symplectic) Euler**:
  ```text
  a = -k * (x - target) - c * v
  v = v + a * h
  x = x + v * h
  ```
- **Lower-bound clamp:** For `widthSpring` and `heightSpring`, if `x < 0`, both `x` and `v` are reset to `0` (lines 37355–37364).
- **Directional stiffness/damping selection (per outer frame):** Before stepping each axis, `k` and `c` are chosen based on the sign of `target - value` (lines 37334–37352). Notably, if an underdamped spring overshoots its target, the subsequent frame switches to the collapse constants until it crosses back.
- **Settle threshold:** If `|x - target| < 0.01` AND `|v| < 0.01`, snap `x = target` and `v = 0` (lines 9496–9499).
- **Render-loop wakeup threshold:** `needsRender` stays true while any spring has `|v| > 0.01` or `|target - x| > 0.01` (lines 37400–37405).
- **High-refresh pacing threshold:** `springsAnimating` (which keeps target FPS > 60 Hz active) uses a coarser threshold of `0.5` on both position error and velocity (lines 37820–37829).

### 1.2 Substepped Inline Springs (Tab Carousel & Immersive Lyrics Scroll)
- **Tab Carousel lines:** 28007–28064
- **Immersive Lyrics lines:** 8269–8270, 29050–29061
- **Outer frame `dt`:** Clamped to **`[0.001, 0.050]` s** (line 28018). For the tab carousel's very first frame from rest (`!tabAnimating_`), `dt = 1/120` s (~0.00833 s) so a long idle gap cannot swallow the start of motion.
- **Substepping:** Fixed max substep **`h = min(remaining, 0.004)` s** (4 ms, 250 Hz).
- **Integrator:** **Semi-implicit (symplectic) Euler**, identical update order (`v` then `x`).
- **Not scaled by `animationSpeed`.**
- **Boundary handling (Tab Carousel only):** Hard clamp `x` to `[0, count - 1]`; if clamped and `v` pushes further out, zero `v` (lines 28050–28057).
- **Boundary handling (Immersive Lyrics only):** If `|x - target| > 8.0` lines (large seek), snap `x = target` and `v = 0` (lines 29046–29049).

### 1.3 Exponential Approach (First-Order RC Filter)
- Used for dock hover, dock press, and media control button press states (lines 29845–29852, 29942–29952).
- **Formula (analytical for constant target over `dt`):**
  ```text
  x = x + (target - x) * (1 - exp(-dt / tau))
  ```
- **Outer frame `dt`:** Clamped to `[0.001, 0.050]` s.

### 1.4 Linear Ramp + Cubic Smoothstep & Sinusoidal Pulse
- **Smoothstep:** `SmoothStep01(t) = t * t * (3 - 2 * t)` on `t ∈ [0, 1]`.
- Used for album-art morph (`artMorph`), source-badge fade, and immersive-lyrics cross-fade.
- Privacy dot pulse uses a continuous sine wave driven by monotonic clock `now`.

---

## 2. Complete Table of Animated Properties

| Property | Model | Stiffness `k` / Rate | Damping `c` / `tau` | `animationSpeed`? | Settle / Clamp | Notes & Source Lines |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Width — expand** (`target > value`) | `SpringValue` (`h <= 0.0005`) | `380.0 * styleK` | `26.0 * styleC` | Yes | `\|dx\|<0.01 && \|v\|<0.01`; `x >= 0` | Lines 37336–37338, 37354–37358 |
| **Width — collapse** (`target < value`) | `SpringValue` (`h <= 0.0005`) | `200.0 * styleK` | `28.0 * styleC` | Yes | `\|dx\|<0.01 && \|v\|<0.01`; `x >= 0` | Lines 37339–37341, 37354–37358 |
| **Width — steady** (`target == value`) | `SpringValue` (`h <= 0.0005`) | `280.0 * styleK` | `24.0 * styleC` | Yes | `\|dx\|<0.01 && \|v\|<0.01`; `x >= 0` | Lines 37334–37335, 37354–37358 |
| **Height — expand** (`target > value`) | `SpringValue` (`h <= 0.0005`) | `380.0 * styleK` | `26.0 * styleC` | Yes | `\|dx\|<0.01 && \|v\|<0.01`; `x >= 0` | Lines 37346–37348, 37360–37364 |
| **Height — collapse** (`target < value`) | `SpringValue` (`h <= 0.0005`) | `200.0 * styleK` | `28.0 * styleC` | Yes | `\|dx\|<0.01 && \|v\|<0.01`; `x >= 0` | Lines 37349–37351, 37360–37364 |
| **Height — steady** (`target == value`) | `SpringValue` (`h <= 0.0005`) | `280.0 * styleK` | `24.0 * styleC` | Yes | `\|dx\|<0.01 && \|v\|<0.01`; `x >= 0` | Lines 37344–37345, 37360–37364 |
| **Nudge (`nudgeSpring`)** | `SpringValue` (`h <= 0.0005`) | `280.0 * styleK` | `24.0 * styleC` | Yes | `\|dx\|<0.01 && \|v\|<0.01` | Initial impulse `value = -6.0, v = 0, target = 0` (lines 36809–36811, 37033–37035, 37366) |
| **Volume bar (`volumeBarSpring`)** | `SpringValue` (`h <= 0.0005`) | `520.0` (fixed) | `46.0` (fixed) | Yes | `\|dx\|<0.01 && \|v\|<0.01` | Overdamped (ζ ≈ 1.008), ignores animation style so bar never overshoots; resets to live volume when flyout inactive (lines 37369–37376) |
| **Tab carousel (`tabPos_`)** | Inline spring (`h <= 0.004`) | `250.0` | `31.0` | No | `\|dx\|<0.0008 && \|v\|<0.02`; clamp `[0, count-1]` | ζ ≈ 0.98 (comments say ~0.92). Visuals: `kTravelPx = 34.0`, `kMinScale = 0.965`, `kFadePower = 1.4`, `alpha = (1 - SmoothStep(ad))^1.4`, `scale = 1 - 0.035*SmoothStep(ad)`, `dy = d * 34` (lines 28007–28104) |
| **Immersive lyrics scroll (`immScroll_`)** | Inline spring (`h <= 0.004`) | `190.0` | `26.0` | No | `\|dx\|<0.0015 && \|v\|<0.01`; snap if `\|dx\| > 8.0` | Pitch `kOuterPitch = 14.0`; neighbour alpha `0.62` (visible) / `0.40` (hidden), fade past neighbour over `0.45` lines (lines 8260, 8269–8270, 29046–29089) |
| **Immersive lyrics cross-fade (`immersiveMixLin_`)** | Linear ramp + Smoothstep | `dt / 0.32` | — | No | Snap if `height < 52.0` or gap `>= 0.25` s | `kFadeSec = 0.32` s; output `SmoothStep01(immersiveMixLin_)` (lines 8268, 28818–28840) |
| **Album art morph (`artMorphLin_`)** | Height-linked, rate-limited expand + Smoothstep | Expand max `dt / 0.26` | — | No | Clamp `[0, 1]` | `kCollapsedPillHeight = 44.0`, `kArtMorphEndHeight = 120.0`, `kArtExpandSec = 0.26` s; shrink follows height immediately; expand throttled on Media tab only (lines 28256–28282) |
| **Art source badge (`artBadgeAlpha_`)** | Linear ramp | `dt / 0.20` | — | No | Clamp `[0, 1]` | Starts once `artMorph >= 1.0` (lines 28286–28290) |
| **Privacy dot pulse (muted mic)** | Sinusoidal | `omega = 4.0` rad/s | — | No | Continuous | `alpha *= 0.55 + 0.45 * (0.5 + 0.5 * sin(now * 4.0))`; active only when `mic && privacyDotsPulse && micMutedDotMode == 2` (lines 24469–24471) |
| **Scrubber drag visual** | Instant state toggle | — | — | No | — | Slim style: `barHalf` `2.5 -> 3.5`, `thumbR` `4.5 -> 6.5`, drag halo radius `thumbR * 2.2` at `alpha = 0.22` (lines 28521–28539) |
| **Pill hover scale (`hoverScale_`)** | Instant state toggle | — | — | No | — | `1.025` when `expandOnHover && (hover || pinned)`, else `1.0` (lines 23199–23201) |
| **Media button press (`mediaBtnPress_[0..2]`)** | Exponential approach | — | `0.025` s (down) / `0.075` s (up) | No | `\|dx\| < 0.002` | `k = 1 - exp(-dt / tau)` (lines 29942–29952) |
| **Play/Pause glyph morph** | Timed morph | `0.34` s duration | — | No | Snap if gap `>= 0.25` s | `kMorphDuration = 0.34` s (lines 29958–29960) |
| **Source dock hover (`dockHover_[i]`)** | Exponential approach | — | `0.09` s | No | `\|dx\| < 0.004` | `k = 1 - exp(-dt / 0.09)` (lines 29845–29847) |
| **Source dock press (`dockPress_[i]`)** | Exponential approach | — | `0.025` s (down) / `0.075` s (up) | No | `\|dx\| < 0.004` | Matches media button press curve (lines 29849–29852) |

---

## 3. Animation Style Multipliers (lines 37320–37331, 11556–11565)

| Style | `styleStiffnessMult` | `styleDampingMult` | Effective Expand `(k, c)` | Effective Collapse `(k, c)` | Effective Steady `(k, c)` |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`default`** | `1.0` | `1.0` | `(380.0, 26.0)` | `(200.0, 28.0)` | `(280.0, 24.0)` |
| **`smooth`** | `1.0` | `1.35` | `(380.0, 35.1)` | `(200.0, 37.8)` | `(280.0, 32.4)` |
| **`bouncy`** | `1.1` | `0.70` | `(418.0, 18.2)` | `(220.0, 19.6)` | `(308.0, 16.8)` |
| **`snappy`** | `1.5` | `1.25` | `(570.0, 32.5)` | `(300.0, 35.0)` | `(420.0, 30.0)` |

---

## 4. Animation Speed Multipliers (lines 11594–11607)

| Setting Token | `animationSpeed` |
| :--- | :--- |
| `very-slow` | `0.50` |
| `slow` | `0.75` |
| *(default / normal)* | `1.00` |
| `fast` | `1.35` |
| `very-fast` | `1.65` |
| `ultra-fast` | `2.00` |

---

## 5. Key Reference Dimensions

| Dimension | Value (logical px) | Source Line |
| :--- | :--- | :--- |
| Collapsed pill width (baseline scenario) | `186.0` | Task golden baseline |
| Collapsed pill height | `44.0` | 12766, 28256 |
| Expanded media width | `380.0` | 8167 |
| Expanded media height | `184.0` | 8168 |
| Art morph end height | `120.0` | 28257 |
| Secondary pill gap | `12.0 * sizeScale` | 37302 |
| High-res timer hold | `kHighResTimerHoldSec` | 37854 |
