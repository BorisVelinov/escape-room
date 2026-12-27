"""Рисува лицето на стария телефон, картата за реактора, етикета на втората лента и табелата на ключалката (T_Access).

Телефонът е собствен модел без марка. Нужни са Pillow и numpy.
Пускане: uv run --with pillow --with numpy python Tools/models/access_signs.py <път до Roboto-Bold.ttf>
"""
import math
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from access_layout import ARROWS, CLEAR, DOT, KEY, KEYS, LAYOUT, MENU, SCREEN, SIZE
from cabin_signs import ASSETS, OUT, aged

RNG = np.random.default_rng(33)
NAVY, SILVER, INK, BLACK, WHITE, YELLOW = (38, 40, 62), (176, 180, 184), (26, 27, 38), (22, 22, 23), (222, 220, 210), (208, 160, 26)
ZOOM = 2                        # рисува се по-едро и се смалява


def phone(font):
    w, h = (v * ZOOM for v in LAYOUT["phone"][2:])
    dot = DOT * ZOOM
    at = lambda x, y: (w / 2 + x * dot, h / 2 - y * dot)
    grain = RNG.normal(0, 5, (h // 2, w // 2, 1)).repeat(2, 0).repeat(2, 1)
    tile = Image.fromarray(np.clip(np.array(NAVY) + grain, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(tile)

    def oval(x, y, a, b, **style):
        cx, cy = at(x, y)
        d.ellipse((cx - a * dot, cy - b * dot, cx + a * dot, cy + b * dot), **style)
    # Сребърната маска около екрана, която слиза към копчетата.
    oval(0, 1.95, 2.18, 2.95, fill=SILVER, outline=(92, 94, 100), width=5)
    x, y, sw, sh = SCREEN
    x0, y0 = at(x - sw / 2 - 0.22, y + sh / 2 + 0.3)
    x1, y1 = at(x + sw / 2 + 0.22, y - sh / 2 - 0.22)
    d.rounded_rectangle((x0, y0, x1, y1), 0.5 * dot, fill=(20, 21, 28))
    x0, y0 = at(x - sw / 2, y + sh / 2)
    x1, y1 = at(x + sw / 2, y - sh / 2)
    # Мъртъв екран: тъмнозелен, с разлято черно петно и пукнатини от един удар.
    d.rounded_rectangle((x0, y0, x1, y1), 0.12 * dot, fill=(74, 92, 66))
    hit = (x0 + (x1 - x0) * 0.66, y0 + (y1 - y0) * 0.36)
    blot = [(hit[0] + math.cos(t) * r, hit[1] + math.sin(t) * r * 0.8) for t, r in ((2 * math.pi * k / 26, dot * RNG.uniform(0.42, 0.78)) for k in range(26))]
    d.polygon([(min(max(px, x0), x1), min(max(py, y0), y1)) for px, py in blot], fill=(18, 21, 20))
    for k in range(17):
        a = 2 * math.pi * k / 17 + RNG.uniform(-0.12, 0.12)
        px, py = hit
        for step in range(int(RNG.integers(5, 13))):
            a += RNG.uniform(-0.22, 0.22)
            nx, ny = px + math.cos(a) * dot * 0.24, py + math.sin(a) * dot * 0.24
            if not (x0 < nx < x1 and y0 < ny < y1):
                break
            d.line((px, py, nx, ny), fill=(206, 214, 204), width=max(2, 7 - step // 2))
            px, py = nx, ny
    for r in (0.34, 0.68):
        for k in range(13):
            a = 2 * math.pi * k / 13 + RNG.uniform(0, 0.2)
            p = [(hit[0] + math.cos(b) * dot * r, hit[1] + math.sin(b) * dot * r) for b in (a, a + 0.42)]
            if all(x0 < q[0] < x1 and y0 < q[1] < y1 for q in p):
                d.line((*p[0], *p[1]), fill=(170, 180, 168), width=4)
    # Слушалката
    for k in range(5):
        oval((k - 2) * 0.24, 4.72, 0.075, 0.13, fill=(16, 16, 20))
    x, y, a, b = MENU
    oval(x, y, a, b, fill=(206, 208, 210), outline=(70, 72, 80), width=6)
    d.line((*at(-0.5, y), *at(0.5, y)), fill=(64, 150, 196), width=22)
    for (x, y), sign in ((CLEAR, "C"), (ARROWS, "<>")):
        oval(x, y, 0.5, 0.36, fill=(200, 202, 205), outline=(70, 72, 80), width=6)
        d.text(at(x, y), sign, fill=INK, font=font(74), anchor="mm")

    # Издраскано от джоб с ключове.
    for _ in range(90):
        px, py, a, long = RNG.uniform(0, w), RNG.uniform(0, h), RNG.uniform(0, math.pi), RNG.uniform(20, 170)
        d.line((px, py, px + math.cos(a) * long, py + math.sin(a) * long), fill=tuple(int(v) for v in RNG.integers(88, 128, 1).repeat(3)), width=2)
    for digit, letters, x, y, spin in KEYS:
        size = int(1.6 * dot)
        key = Image.new("RGBA", (size, size), (0, 0, 0, 0))
        k = ImageDraw.Draw(key)
        c = size / 2
        a, b = KEY[0] * dot, KEY[1] * dot
        for t in range(10):
            # По-светло отгоре: копчето е леко изпъкнало.
            s = 1 - t * 0.02
            v = 168 + t * 6
            k.ellipse((c - a * s, c - b * s, c + a * s, c + b * s), fill=(v, v + 1, v + 3, 255), outline=(48, 49, 58, 255) if t == 0 else None, width=5)
        big, small = font(124), font(80)
        if letters == "oo":
            k.text((c - a * 0.42, c), digit, fill=INK, font=big, anchor="mm")
            for side in (0.16, 0.52):
                k.ellipse((c + a * side - 18, c - 20, c + a * side + 18, c + 16), outline=INK, width=7)
            k.line((c + a * 0.16, c + 16, c + a * 0.52, c + 16), fill=INK, width=7)
        elif letters in "+^_":
            k.text((c - a * (0.36 if digit != "#" else -0.34), c + (22 if digit == "*" else 0)), digit, fill=INK, font=big, anchor="mm")
            if letters == "^":
                k.polygon([(c - a * 0.4, c - 34), (c - a * 0.4 + 32, c), (c - a * 0.4 + 14, c), (c - a * 0.4 + 14, c + 28), (c - a * 0.4 - 14, c + 28), (c - a * 0.4 - 14, c), (c - a * 0.4 - 32, c)], outline=INK, width=6)
            elif letters == "_":
                k.line((c + a * 0.16, c + 2, c + a * 0.16, c + 24, c + a * 0.6, c + 24, c + a * 0.6, c + 2), fill=INK, width=8)
            else:
                k.text((c + a * 0.36, c), letters, fill=INK, font=small, anchor="mm")
        else:
            # В дясната колона цифрата е отдясно, както при старите телефони.
            right = x > 0.5
            k.text((c + a * (0.58 if right else -0.55), c), digit, fill=INK, font=big, anchor="mm")
            k.text((c - a * 0.22 if right else c + a * 0.26, c + 10), letters, fill=INK, font=small, anchor="mm")
        key = key.rotate(spin, resample=Image.BICUBIC)
        px, py = at(x, y)
        tile.paste(key, (int(px - c), int(py - c)), key)
    return tile.resize(LAYOUT["phone"][2:], Image.LANCZOS)


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), NAVY)
    font = lambda size: ImageFont.truetype(font_path, size)
    hand = lambda size: ImageFont.truetype(str(ASSETS / "Downloads/fonts/BadScript-Regular.ttf"), size)
    sheet.paste(phone(font), LAYOUT["phone"][:2])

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
