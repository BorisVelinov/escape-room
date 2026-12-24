"""Рисува табелите и скалите на уредите в една картинка. Нужен е Pillow.

Пускане: uv run --with pillow --with numpy python Tools/models/signs.py <път до Roboto-Bold.ttf>
"""
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from sign_layout import LAYOUT, SIZE

OUT = Path(__file__).resolve().parents[2] / "SourceAssets" / "Textures"

CREAM, BLACK, RED, YELLOW, GREEN, WHITE = (214, 204, 176), (24, 24, 24), (150, 26, 20), (206, 158, 28), (28, 84, 56), (222, 220, 210)


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), CREAM)
    font = lambda size: ImageFont.truetype(font_path, size)

    def sign(name, back, ink, lines, border=True):
        x, y, w, h = LAYOUT[name]
        tile = Image.new("RGB", (w, h), back)
        d = ImageDraw.Draw(tile)
        if border:
            d.rounded_rectangle((10, 10, w - 11, h - 11), 18, outline=ink, width=7)
        for text, size, cx, cy in lines:
            f = font(size)
            while d.textlength(text, font=f) > w * 0.9 * min(1, 2 * min(cx, 1 - cx)):
                size -= 2
                f = font(size)
            d.text((w * cx, h * cy), text, fill=ink, font=f, anchor="mm")
        sheet.paste(tile, (x, y))
        return d, tile, (x, y)

    sign("compartment", WHITE, BLACK, [("ЕЛЕКТРООТСЕК", 128, 0.5, 0.5)])
    d, tile, at = sign("voltage", YELLOW, BLACK, [("ВНИМАНИЕ", 110, 0.66, 0.3), ("ВИСОКО", 84, 0.66, 0.55), ("НАПРЕЖЕНИЕ", 84, 0.66, 0.76)])
    d.polygon([(190, 90), (350, 400), (30, 400)], outline=BLACK, width=22)
    d.polygon([(205, 175), (150, 300), (188, 300), (165, 385), (235, 268), (196, 268), (222, 175)], fill=BLACK)
    sheet.paste(tile, at)
    sign("panel", BLACK, WHITE, [("ГЛАВНО ТАБЛО", 100, 0.5, 0.5)])
    sign("gas", RED, WHITE, [("ПОЖАРОГАСЕНЕ С ГАЗ", 88, 0.5, 0.25), ("ПРИ СИРЕНА СЛОЖИ МАСКА", 66, 0.5, 0.53), ("И НАПУСНИ ОТСЕКА", 66, 0.5, 0.75)])
    sign("exit", GREEN, WHITE, [("ИЗХОД", 130, 0.5, 0.5)])
    sign("door", WHITE, RED, [("ВОДОНЕПРОНИЦАЕМА", 72, 0.5, 0.24), ("ВРАТА", 72, 0.5, 0.48), ("ДРЪЖ СВОБОДНО", 60, 0.5, 0.76)])
    for name, back, ink, text in (("water", (30, 92, 60), WHITE, "МОРСКА ВОДА  ►"), ("air", (40, 84, 140), WHITE, "◄  ВЪЗДУХ"), ("hydraulics", (120, 70, 30), WHITE, "ХИДРАВЛИКА  ►")):
        sign(name, back, ink, [(text.replace("►", "").replace("◄", "").strip(), 78, 0.5, 0.5)], border=False)
        x, y, w, h = LAYOUT[name]
        d = ImageDraw.Draw(sheet)
        right = "►" in text
        for k in (0.05, 0.95):
            cx, cy, s = x + w * k, y + h / 2, 26 if right else -26
            d.polygon([(cx - s, cy - 34), (cx + s, cy), (cx - s, cy + 34)], fill=ink)
    sign("lights", BLACK, WHITE, [("МРЕЖА", 58, 0.18, 0.5), ("ТОВАР", 58, 0.5, 0.5), ("ИЗОЛАЦИЯ", 58, 0.82, 0.5)], border=False)
    sign("extinguisher", RED, WHITE, [("ПОЖАРО-", 92, 0.5, 0.36), ("ГАСИТЕЛ", 92, 0.5, 0.64)])
    x, y, w, h = LAYOUT["stripes"]
    d = ImageDraw.Draw(sheet)
    d.rectangle((x, y, x + w - 1, y + h - 1), fill=YELLOW)
    tile = Image.new("RGB", (w, h), YELLOW)
    t = ImageDraw.Draw(tile)
    for k in range(-2, 14):
        t.polygon([(k * 128, h), (k * 128 + 64, h), (k * 128 + 64 + h, 0), (k * 128 + h, 0)], fill=BLACK)
    sheet.paste(tile, (x, y))

    # Лист с нечетливи бележки за клипборда.
    x, y, w, h = LAYOUT["sheet"]
    d.rectangle((x, y, x + w, y + h), fill=(196, 188, 160))
    rng = np.random.default_rng(5)
    for row in range(12):
        end = x + 30 + int(rng.integers(260, 440))
        d.line((x + 30, y + 22 + row * 19, end, y + 22 + row * 19), fill=(70, 70, 86), width=5)

    for name, unit, top, step in (("volt_dial", "V", 500, 100), ("amp_dial", "A", 200, 50), ("pressure_dial", "bar", 10, 2)):
        x, y, w, h = LAYOUT[name]
        d.rectangle((x, y, x + w - 1, y + h - 1), fill=BLACK)
        cx, cy, r = x + w / 2, y + h / 2, w * 0.47
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(226, 222, 204))
        d.arc((cx - r * 0.82, cy - r * 0.82, cx + r * 0.82, cy + r * 0.82), 360 - 45 - 50, 45, fill=RED, width=16)
        count = top // step
        for k in range(count * 5 + 1):
            a = math.radians(135 + 270 * k / (count * 5))
            big = k % 5 == 0
            r0, r1 = r * (0.74 if big else 0.82), r * 0.92
            d.line((cx + math.cos(a) * r0, cy + math.sin(a) * r0, cx + math.cos(a) * r1, cy + math.sin(a) * r1), fill=BLACK, width=9 if big else 4)
            if big:
                d.text((cx + math.cos(a) * r * 0.57, cy + math.sin(a) * r * 0.57), str(k // 5 * step), fill=BLACK, font=font(44), anchor="mm")
        d.text((cx, cy + r * 0.38), unit, fill=BLACK, font=font(78), anchor="mm")

    # Години употреба: неравен прах, драскотини, потъмнели ръбове.
    data = np.asarray(sheet).astype(np.float32) / 255
    def cloud(cells):
        small = Image.fromarray((rng.random((cells, cells)) * 255).astype(np.uint8))
        return np.asarray(small.resize((SIZE, SIZE), Image.BICUBIC)).astype(np.float32) / 255
    dirt = 0.5 * cloud(12) + 0.3 * cloud(48) + 0.2 * cloud(256)
    data *= (0.62 + 0.5 * dirt)[..., None]
    scratches = Image.new("L", (SIZE, SIZE), 0)
    d = ImageDraw.Draw(scratches)
    for _ in range(420):
        sx, sy = rng.integers(0, SIZE, 2)
        a, length = rng.uniform(0, 6.28), rng.uniform(10, 120)
        d.line((sx, sy, sx + math.cos(a) * length, sy + math.sin(a) * length), fill=int(rng.integers(40, 150)), width=1)
    worn = np.asarray(scratches.filter(ImageFilter.GaussianBlur(0.6))).astype(np.float32)[..., None] / 255
    chips = np.clip((dirt - 0.785) * 14, 0, 1)[..., None]
    data = data * (1 - worn) + np.array([0.42, 0.40, 0.36]) * worn
    data = data * (1 - chips) + np.array([0.16, 0.09, 0.055]) * chips
    OUT.mkdir(parents=True, exist_ok=True)
    Image.fromarray((np.clip(data, 0, 1) * 255).astype(np.uint8)).save(OUT / "T_Signs.png")
    rough = np.clip(0.48 + 0.3 * dirt + 0.25 * chips[..., 0], 0, 1)
    arm = np.stack([np.ones_like(rough), rough, np.zeros_like(rough)], -1)
    Image.fromarray((arm * 255).astype(np.uint8)).save(OUT / "T_Signs_ARM.png")


if __name__ == "__main__":
    main(sys.argv[1])
