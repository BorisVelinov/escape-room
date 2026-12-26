"""Рисува табелите на отсеците и стрелките НОС и КЪРМА (T_Passage). Нужни са Pillow и numpy.

Пускане: uv run --with pillow --with numpy python Tools/models/passage_signs.py <път до Roboto-Bold.ttf>
"""
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from cabin_signs import OUT, aged
from passage_layout import LAYOUT, SECTIONS, SIZE, TEXTS

BLACK, WHITE, YELLOW, RED = (24, 24, 24), (222, 220, 210), (206, 158, 28), (150, 26, 20)
COLORS = {"reactor": (YELLOW, BLACK), "sealed": (RED, WHITE), "console": (RED, WHITE), "port": (WHITE, BLACK), "starboard": (WHITE, BLACK),
          "danev": (WHITE, BLACK), "bow": (WHITE, BLACK), "stern": (WHITE, BLACK)}


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), WHITE)
    font = lambda size: ImageFont.truetype(font_path, size)

    def fit(d, text, size, width):
        while d.textlength(text, font=font(size)) > width:
            size -= 2
        return font(size)

    def put(name, tile):
        sheet.paste(aged(tile, 0.25), LAYOUT[name][:2])

    for name, text in TEXTS.items():
        back, ink = COLORS.get(name, (BLACK, WHITE))
        w, h = LAYOUT[name][2:]
        tile = Image.new("RGB", (w, h), back)
        d = ImageDraw.Draw(tile)
        d.rounded_rectangle((8, 8, w - 9, h - 9), 16, outline=ink, width=6)
        if "◄" in text:
            left, right = text.strip("◄► ").split()
            for x, way in ((60, -1), (w - 60, 1)):
                d.polygon([(x + way * 26, h / 2), (x - way * 26, h / 2 - 40), (x - way * 26, h / 2 + 40)], fill=ink)
            d.text((110, h / 2), left, fill=ink, font=font(92), anchor="lm")
            d.text((w - 110, h / 2), right, fill=ink, font=font(92), anchor="rm")
            d.line((w / 2, 36, w / 2, h - 36), fill=ink, width=5)
        else:
            d.text((w / 2, h / 2), text, fill=ink, font=fit(d, text, 104, w * 0.88), anchor="mm")
        put(name, tile)
    for k in range(4):
        tile = Image.new("RGB", (256, 256), YELLOW)
        d = ImageDraw.Draw(tile)
        d.rectangle((10, 10, 245, 245), outline=BLACK, width=8)
        d.text((128, 128), str(k + 1), fill=BLACK, font=font(190), anchor="mm")
        put(f"shaft_{k + 1}", tile)

    # Схемата на отсеците: носът е вдясно, както го вижда гледащият към левия борд.
    w, h = LAYOUT["map"][2:]
    tile = Image.new("RGB", (w, h), WHITE)
    d = ImageDraw.Draw(tile)
    d.text((w / 2, 50), "НЕРЕЙ: ОТСЕЦИ", fill=BLACK, font=font(52), anchor="mm")
    d.rounded_rectangle((30, 110, w - 31, 290), 88, outline=BLACK, width=7)
    wide = (w - 60) / len(SECTIONS)
    for i, text in enumerate(SECTIONS):
        x = 30 + wide * i
        if i:
            d.line((x, 112, x, 288), fill=BLACK, width=7)
        d.text((x + wide / 2, 200), text, fill=BLACK, font=fit(d, text, 26, wide * 0.8), anchor="mm")
    d.text((40, 340), "КЪРМА", fill=BLACK, font=font(40), anchor="lm")
    d.text((w - 40, 340), "НОС", fill=BLACK, font=font(40), anchor="rm")
    put("map", tile)
    sheet.save(OUT / "T_Passage.png")
    arm = np.zeros((SIZE // 8, SIZE // 8, 3), np.uint8)
    arm[..., 0], arm[..., 1] = 255, 140
    Image.fromarray(arm).save(OUT / "T_Passage_arm.png")


if __name__ == "__main__":
    main(sys.argv[1])
