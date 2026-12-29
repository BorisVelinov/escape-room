"""Рисува двата прозрачни листа от плана за евакуация (T_Plan_1_arm и T_Plan_2_arm). Червеният канал е мастилото. Нужни са Pillow и numpy.

Линиите се четат направо от Source/Nerey/Puzzles/EvacPlan.cpp: така картината и правилото не могат да се разминат.
Пускане: uv run --with pillow --with numpy python Tools/models/plan_signs.py <път до Roboto-Bold.ttf>
"""
import re
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
SIZE, NODES = 1024, 13
STEP = SIZE / (NODES + 1)


def read():
    text = (ROOT / "Source/Nerey/Puzzles/EvacPlan.cpp").read_text(encoding="utf-8")
    point = r"\{\s*(\d+),\s*(\d+)\s*\}"

    def lines(name):
        block = text.split(f"// {name}\n")[1].split("// END")[0]
        return [tuple(int(v) for v in m) for m in re.findall(r"\{\s*" + point + r",\s*" + point + r"\s*\}", block)]

    row = lambda name: next(line for line in text.splitlines() if line.endswith(f"// {name}"))
    hatches = [(int(x), int(y)) for x, y in re.findall(point, row("HATCHES"))]
    start = tuple(int(v) for v in re.search(r"FIntPoint\((\d+), (\d+)\)", row("START")).groups())
    return lines("FIRST"), lines("SECOND"), hatches, start


def main(font_path):
    first, second, hatches, start = read()
    assert len(hatches) == 6 and len(first) == 10 and len(second) == 8, (len(first), len(second), hatches)
    font = lambda size: ImageFont.truetype(font_path, size)
    at = lambda x, y: ((x + 1) * STEP, (y + 1) * STEP)

    def draw(lines):
        tile = Image.new("L", (SIZE, SIZE), 0)
        d = ImageDraw.Draw(tile)
        for x0, y0, x1, y1 in lines:
            d.line((*at(x0, y0), *at(x1, y1)), fill=255, width=17)
            for x, y in ((x0, y0), (x1, y1)):
                cx, cy = at(x, y)
                d.ellipse((cx - 8, cy - 8, cx + 8, cy + 8), fill=255)
        d.rectangle((14, 14, SIZE - 15, SIZE - 15), outline=140, width=4)
        return tile, d

    one, d = draw(first)
    d.rectangle((*at(1.2, 1.3), *at(11.6, 10.7)), outline=150, width=5)
    for number, (x, y) in enumerate(hatches, 1):
        cx, cy = at(x, y)
        d.ellipse((cx - 33, cy - 33, cx + 33, cy + 33), fill=0, outline=255, width=8)
        d.text((cx, cy), str(number), fill=255, font=font(44), anchor="mm")
    cx, cy = at(*start)
    d.rectangle((cx - 30, cy - 30, cx + 30, cy + 30), fill=0, outline=255, width=8)
    for k in (-14, 0, 14):
        d.line((cx - 18, cy + k, cx + 18, cy + k), fill=255, width=6)
    d.text((SIZE / 2, 990), "ЕВАКУАЦИЯ. ЛИСТ 1 ОТ 2", fill=200, font=font(34), anchor="ms")

    # Без надпис: по него веднага би личало как лежи листът.
    two, _ = draw(second)
    for number, tile in ((1, one), (2, two)):
        ink = np.asarray(tile.filter(ImageFilter.GaussianBlur(0.8)))
        Image.fromarray(np.stack([ink, np.full_like(ink, 90), np.zeros_like(ink)], -1)).save(ROOT / f"SourceAssets/Textures/T_Plan_{number}_arm.png")


if __name__ == "__main__":
    main(sys.argv[1])
