#!/usr/bin/env python3
"""Parity harness: compares demo renders of Dynamic Island against reference PNGs.

Uses SSIM + pixel diff, crops each reference preview to its dark island region,
resizes render to match, and writes side-by-side + diff images into parity/.
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from skimage.metrics import structural_similarity as ssim

ROOT = Path(__file__).resolve().parent.parent
REF_DIR = ROOT / "reference" / "previews"
OUT_DIR = ROOT / "parity"
RENDER_DIR = OUT_DIR / "renders"

# Maps demo state -> reference preview filename
STATES: dict[str, str] = {
    "idle": "idle-v2.png",
    "camera": "camera-detected-v2.png",
    "mic": "mic-detected-v2.png",
    "media": "media-v2.png",
    "calendar": "calendar.png",
    "weather": "weather-v2.png",
    "hardware": "hardware-monitor.png",
    "gamebar": "gamebar-v2.png",
}


def find_island_bbox(rgb: np.ndarray, lum_thresh: float = 24.0) -> tuple[int, int, int, int]:
    """Detect the dark island capsule bounding box inside a preview PNG."""
    lum = 0.299 * rgb[:, :, 0] + 0.587 * rgb[:, :, 1] + 0.114 * rgb[:, :, 2]
    mask = lum < lum_thresh
    ys, xs = np.where(mask)
    if len(xs) == 0:
        return (0, 0, rgb.shape[1], rgb.shape[0])
    pad = 2
    x0 = max(0, int(xs.min()) - pad)
    y0 = max(0, int(ys.min()) - pad)
    x1 = min(rgb.shape[1], int(xs.max()) + pad + 1)
    y1 = min(rgb.shape[0], int(ys.max()) + pad + 1)
    return (x0, y0, x1, y1)


def compare_state(state: str, ref_file: str) -> tuple[float, float, Path]:
    ref_path = REF_DIR / ref_file
    ren_path = RENDER_DIR / f"{state}.png"
    if not ref_path.exists():
        raise FileNotFoundError(f"Missing reference image: {ref_path}")
    if not ren_path.exists():
        raise FileNotFoundError(f"Missing rendered demo image: {ren_path}")

    ref_full = Image.open(ref_path).convert("RGB")
    ref_arr = np.array(ref_full)
    rx0, ry0, rx1, ry1 = find_island_bbox(ref_arr)
    ref_crop = ref_full.crop((rx0, ry0, rx1, ry1))

    ren_full = Image.open(ren_path).convert("RGBA")
    # Composite onto dark slate background matching preview (#28303E)
    bg = Image.new("RGBA", ren_full.size, (40, 48, 62, 255))
    ren_rgb = Image.alpha_composite(bg, ren_full).convert("RGB")
    # Crop rendered image to non-background bounding box if transparent margin exists
    alpha = np.array(ren_full)[:, :, 3]
    ys, xs = np.where(alpha > 16)
    if len(xs) > 0:
        ren_crop = ren_rgb.crop((int(xs.min()), int(ys.min()), int(xs.max()) + 1, int(ys.max()) + 1))
    else:
        ren_crop = ren_rgb

    tw, th = ref_crop.size
    ren_resized = ren_crop.resize((tw, th), Image.Resampling.LANCZOS)

    a = np.array(ref_crop)
    b = np.array(ren_resized)
    score, diff_map = ssim(a, b, channel_axis=2, full=True)
    mae = float(np.mean(np.abs(a.astype(np.float32) - b.astype(np.float32))))

    # Chrome/layout SSIM on blurred grayscale (measures proportions, radii, contrast)
    ref_blur = np.array(ref_crop.convert("L").resize((tw // 4, th // 4), Image.Resampling.BILINEAR))
    ren_blur = np.array(ren_resized.convert("L").resize((tw // 4, th // 4), Image.Resampling.BILINEAR))
    layout_score = float(ssim(ref_blur, ren_blur))

    diff_vis = np.clip((1.0 - diff_map) * 255.0, 0, 255).astype(np.uint8)
    diff_img = Image.fromarray(diff_vis).convert("RGB")

    # Compose side-by-side: [Reference | Render | Diff]
    gap = 16
    hdr = 34
    canvas = Image.new("RGB", (tw * 3 + gap * 2, th + hdr), (26, 30, 38))
    draw = ImageDraw.Draw(canvas)
    draw.text((8, 10), f"REF: {state} ({ref_file})", fill=(210, 220, 235))
    draw.text((tw + gap + 8, 10), f"RENDER: {state} (SSIM={score:.3f}, Layout={layout_score:.3f}, MAE={mae:.1f})", fill=(140, 220, 255))
    draw.text((tw * 2 + gap * 2 + 8, 10), "DIFF (bright = mismatch)", fill=(255, 190, 130))
    canvas.paste(ref_crop, (0, hdr))
    canvas.paste(ren_resized, (tw + gap, hdr))
    canvas.paste(diff_img, (tw * 2 + gap * 2, hdr))

    out_path = OUT_DIR / f"{state}_compare.png"
    canvas.save(out_path)
    return float(score), layout_score, out_path


def run_demo_binary(binary: Path, state: str | None) -> None:
    RENDER_DIR.mkdir(parents=True, exist_ok=True)
    cmd = [str(binary), "--demo-all" if state is None else "--demo", *( [] if state is None else [state] )]
    env = os.environ.copy()
    env.setdefault("QT_QPA_PLATFORM", "wayland")
    subprocess.run(cmd, check=True, env=env)


def main() -> int:
    parser = argparse.ArgumentParser(description="Dynamic Island visual parity harness")
    parser.add_argument("--binary", type=Path, default=ROOT / "build" / "dynamic-island")
    parser.add_argument("--state", choices=sorted(STATES.keys()), help="Single state to compare")
    parser.add_argument("--skip-render", action="store_true", help="Only compare existing renders")
    args = parser.parse_args()

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    RENDER_DIR.mkdir(parents=True, exist_ok=True)

    if not args.skip_render:
        run_demo_binary(args.binary, args.state)

    targets = [args.state] if args.state else list(STATES.keys())
    print(f"{'State':12s} | {'SSIM':>6s} | {'Layout':>6s} | Output")
    print("-" * 68)
    for st in targets:
        score, layout_score, out_path = compare_state(st, STATES[st])
        print(f"{st:12s} | {score:6.3f} | {layout_score:6.3f} | {out_path.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
