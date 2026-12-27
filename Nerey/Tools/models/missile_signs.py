"""Рисува табелите, номерата и надписите на загадка 6 (T_Missile). Нужни са Pillow и numpy.

Пускане: uv run --with pillow --with numpy python Tools/models/missile_signs.py <път до Roboto-Bold.ttf>
"""
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from cabin_signs import OUT, aged
from missile_layout import LAYOUT, SIZE

CREAM, BLACK, YELLOW, RED, WHITE = (226, 222, 206), (22, 22, 23), (205, 156, 24), (146, 24, 18), (220, 217, 204)


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), BLACK)
    font = lambda size: ImageFont.truetype(font_path, size)

    def new(name, back):
        tile = Image.new("RGB", LAYOUT[name][2:], back)
        return tile, ImageDraw.Draw(tile), *tile.size

    def put(name, tile, amount=0.25):
        sheet.paste(aged(tile, amount), LAYOUT[name][:2])

    def fit(d, at, text, size, fill, limit):
        while d.textlength(text, font=font(size)) > limit:
            size -= 2
        d.text(at, text, fill=fill, font=font(size), anchor="mm")

    def warning(name, sign, *lines):
        """Жълта табела: триъгълник със знак и до три реда."""
        tile, d, w, h = new(name, YELLOW)
        d.rounded_rectangle((12, 12, w - 13, h - 13), 22, outline=BLACK, width=10)
        d.polygon(((w / 2, 48), (w / 2 + 128, 262), (w / 2 - 128, 262)), fill=BLACK)
        d.polygon(((w / 2, 92), (w / 2 + 92, 242), (w / 2 - 92, 242)), fill=YELLOW)
        sign(d, w / 2)
        for k, line in enumerate(lines):
            fit(d, (w / 2, 318 + k * 62 + (31 if len(lines) == 2 else 0)), line, 56, BLACK, w - 70)
        put(name, tile, 0.32)

    def mark(d, x):
        d.polygon(((x - 13, 138), (x + 13, 138), (x + 7, 198), (x - 7, 198)), fill=BLACK)
        d.ellipse((x - 10, 208, x + 10, 228), fill=BLACK)

    def bolt(d, x):
        d.polygon(((x + 12, 124), (x - 30, 190), (x - 4, 190), (x - 16, 234), (x + 30, 172), (x + 4, 172)), fill=BLACK)

    for k in range(4):
        tile, d, w, h = new(f"num_{k + 1}", BLACK)
        d.rounded_rectangle((16, 16, w - 17, h - 17), 30, outline=WHITE, width=12)
        d.text((w / 2, h / 2 + 34), str(k + 1), fill=WHITE, font=font(400), anchor="mm")
        d.text((w / 2, 70), "ШАХТА", fill=WHITE, font=font(66), anchor="mm")
        put(f"num_{k + 1}", tile, 0.4)
        tile, d, w, h = new(f"missile_{k + 1}", CREAM)
        d.rounded_rectangle((8, 8, w - 9, h - 9), 14, outline=BLACK, width=5)
        d.text((w / 2, h / 2), f"РАКЕТА {k + 1}", fill=BLACK, font=font(88), anchor="mm")
        put(f"missile_{k + 1}", tile, 0.18)
    for k in range(2):
        tile, d, w, h = new(f"lock_{k + 1}", RED)
        d.rounded_rectangle((8, 8, w - 9, h - 9), 14, outline=WHITE, width=5)
        d.text((w / 2, h / 2), f"КЛЮЧ {k + 1}", fill=WHITE, font=font(100), anchor="mm")
        put(f"lock_{k + 1}", tile, 0.2)
    for k in range(6):
        tile, d, w, h = new(f"locker_{k + 1}", CREAM)
        d.rounded_rectangle((8, 8, w - 9, h - 9), 14, outline=BLACK, width=6)
        d.text((w / 2, h / 2), str(k + 1), fill=BLACK, font=font(150), anchor="mm")
        put(f"locker_{k + 1}", tile, 0.25)

    warning("warn_hatch", mark, "НЕ СТОЙ", "ПОД КАПАЦИТЕ", "НА ШАХТИТЕ")
    warning("warn_pressure", mark, "ВИСОКО", "НАЛЯГАНЕ")
    warning("warn_volt", bolt, "ОПАСНО", "НАПРЕЖЕНИЕ")
    warning("warn_auth", mark, "САМО ЗА", "ДЕЖУРНИТЕ", "ПО ПУЛТ")

    tile, d, w, h = new("two_keys", RED)
    d.rounded_rectangle((12, 12, w - 13, h - 13), 22, outline=WHITE, width=9)
    for k, line in enumerate(("ДВАТА КЛЮЧА", "СЕ ДЪРЖАТ ЗАВЪРТЕНИ", "ЕДНОВРЕМЕННО")):
        fit(d, (w / 2, 92 + k * 116), line, 104, WHITE, w - 90)
    put("two_keys", tile, 0.22)

    tile, d, w, h = new("reverse", CREAM)
    d.rounded_rectangle((8, 8, w - 9, h - 9), 14, outline=RED, width=8)
    fit(d, (w / 2, h / 2), "СПИРАНЕ: В ОБРАТЕН РЕД", 90, RED, w - 70)
    put("reverse", tile, 0.18)

    # Шарката се повтаря без шев: ширината е точно 8 стъпки.
    tile, d, w, h = new("hazard", YELLOW)
    for k in range(-2, 10):
        d.polygon(((k * 128, h), (k * 128 + 64, h), (k * 128 + 192, 0), (k * 128 + 128, 0)), fill=BLACK)
    put("hazard", tile, 0.35)

    for name, text, back, ink in (("tools", "ИНСТРУМЕНТИ", BLACK, WHITE), ("tube", "ХИДРАВЛИКА", BLACK, WHITE), ("launch", "ПУЛТ ЗА ИЗСТРЕЛВАНЕ", BLACK, WHITE)):
        tile, d, w, h = new(name, back)
        d.rounded_rectangle((7, 7, w - 8, h - 8), 12, outline=ink, width=4)
        fit(d, (w / 2, h / 2), text, 76, ink, w - 50)
        put(name, tile)

    sheet.save(OUT / "T_Missile.png")
    arm = np.zeros((SIZE // 8, SIZE // 8, 3), np.uint8)
    arm[..., 0], arm[..., 1] = 255, 150
    Image.fromarray(arm).save(OUT / "T_Missile_arm.png")


if __name__ == "__main__":
    main(sys.argv[1])
