"""Изрязва картинките за инвентара от снимките на теста Nerey.Icons в SourceAssets/Icons.

Пускане: uv run --with pillow --with numpy python Tools/make_icons.py
"""
from pathlib import Path

import numpy as np
from PIL import Image

PROJECT = Path(__file__).resolve().parent.parent
OUT = PROJECT / "SourceAssets" / "Icons"
OUT.mkdir(parents=True, exist_ok=True)
for shot in sorted((PROJECT / "Saved" / "Screenshots" / "Icons").glob("DA_*.png")):
    image = Image.open(shot).convert("RGB")
    w, h = image.size
    side = int(h * 0.62)
    image = image.crop(((w - side) // 2, (h - side) // 2, (w + side) // 2, (h + side) // 2)).resize((512, 512), Image.LANCZOS)
    data = np.asarray(image).astype(np.float32) / 255
    # Черният фон става прозрачен, а предметът остава плътен.
    alpha = np.clip((data.max(-1) - 0.012) / 0.05, 0, 1)
    Image.fromarray((np.dstack([data, alpha]) * 255).astype(np.uint8), "RGBA").save(OUT / f"T_Icon_{shot.stem[3:]}.png")
    print(shot.stem, f"{(alpha > 0.5).mean():.2f}")
