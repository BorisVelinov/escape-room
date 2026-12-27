"""Рисува скалите, табелите и предупрежденията на загадка 5 (T_Reactor). Нужни са Pillow и numpy.

Пускане: uv run --with pillow --with numpy python Tools/models/reactor_signs.py <път до Roboto-Bold.ttf>
"""
import math
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from cabin_signs import OUT, aged
from reactor_layout import DIAL_MAXIMUM, DIALS, LAYOUT, LEVERS, PLATES, SIZE, SMALL

CREAM, BLACK, GREEN, YELLOW, RED, WHITE = (228, 224, 208), (24, 24, 24), (40, 150, 60), (208, 160, 26), (150, 26, 20), (220, 217, 204)


def scale(d, c, r, count, big, draw_text, font, start=135, span=270):
    """Чертичките и цифрите на кръгла скала."""
    point = lambda share, k: (c + math.cos(math.radians(start + span * share)) * r * k, c + math.sin(math.radians(start + span * share)) * r * k)
    for k in range(count + 1):
        main = k % big == 0
        d.line((*point(k / count, 0.75 if main else 0.83), *point(k / count, 0.92)), fill=BLACK, width=max(2, round(r * (0.027 if main else 0.012))))
        if main:
            d.text(point(k / count, 0.6), draw_text(k), fill=BLACK, font=font, anchor="mm")


def dial(size, font, name, low, high):
    tile = Image.new("RGB", (size, size), CREAM)
    d = ImageDraw.Draw(tile)
    c = r = size / 2
    turn = lambda value: 135 + 270 * value / DIAL_MAXIMUM
    ring = lambda k: (c - r * k, c - r * k, c + r * k, c + r * k)
    d.arc(ring(0.92), turn(low), turn(high), fill=GREEN, width=round(r * 0.2))
    d.arc(ring(0.92), 135, 405, fill=BLACK, width=4)
    scale(d, c, r, DIAL_MAXIMUM // 5, 4, lambda k: str(k * 5), font(58))
    d.text((c, c + r * 0.21), name, fill=BLACK, font=font(42), anchor="mm")
    d.text((c, c + r * 0.72), f"{low}–{high}", fill=GREEN, font=font(54), anchor="mm")
    return tile


def trefoil(d, x, y, r):
    d.ellipse((x - r, y - r, x + r, y + r), fill=YELLOW)
    for k in range(3):
        d.pieslice((x - r * 0.92, y - r * 0.92, x + r * 0.92, y + r * 0.92), 60 + 120 * k, 120 + 120 * k, fill=BLACK)
    d.ellipse((x - r * 0.3, y - r * 0.3, x + r * 0.3, y + r * 0.3), fill=YELLOW)
    d.ellipse((x - r * 0.18, y - r * 0.18, x + r * 0.18, y + r * 0.18), fill=BLACK)


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), CREAM)
    font = lambda size: ImageFont.truetype(font_path, size)

    def new(name, back):
        tile = Image.new("RGB", LAYOUT[name][2:], back)
        return tile, ImageDraw.Draw(tile)

    def put(name, tile, amount=0.22):
        sheet.paste(aged(tile, amount), LAYOUT[name][:2])

    for name, (text, low, high) in DIALS.items():
        put(name, dial(LAYOUT[name][2], font, text, low, high), 0.12)

    # Табелите до лостовете: голяма буква, какво мести и какво прави една стъпка нагоре.
    for name, (letter, title, lines) in LEVERS.items():
        tile, d = new(name, CREAM)
        w, h = tile.size
        d.rounded_rectangle((8, 8, w - 9, h - 9), 16, outline=BLACK, width=5)
        d.rounded_rectangle((26, 26, 146, 146), 14, fill=BLACK)
        d.text((86, 86), letter, fill=CREAM, font=font(104), anchor="mm")
        d.text((172, 86), title, fill=BLACK, font=font(72), anchor="lm")
        d.line((26, 166, w - 27, 166), fill=BLACK, width=4)
        d.text((w / 2, 208), "ЕДНА СТЪПКА НАГОРЕ:", fill=RED, font=font(44), anchor="mm")
        for k, line in enumerate(lines):
            what, much = line.rsplit(" ", 1)
            y = 290 + 86 * k
            d.text((40, y), what, fill=BLACK, font=font(58), anchor="lm")
            d.text((w - 40, y), much, fill=BLACK, font=font(68), anchor="rm")
        put(name, tile, 0.18)

    for name, unit in SMALL.items():
        tile, d = new(name, CREAM)
        d.arc((10, 10, 246, 246), 135, 405, fill=BLACK, width=3)
        step = {"volts": 50, "flow": 20, "level": 20, "speed": 5}[name]
        scale(d, 128, 128, 20, 4, lambda k: str(k // 4 * step), font(24))
        d.text((128, 196), unit, fill=BLACK, font=font(24), anchor="mm")
        put(name, tile, 0.15)

    for name, text in PLATES.items():
        tile, d = new(name, BLACK)
        w, h = tile.size
        d.rounded_rectangle((5, 5, w - 6, h - 6), 10, outline=WHITE, width=3)
        d.text((w / 2, h / 2), text, fill=WHITE, font=font(56), anchor="mm")
        put(name, tile)

    tile, d = new("radiation", YELLOW)
    w, h = tile.size
    d.rounded_rectangle((10, 10, w - 11, h - 11), 20, outline=BLACK, width=10)
    trefoil(d, w / 2, 210, 160)
    d.text((w / 2, 424), "ВНИМАНИЕ", fill=BLACK, font=font(68), anchor="mm")
    d.text((w / 2, 494), "РАДИАЦИЯ", fill=BLACK, font=font(68), anchor="mm")
    put("radiation", tile, 0.3)

    tile, d = new("rules", WHITE)
    w, h = tile.size
    d.rectangle((0, 0, w, 84), fill=RED)
    d.text((w / 2, 42), "КОНТРОЛНА ЗАЛА", fill=WHITE, font=font(42), anchor="mm")
    for k, line in enumerate(("Не влизай без", "дозиметър.", "", "Не оставяй пулта", "без дежурен.", "", "При прегряване", "реакторът спира сам.")):
        d.text((30, 128 + k * 50), line, fill=BLACK, font=font(35), anchor="lm")
    put("rules", tile, 0.3)

    tile, d = new("keep_out", RED)
    w, h = tile.size
    d.rounded_rectangle((8, 8, w - 9, h - 9), 16, outline=WHITE, width=6)
    trefoil(d, 104, h / 2, 72)
    d.text(((w + 180) / 2, h / 2), "НЕ ВЛИЗАЙ. РЕАКТОР.", fill=WHITE, font=font(74), anchor="mm")
    put("keep_out", tile, 0.3)

    tile, d = new("glass", BLACK)
    w, h = tile.size
    d.rounded_rectangle((8, 8, w - 9, h - 9), 16, outline=WHITE, width=5)
    d.text((w / 2, h / 2), "ОЛОВНО СТЪКЛО. НЕ УДРЯЙ.", fill=WHITE, font=font(66), anchor="mm")
    put("glass", tile)

    sheet.save(OUT / "T_Reactor.png")
    arm = np.zeros((SIZE // 8, SIZE // 8, 3), np.uint8)
    arm[..., 0], arm[..., 1] = 255, 140
    Image.fromarray(arm).save(OUT / "T_Reactor_arm.png")


if __name__ == "__main__":
    main(sys.argv[1])
