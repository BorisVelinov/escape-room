"""Рисува картата за реактора, етикета на втората лента и табелата на ключалката (T_Access). Телефонът е в phone_signs.py.

Нужни са Pillow и numpy.
Пускане: uv run --with pillow --with numpy python Tools/models/access_signs.py <път до Roboto-Bold.ttf>
"""
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from access_layout import LAYOUT, SIZE
from cabin_signs import ASSETS, OUT, aged

BLACK, WHITE, YELLOW = (22, 22, 23), (222, 220, 210), (208, 160, 26)


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), WHITE)
    font = lambda size: ImageFont.truetype(font_path, size)
    hand = lambda size: ImageFont.truetype(str(ASSETS / "Downloads/fonts/BadScript-Regular.ttf"), size)

    def trefoil(d, x, y, r):
        for k in range(3):
            d.pieslice((x - r, y - r, x + r, y + r), 60 + 120 * k, 120 + 120 * k, fill=BLACK)
        d.ellipse((x - r * 0.32, y - r * 0.32, x + r * 0.32, y + r * 0.32), fill=YELLOW)
        d.ellipse((x - r * 0.2, y - r * 0.2, x + r * 0.2, y + r * 0.2), fill=BLACK)

    w, h = LAYOUT["card"][2:]
    tile = Image.new("RGB", (w, h), WHITE)
    d = ImageDraw.Draw(tile)
    d.rectangle((0, 0, w, 190), fill=YELLOW)
    trefoil(d, 116, 96, 76)
    d.text((226, 98), "РЕАКТОР", fill=BLACK, font=font(120), anchor="lm")
    d.text((60, 270), "КАРТА ЗА ДОСТЪП", fill=BLACK, font=font(66), anchor="lm")
    d.text((60, 352), "НЕРЕЙ. ЕКИПАЖ", fill=(90, 88, 82), font=font(44), anchor="lm")
    d.rectangle((0, 470, w, 580), fill=(34, 30, 28))
    put = lambda name, one, amount: sheet.paste(aged(one, amount), LAYOUT[name][:2])
    put("card", tile, 0.22)

    w, h = LAYOUT["tape"][2:]
    tile = Image.new("RGB", (w, h), (222, 216, 196))
    ImageDraw.Draw(tile).text((w / 2, h / 2), "Реакторът. Капитанът", fill=(30, 38, 82), font=hand(74), anchor="mm")
    put("tape", tile, 0.25)

    w, h = LAYOUT["sign"][2:]
    tile = Image.new("RGB", (w, h), WHITE)
    d = ImageDraw.Draw(tile)
    d.rounded_rectangle((10, 10, w - 11, h - 11), 18, outline=BLACK, width=7)
    d.text((w / 2, 82), "ДОСТЪП ДО РЕАКТОРА", fill=BLACK, font=font(82), anchor="mm")
    d.text((w / 2, 178), "КАРТА + ДУМА ОТ 4 БУКВИ", fill=BLACK, font=font(66), anchor="mm")
    put("sign", tile, 0.28)

    sheet.save(OUT / "T_Access.png")
    arm = np.zeros((SIZE // 8, SIZE // 8, 3), np.uint8)
    arm[..., 0], arm[..., 1] = 255, 120
    Image.fromarray(arm).save(OUT / "T_Access_arm.png")


if __name__ == "__main__":
    main(sys.argv[1])
