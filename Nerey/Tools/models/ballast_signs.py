"""Рисува табелите и скалите на загадка 7 (T_Ballast) и покритието на външния корпус (T_HullTile). Нужни са Pillow и numpy.

Пускане: uv run --with pillow --with numpy python Tools/models/ballast_signs.py <път до Roboto-Bold.ttf>
"""
import math
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from ballast_layout import LAYOUT, MAP, SIZE, WIDE
from cabin_signs import OUT, aged
from reactor_signs import scale

CREAM, BLACK, YELLOW, RED, WHITE, BLUE = (228, 224, 208), (22, 22, 23), (205, 156, 24), (146, 24, 18), (220, 217, 204), (28, 66, 104)


def tiles(size=2048, count=6):
    """Гумени плочки: фуги, драскотини, паднали парчета. Една картинка е 3.6 метра."""
    rng = np.random.default_rng(11)
    step = size / count
    base, high = np.zeros((size, size), np.float32), np.ones((size, size), np.float32)
    y, x = np.mgrid[0:size, 0:size].astype(np.float32)
    for row in range(count):
        for col in range(count):
            box = np.s_[round(row * step):round((row + 1) * step), round(col * step):round((col + 1) * step)]
            base[box] = 0.5 + rng.uniform(-0.09, 0.09)
            high[box] = 0.86 + rng.uniform(0, 0.14)
            if rng.random() < 0.05:
                base[box], high[box] = 0.34, 0.45
    edge = np.minimum.reduce([x % step, step - x % step, y % step, step - y % step])
    groove = np.clip(edge / 7, 0, 1)
    marks = Image.new("L", (size, size), 0)
    d = ImageDraw.Draw(marks)
    for _ in range(170):
        px, py, a, long = rng.uniform(0, size), rng.uniform(0, size), rng.normal(0.1, 0.5), rng.exponential(130) + 20
        d.line((px, py, px + math.cos(a) * long, py + math.sin(a) * long), fill=int(rng.uniform(60, 230)), width=int(rng.choice((1, 1, 2, 3))))
    marks = np.asarray(marks.filter(ImageFilter.GaussianBlur(0.8))).astype(np.float32) / 255
    noise = rng.normal(0, 1, (size, size)).astype(np.float32)
    fine = sum(np.roll(noise, (i, k), (0, 1)) for i in (-1, 0, 1) for k in (-1, 0, 1)) / 9 * 2.2
    broad = np.asarray(Image.fromarray(rng.normal(0, 1, (32, 32)).astype(np.float32)).resize((size, size), Image.BICUBIC)) * 0.05
    color = np.clip((base + broad + fine * 0.05) * (0.35 + 0.65 * groove) + marks * 0.3, 0, 1)
    height = high * groove * 6 + fine * 0.7 - marks * 1.6
    gx, gy = np.roll(height, -1, 1) - np.roll(height, 1, 1), np.roll(height, -1, 0) - np.roll(height, 1, 0)
    normal = np.stack([-gx, -gy, np.full_like(gx, 2.4)], -1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
    save = lambda data, name: Image.fromarray((np.clip(data, 0, 1) * 255).astype(np.uint8)).save(OUT / f"{name}.png")
    save(np.repeat(color[..., None], 3, -1), "T_HullTile_diffuse")
    save(normal * 0.5 + 0.5, "T_HullTile_nor_dx")
    # AO, грапавост, и къде е фугата: там се задържа тиня.
    save(np.stack([0.4 + 0.6 * groove, np.clip(0.72 + fine * 0.08 - marks * 0.25, 0, 1), 1 - groove], -1), "T_HullTile_arm")


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), CREAM)
    font = lambda size: ImageFont.truetype(font_path, size)

    def new(name, back):
        tile = Image.new("RGB", LAYOUT[name][2:], back)
        return tile, ImageDraw.Draw(tile), *tile.size

    def put(name, tile, amount=0.2):
        sheet.paste(aged(tile, amount), LAYOUT[name][:2])

    def fit(d, at, text, size, fill, limit):
        while d.textlength(text, font=font(size)) > limit:
            size -= 2
        d.text(at, text, fill=fill, font=font(size), anchor="mm")

    # Подводницата отгоре. Шахтите са там, където са бутоните.
    tile, d, w, h = new("map", CREAM)
    k, cx, cy = w / MAP[0], w / 2, h / 2
    d.rounded_rectangle((7, 7, w - 8, h - 8), 14, outline=BLACK, width=5)
    hull = [(cx + 15.6 * k * math.sin(t), cy - 16 * k - 6.4 * k * math.cos(t)) for t in (math.pi * (i / 24 - 0.5) for i in range(25))]
    hull += [(cx + 15.6 * k, cy + 15 * k), (cx + 5 * k, cy + 23.4 * k), (cx - 5 * k, cy + 23.4 * k), (cx - 15.6 * k, cy + 15 * k)]
    # Бутоните стоят върху корпуса: контурът минава извън тях.
    d.polygon([(cx + (x - cx) * 1.24, y) for x, y in hull], fill=(196, 194, 180), outline=BLACK, width=6)
    d.line((cx, cy - 14 * k, cx, cy + 18 * k), fill=(120, 118, 108), width=3)
    d.line((cx - 13 * k, cy, cx + 13 * k, cy), fill=(120, 118, 108), width=3)
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = cx + sx * 13 * k, cy + sy * 14 * k
            d.ellipse((x - 6.4 * k, y - 6.4 * k, x + 6.4 * k, y + 6.4 * k), fill=CREAM, outline=BLACK, width=5)
    d.polygon(((cx, cy - 21.4 * k), (cx - 20, cy - 19 * k), (cx + 20, cy - 19 * k)), fill=RED)
    d.text((cx, cy - 17 * k), "НОС", fill=BLACK, font=font(44), anchor="mm")
    d.text((cx, cy + 20.6 * k), "КЪРМА", fill=BLACK, font=font(40), anchor="mm")
    for x, text in ((cx - 16 * k, "ЛЯВО"), (cx + 16 * k, "ДЯСНО")):
        side = Image.new("L", (240, 50), 0)
        ImageDraw.Draw(side).text((120, 25), text, fill=255, font=font(40), anchor="mm")
        side = side.rotate(90 if x < cx else -90, expand=True)
        tile.paste(BLACK, (int(x - side.width / 2), int(cy - side.height / 2)), side)
    put("map", tile, 0.18)

    # Уредът за наклона: едно деление е 4.6 см, лицето е с радиус 22.6 см.
    tile, d, w, h = new("dial", (30, 32, 33))
    c, k = w / 2, w / 2 / 22.6
    for ring in range(1, 5):
        r = ring * 4.6 * k
        d.ellipse((c - r, c - r, c + r, c + r), outline=WHITE if ring % 2 == 0 else (120, 120, 114), width=4 if ring % 2 == 0 else 2)
    r = 1.5 * k
    d.ellipse((c - r * 1.5, c - r * 1.5, c + r * 1.5, c + r * 1.5), outline=(60, 170, 80), width=8)
    d.line((c - 18.4 * k, c, c + 18.4 * k, c), fill=WHITE, width=3)
    d.line((c, c - 18.4 * k, c, c + 18.4 * k), fill=WHITE, width=3)
    for value in (2, 4):
        d.text((c + value * 4.6 * k * 0.707 + 14, c - value * 4.6 * k * 0.707 - 12), str(value), fill=WHITE, font=font(34), anchor="mm")
    for dx, dy, text in ((0, -20.4, "НОС"), (0, 20.4, "КЪРМА")):
        d.text((c + dx * k, c + dy * k), text, fill=YELLOW, font=font(38), anchor="mm")
    for dx, text in ((-20.4, "ЛЯВО"), (20.4, "ДЯСНО")):
        side = Image.new("L", (200, 46), 0)
        ImageDraw.Draw(side).text((100, 23), text, fill=255, font=font(36), anchor="mm")
        side = side.rotate(90 if dx < 0 else -90, expand=True)
        tile.paste(YELLOW, (int(c + dx * k - side.width / 2), int(c - side.height / 2)), side)
    put("dial", tile, 0.1)

    for name, unit, top in (("level", "%", 100), ("pressure", "бар", 25), ("flow", "м³/мин", 10)):
        tile, d, w, h = new(name, CREAM)
        scale(d, w / 2, w / 2, 20, 5, lambda i, top=top: f"{top * i / 20:g}", font(25))
        d.text((w / 2, h * 0.63), unit, fill=BLACK, font=font(20), anchor="mm")
        put(name, tile, 0.15)

    def warning(name, lines, sign):
        tile, d, w, h = new(name, YELLOW)
        d.rounded_rectangle((8, 8, w - 9, h - 9), 16, outline=BLACK, width=7)
        d.polygon(((w / 2, 30), (w / 2 + 92, 186), (w / 2 - 92, 186)), fill=BLACK)
        d.polygon(((w / 2, 62), (w / 2 + 66, 172), (w / 2 - 66, 172)), fill=YELLOW)
        d.text((w / 2, 134), sign, fill=BLACK, font=font(88), anchor="mm")
        for i, line in enumerate(lines):
            fit(d, (w / 2, 232 + i * 52), line, 46, BLACK, w - 40)
        put(name, tile, 0.32)

    warning("slippery", ("ВНИМАНИЕ", "ХЛЪЗГАВ", "ПОД"), "!")
    warning("valve_warn", ("НЕ ОТВАРЯЙ", "ПОД", "НАЛЯГАНЕ"), "!")

    tile, d, w, h = new("rule", CREAM)
    d.rounded_rectangle((8, 8, w - 9, h - 9), 14, outline=RED, width=8)
    fit(d, (w / 2, 58), "ПАЗИ РАВНОВЕСИЕТО", 66, RED, w - 60)
    fit(d, (w / 2, 126), "СРЕЩУПОЛОЖНИТЕ ШАХТИ СЕ УРАВНОВЕСЯВАТ", 60, BLACK, w - 60)
    put("rule", tile, 0.16)
    tile, d, w, h = new("release", RED)
    d.rounded_rectangle((8, 8, w - 9, h - 9), 14, outline=WHITE, width=6)
    fit(d, (w / 2, 66), "ОСВОБОДИ", 88, WHITE, w - 60)
    fit(d, (w / 2, 138), "ДРЪЖ 3 СЕКУНДИ", 46, WHITE, w - 60)
    put("release", tile, 0.2)
    for name, text in WIDE.items():
        pipe = name in ("sea", "air", "drain") or name.startswith("tank")
        back = BLUE if name == "sea" else (92, 96, 98) if pipe else BLACK
        tile, d, w, h = new(name, back)
        d.rounded_rectangle((6, 6, w - 7, h - 7), 10, outline=WHITE, width=4)
        fit(d, (w / 2, h / 2), text, 62, WHITE, w - 44)
        put(name, tile, 0.24)

    sheet.save(OUT / "T_Ballast.png")
    arm = np.zeros((SIZE // 8, SIZE // 8, 3), np.uint8)
    arm[..., 0], arm[..., 1] = 255, 140
    Image.fromarray(arm).save(OUT / "T_Ballast_arm.png")
    tiles()


if __name__ == "__main__":
    main(sys.argv[1])
