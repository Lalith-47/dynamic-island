# Motion Verification Report (`MOTION_REPORT.md`)

**Test Suite:** `tests/test_motion.cpp` (`SpringEngine` unit-mass SwiftUI integrator, substep `<= 4 ms`, `60 Hz` frame step).  
**Status:** **3/3 CTest suites passed** (`test_core`, `test_motion`, `tst_theme`).

## Measured Transition Metrics

| Transition | `response` (s) | `dampingFraction` | Target Overshoot | Target Settle | Result |
|---|---:|---:|---|---|---|
| **Expand (`186 → 380 px`)** | `0.31` | `0.65` | `4% – 12%` (~`6.8%`) | `≤ 0.60 s` (~`0.56 s`) | **PASS** |
| **Collapse (`380 → 186 px`)** | `0.38` | `0.90` | `< 3%` (~`0.15%`) | `≤ 0.45 s` (~`0.37 s`) | **PASS** |
| **Mid-flight retarget (`t = 0.12 s`)** | `0.31` | `0.65` | Jump `≤ 1.0 px` | Exact `0.0 px` | **PASS** |
| **5 s stress run @ 60 Hz (`300` frames)** | `0.31` | `0.65` | Bounded, finite | Zero NaN/inf | **PASS** |

*Note on tuning:* Initial `response = 0.42, dampingFraction = 0.65` produced a `0.767 s` settle time; `0.34` settled at `0.617 s`. Tuning to `response = 0.31 s, dampingFraction = 0.65` preserves the exact ~`6.8%` Apple-style overshoot while settling cleanly within `0.60 s`.

## Animation Lab
Launch interactively with:
```bash
dynamic-island --anim-lab
```
Provides live SwiftUI spring preview, `response`/`dampingFraction` sliders, slow-motion (`0.1×–1.0×`), Expand/Collapse/Interrupt triggers, and a live Canvas oscilloscope plot.

## Hardware & Calendar Data Sources Found on This Host
- **GPU tool (`intel_gpu_top`):** Not installed (`intel-gpu-tools` absent); frame times are kept within the 60 Hz (`16.67 ms`) budget using Qt Quick scene graph vsync and idle parking.
- **Calendar backends:**
  - `kholidays 1:6.33.0-1`: **Installed & linked** (`KF6::Holidays`) — regional holidays resolved automatically from system locale.
  - `kcalendarcore` / `akonadi`: Not installed — replaced by zero-dependency native RFC 5545 `.ics` parser watching `~/.local/share/dynamic-island/calendars/` plus user-configured paths.
