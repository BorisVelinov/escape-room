"""Рисува трите скали на загадка 5 (T_Reactor). Нужни са Pillow и numpy.

Пускане: uv run --with pillow --with numpy python Tools/models/reactor_signs.py <път до Roboto-Bold.ttf>
"""
import math
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from cabin_signs import OUT, aged
from reactor_layout import DIAL_MAXIMUM, DIALS, LAYOUT, SIZE

CREAM, BLACK, GREEN = (228, 224, 208), (24, 24, 24), (40, 150, 60)


def dial(size, font, name, low, high):
    tile = Image.new("RGB", (size, size), CREAM)
    d = ImageDraw.Draw(tile)
    c = r = size / 2
    # Нула е долу вляво, стойностите растат по часовниковата стрелка.
    turn = lambda value: 135 + 270 * value / DIAL_MAXIMUM
    ring = lambda k: (c - r * k, c - r * k, c + r * k, c + r * k)
    point = lambda value, k: (c + math.cos(math.radians(turn(value))) * r * k, c + math.sin(math.radians(turn(value))) * r * k)
    d.arc(ring(0.93), turn(low), turn(high), fill=GREEN, width=110)
    d.arc(ring(0.93), turn(0), turn(DIAL_MAXIMUM), fill=BLACK, width=6)
    for value in range(0, DIAL_MAXIMUM + 1, 5):
        big = value % 20 == 0
        d.line((*point(value, 0.74 if big else 0.82), *point(value, 0.93)), fill=BLACK, width=13 if big else 6)
        if big:
            d.text(point(value, 0.6), str(value), fill=BLACK, font=font(88), anchor="mm")
    d.text((c, c + r * 0.21), name, fill=BLACK, font=font(66), anchor="mm")
    d.text((c, c + r * 0.8), f"{low}–{high}", fill=GREEN, font=font(84), anchor="mm")
    return tile


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), CREAM)
    font = lambda size: ImageFont.truetype(font_path, size)
    for name, (text, low, high) in DIALS.items():
        x, y, w, _ = LAYOUT[name]
        sheet.paste(aged(dial(w, font, text, low, high), 0.12), (x, y))
    sheet.save(OUT / "T_Reactor.png")
    arm = np.zeros((SIZE // 8, SIZE // 8, 3), np.uint8)
    arm[..., 0], arm[..., 1] = 255, 140
    Image.fromarray(arm).save(OUT / "T_Reactor_arm.png")


if __name__ == "__main__":
    main(sys.argv[1])
