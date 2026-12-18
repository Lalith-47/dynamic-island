#!/usr/bin/env python3
"""Generate deterministic 60 Hz golden animation traces as pure numeric JSON.

Implements the exact mathematical spring integrators, substepping rules,
directional stiffness/damping selection, style multipliers, clamping, and
settle thresholds documented in ANIMATION_INVENTORY.md.
"""

from __future__ import annotations

import json
import math
from dataclasses import dataclass
from pathlib import Path

OUT_DIR = Path(__file__).resolve().parents[2] / "golden"
DT_60HZ = 1.0 / 60.0

# Style multipliers: (stiffness_mult, damping_mult)
STYLE_MULTIPLIERS: dict[str, tuple[float, float]] = {
    "default": (1.0, 1.0),
    "smooth": (1.0, 1.35),
    "bouncy": (1.1, 0.70),
    "snappy": (1.5, 1.25),
}

# Structural spring base constants: (stiffness, damping)
EXPAND_BASE = (380.0, 26.0)
COLLAPSE_BASE = (200.0, 28.0)
STEADY_BASE = (280.0, 24.0)

# Tab carousel constants
TAB_STIFFNESS = 250.0
TAB_DAMPING = 31.0
TAB_SUBSTEP = 0.004
TAB_SETTLE_POS = 0.0008
TAB_SETTLE_VEL = 0.02

# Structural spring substep & settle constants
STRUCT_SUBSTEP = 0.0005
STRUCT_SETTLE_POS = 0.01
STRUCT_SETTLE_VEL = 0.01

# Reference pill dimensions
COLLAPSED_W = 186.0
COLLAPSED_H = 44.0
EXPANDED_W = 380.0
EXPANDED_H = 184.0


@dataclass
class Spring:
    value: float
    target: float
    velocity: float = 0.0

    def step(
        self,
        total_dt: float,
        stiffness: float,
        damping: float,
        *,
        max_substep: float,
        settle_pos: float,
        settle_vel: float,
        clamp_min: float | None = None,
        clamp_max: float | None = None,
        zero_vel_on_clamp_only_outward: bool = False,
    ) -> None:
        remaining = total_dt
        while remaining > 0.0:
            h = min(remaining, max_substep)
            accel = -stiffness * (self.value - self.target) - damping * self.velocity
            self.velocity += accel * h
            self.value += self.velocity * h

            if clamp_min is not None and self.value < clamp_min:
                self.value = clamp_min
                if not zero_vel_on_clamp_only_outward or self.velocity < 0.0:
                    self.velocity = 0.0
            if clamp_max is not None and self.value > clamp_max:
                self.value = clamp_max
                if not zero_vel_on_clamp_only_outward or self.velocity > 0.0:
                    self.velocity = 0.0

            remaining -= h

        if abs(self.value - self.target) < settle_pos and abs(self.velocity) < settle_vel:
            self.value = self.target
            self.velocity = 0.0

    def settled(self) -> bool:
        return self.value == self.target and self.velocity == 0.0


def structural_params(target: float, value: float, style: str) -> tuple[float, float]:
    sk, sc = STYLE_MULTIPLIERS[style]
    if target > value:
        base_k, base_c = EXPAND_BASE
    elif target < value:
        base_k, base_c = COLLAPSE_BASE
    else:
        base_k, base_c = STEADY_BASE
    return base_k * sk, base_c * sc


def round_num(x: float) -> float:
    return round(float(x), 6)


def run_size_scenario(
    *,
    name: str,
    style: str,
    start_w: float,
    start_h: float,
    target_w: float,
    target_h: float,
    retarget_at: dict[int, tuple[float, float]] | None = None,
    speed: float = 1.0,
    max_frames: int = 180,
) -> dict:
    w = Spring(value=start_w, target=target_w)
    h = Spring(value=start_h, target=target_h)
    frames: list[dict[str, float | int]] = []

    for frame in range(max_frames):
        if retarget_at and frame in retarget_at:
            w.target, h.target = retarget_at[frame]

        frames.append(
            {
                "frame": frame,
                "t": round_num(frame * DT_60HZ),
                "width": round_num(w.value),
                "width_velocity": round_num(w.velocity),
                "width_target": round_num(w.target),
                "height": round_num(h.value),
                "height_velocity": round_num(h.velocity),
                "height_target": round_num(h.target),
            }
        )

        # Stop a few frames after settling so every trace cleanly ends at target.
        if (
            frame > 0
            and w.settled()
            and h.settled()
            and (not retarget_at or frame > max(retarget_at.keys()))
        ):
            break

        wk, wc = structural_params(w.target, w.value, style)
        hk, hc = structural_params(h.target, h.value, style)
        w.step(
            DT_60HZ * speed,
            wk,
            wc,
            max_substep=STRUCT_SUBSTEP,
            settle_pos=STRUCT_SETTLE_POS,
            settle_vel=STRUCT_SETTLE_VEL,
            clamp_min=0.0,
        )
        h.step(
            DT_60HZ * speed,
            hk,
            hc,
            max_substep=STRUCT_SUBSTEP,
            settle_pos=STRUCT_SETTLE_POS,
            settle_vel=STRUCT_SETTLE_VEL,
            clamp_min=0.0,
        )

    return {
        "scenario": name,
        "style": style,
        "speed": speed,
        "dt": DT_60HZ,
        "substep": STRUCT_SUBSTEP,
        "frame_count": len(frames),
        "frames": frames,
    }


def run_tab_carousel(
    *,
    name: str = "tab_carousel",
    start_tab: int = 0,
    target_tab: int = 3,
    tab_count: int = 4,
    max_frames: int = 180,
) -> dict:
    s = Spring(value=float(start_tab), target=float(target_tab))
    frames: list[dict[str, float | int]] = []
    max_pos = float(tab_count - 1)

    for frame in range(max_frames):
        frames.append(
            {
                "frame": frame,
                "t": round_num(frame * DT_60HZ),
                "pos": round_num(s.value),
                "velocity": round_num(s.velocity),
                "target": round_num(s.target),
            }
        )
        if frame > 0 and s.settled():
            break
        s.step(
            DT_60HZ,
            TAB_STIFFNESS,
            TAB_DAMPING,
            max_substep=TAB_SUBSTEP,
            settle_pos=TAB_SETTLE_POS,
            settle_vel=TAB_SETTLE_VEL,
            clamp_min=0.0,
            clamp_max=max_pos,
            zero_vel_on_clamp_only_outward=True,
        )

    return {
        "scenario": name,
        "dt": DT_60HZ,
        "substep": TAB_SUBSTEP,
        "stiffness": TAB_STIFFNESS,
        "damping": TAB_DAMPING,
        "tab_count": tab_count,
        "frame_count": len(frames),
        "frames": frames,
    }


def write_trace(filename: str, payload: dict) -> None:
    path = OUT_DIR / filename
    path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    scenarios: dict[str, dict] = {
        "expand_default.json": run_size_scenario(
            name="expand_default",
            style="default",
            start_w=COLLAPSED_W,
            start_h=COLLAPSED_H,
            target_w=EXPANDED_W,
            target_h=EXPANDED_H,
        ),
        "expand_smooth.json": run_size_scenario(
            name="expand_smooth",
            style="smooth",
            start_w=COLLAPSED_W,
            start_h=COLLAPSED_H,
            target_w=EXPANDED_W,
            target_h=EXPANDED_H,
        ),
        "expand_bouncy.json": run_size_scenario(
            name="expand_bouncy",
            style="bouncy",
            start_w=COLLAPSED_W,
            start_h=COLLAPSED_H,
            target_w=EXPANDED_W,
            target_h=EXPANDED_H,
        ),
        "expand_snappy.json": run_size_scenario(
            name="expand_snappy",
            style="snappy",
            start_w=COLLAPSED_W,
            start_h=COLLAPSED_H,
            target_w=EXPANDED_W,
            target_h=EXPANDED_H,
        ),
        "collapse_default.json": run_size_scenario(
            name="collapse_default",
            style="default",
            start_w=EXPANDED_W,
            start_h=EXPANDED_H,
            target_w=COLLAPSED_W,
            target_h=COLLAPSED_H,
        ),
        "interrupt_retarget.json": run_size_scenario(
            name="interrupt_retarget",
            style="default",
            start_w=COLLAPSED_W,
            start_h=COLLAPSED_H,
            target_w=EXPANDED_W,
            target_h=EXPANDED_H,
            retarget_at={10: (220.0, COLLAPSED_H)},
        ),
        "tab_carousel.json": run_tab_carousel(
            name="tab_carousel",
            start_tab=0,
            target_tab=3,
            tab_count=4,
        ),
    }

    for filename, payload in scenarios.items():
        write_trace(filename, payload)
        last = payload["frames"][-1]
        assert math.isfinite(payload["dt"])
        print(f"wrote {filename}: {payload['frame_count']} frames, final={last}")


if __name__ == "__main__":
    main()
