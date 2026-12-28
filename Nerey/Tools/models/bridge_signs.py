"""Рисува табелите, скалите, морската карта (T_Bridge) и светещите картини по шкафовете на мостика (T_Bridge_Screen). Нужни са Pillow и numpy.

Пускане: uv run --with pillow --with numpy python Tools/models/bridge_signs.py <път до Roboto-Bold.ttf>
"""
import math
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from bridge_layout import LAYOUT, SIZE, WIDE
from cabin_signs import OUT, aged
from reactor_signs import scale

CREAM, BLACK, YELLOW, RED, WHITE = (228, 224, 208), (22, 22, 23), (205, 156, 24), (146, 24, 18), (220, 217, 204)
GREEN, AMBER = (70, 255, 140), (255, 176, 60)


def relief(w, h, seed, cells):
    """Гладък измислен релеф от 0 до 1."""
    rng = np.random.default_rng(seed)
    total = np.zeros((h, w), np.float32)
    for k, share in enumerate((1.0, 0.5, 0.25)):
        n = cells * 2 ** k
        total += np.asarray(Image.fromarray(rng.random((n, round(n * w / h))).astype(np.float32)).resize((w, h), Image.BICUBIC)) * share
    return (total - total.min()) / (total.max() - total.min())


def main(font_path):
    font = lambda size: ImageFont.truetype(font_path, size)
    sheet = Image.new("RGB", (SIZE, SIZE), CREAM)

    def new(name, back):
        tile = Image.new("RGB", LAYOUT[name][2:], back)
        return tile, ImageDraw.Draw(tile), *tile.size

    def put(name, tile, amount=0.2):
        sheet.paste(aged(tile, amount), LAYOUT[name][:2])

    def fit(d, at, text, size, fill, limit, anchor="mm"):
        while d.textlength(text, font=font(size)) > limit:
            size -= 2
        d.text(at, text, fill=fill, font=font(size), anchor=anchor)

    # Морската карта: измислени дълбочини, без истински бряг и без каналите от загадката.
    tile, d, w, h = new("chart", (222, 226, 214))
    land = relief(w, h, 5, 3)
    data = np.asarray(tile).astype(np.float32)
    for edge, shade in ((0.35, 0.96), (0.5, 0.92), (0.65, 0.87)):
        data[land > edge] = data[land > edge] * np.array([shade - 0.05, shade, shade + 0.02])
    lines = np.abs((land * 16) % 1 - 0.5) > 0.47
    data[lines] = data[lines] * 0.62
    tile = Image.fromarray(np.clip(data, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(tile)
    for x in range(0, w, 150):
        d.line((x, 0, x, h), fill=(150, 150, 140), width=2)
    for y in range(0, h, 133):
        d.line((0, y, w, y), fill=(150, 150, 140), width=2)
    rng = np.random.default_rng(9)
    for _ in range(90):
        x, y = rng.integers(20, w - 40), rng.integers(20, h - 30)
        d.text((x, y), str(int(200 + 900 * (1 - land[y, x]))), fill=(70, 72, 74), font=font(17))
    cx, cy = 1010, 610
    for r in (120, 96):
        d.ellipse((cx - r, cy - r, cx + r, cy + r), outline=(130, 40, 60), width=3)
    for k in range(36):
        t = math.radians(k * 10)
        d.line((cx + 96 * math.sin(t), cy - 96 * math.cos(t), cx + (120 if k % 3 == 0 else 108) * math.sin(t), cy - (120 if k % 3 == 0 else 108) * math.cos(t)), fill=(130, 40, 60), width=3)
    d.polygon(((cx, cy - 90), (cx - 10, cy), (cx + 10, cy)), fill=(130, 40, 60))
    track = [(90, 700), (260, 560), (420, 520), (560, 380), (700, 330)]
    d.line(track, fill=(40, 44, 60), width=4)
    for k, p in enumerate(track):
        d.ellipse((p[0] - 7, p[1] - 7, p[0] + 7, p[1] + 7), outline=(40, 44, 60), width=3)
        d.text((p[0] + 12, p[1] + 6), f"ден {67 + k}", fill=(40, 44, 60), font=font(20))
    d.rectangle((40, 40, 520, 128), fill=(232, 232, 222), outline=BLACK, width=3)
    fit(d, (280, 70), "СЕВЕРЕН АТЛАНТИК", 40, BLACK, 440)
    fit(d, (280, 108), "дълбочини в метри", 24, BLACK, 440)
    d.rectangle((8, 8, w - 9, h - 9), outline=BLACK, width=4)
    put("chart", tile, 0.12)

    # Делението до лоста за скорост: далечното е най-бързо.
    tile, d, w, h = new("telegraph", BLACK)
    d.rounded_rectangle((6, 6, w - 7, h - 7), 12, outline=WHITE, width=4)
    for k, (text, color) in enumerate((("ПЪЛЕН", RED), ("СРЕДЕН", (60, 130, 74)), ("БАВЕН", (60, 130, 74)), ("СТОП", WHITE))):
        y = 82 + k * 132
        d.rounded_rectangle((20, y - 50, w - 20, y + 50), 10, fill=color)
        fit(d, (w / 2, y), text, 52, BLACK if color == WHITE else WHITE, w - 60)
    put("telegraph", tile, 0.18)

    tile, d, w, h = new("lock", RED)
    d.rounded_rectangle((8, 8, w - 9, h - 9), 14, outline=WHITE, width=6)
    fit(d, (w / 2, 74), "СПРИ И ЗАКЛЮЧИ", 80, WHITE, w - 60)
    fit(d, (w / 2, 156), "КУРСА", 80, WHITE, w - 60)
    put("lock", tile, 0.2)

    for name, unit, top, zones in (("depth", "м", 400, ()), ("speed", "м/с", 20, ()), ("battery", "%", 100, ()), ("trim", "°", 10, ()), ("oxygen", "%", 30, ()), ("volt", "В", 500, ()), ("pressure", "бар", 40, ())):
        tile, d, w, h = new(name, CREAM)
        scale(d, w / 2, w / 2, 20, 5, lambda i, top=top: f"{top * i / 20:g}", font(27))
        d.text((w / 2, h * 0.63), unit, fill=BLACK, font=font(24), anchor="mm")
        put(name, tile, 0.15)
    tile, d, w, h = new("compass", BLACK)
    c = w / 2
    for k in range(72):
        t = math.radians(k * 5)
        r = 108 if k % 6 == 0 else 116
        d.line((c + r * math.sin(t), c - r * math.cos(t), c + 126 * math.sin(t), c - 126 * math.cos(t)), fill=WHITE, width=3)
    for text, angle in (("С", 0), ("И", 90), ("Ю", 180), ("З", 270)):
        t = math.radians(angle)
        d.text((c + 86 * math.sin(t), c - 86 * math.cos(t)), text, fill=YELLOW, font=font(40), anchor="mm")
    put("compass", tile, 0.1)

    for name, text in WIDE.items():
        tile, d, w, h = new(name, (150, 28, 20) if name == "capsule" else BLACK)
        d.rounded_rectangle((6, 6, w - 7, h - 7), 10, outline=WHITE, width=4)
        fit(d, (w / 2, h / 2), text, 62, WHITE, w - 44)
        put(name, tile, 0.24)
    sheet.save(OUT / "T_Bridge.png")
    arm = np.zeros((SIZE // 8, SIZE // 8, 3), np.uint8)
    arm[..., 0], arm[..., 1] = 255, 140
    Image.fromarray(arm).save(OUT / "T_Bridge_arm.png")

    # Светещите екрани.
    q = 512
    glow = Image.new("RGB", (q * 2, q * 2), (2, 6, 4))
    d = ImageDraw.Draw(glow)
    # Профил на дълбочината: държи се сама на 230 м.
    for k in range(1, 6):
        d.line((30, k * 82, q - 30, k * 82), fill=(10, 50, 28), width=2)
        d.text((36, k * 82 - 30), f"{k * 50}", fill=(24, 110, 60), font=font(22))
    bottom = relief(q, 8, 21, 4)[4] * 40
    d.line([(x, 377 + 4 * math.sin(x / 40)) for x in range(90, q - 30, 6)], fill=GREEN, width=5)
    d.line([(x, 420 + bottom[x] - 20) for x in range(90, q - 30, 4)], fill=(60, 130, 80), width=4)
    d.text((q - 40, 34), "ДЪЛБОЧИНА 230 м", fill=GREEN, font=font(32), anchor="ra")
    # Състояние.
    for k, (left, right) in enumerate((("КОРПУС", "ЦЯЛ"), ("РЕАКТОР", "РАБОТИ"), ("ВИНТ", "ГОТОВ"), ("ШАХТИ", "ПРАЗНИ"), ("ВРЪЗКА", "НЯМА"), ("ТРИМ", "0°"))):
        y, bad = 60 + k * 74, right == "НЯМА"
        d.text((q + 40, y), left, fill=AMBER, font=font(38), anchor="lm")
        d.text((2 * q - 40, y), right, fill=(255, 70, 40) if bad else AMBER, font=font(38), anchor="rm")
        d.line((q + 40, y + 34, 2 * q - 40, y + 34), fill=(70, 44, 12), width=2)
    # Шумова картина на хидроакустиката.
    rng = np.random.default_rng(3)
    fall = rng.random((q, q)).astype(np.float32) ** 3 * 0.45
    for x, power, wave in ((90, 1.0, 8), (170, 0.5, 3), (260, 0.8, 20), (395, 0.6, 5)):
        for y in range(q):
            at = int(x + wave * math.sin(y / 70 + x))
            fall[y, at - 2:at + 3] += power
    fall = np.asarray(Image.fromarray((np.clip(fall, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.1))) / 255
    glow.paste(Image.fromarray((np.stack([fall * 0.25, fall, fall * 0.5], -1) * 255).astype(np.uint8)), (0, q))
    # Подводницата отстрани.
    hull = [(q + 50, q + 260), (q + 90, q + 215), (q + 420, q + 205), (q + 470, q + 232), (q + 482, q + 260), (q + 470, q + 288), (q + 420, q + 315), (q + 90, q + 305)]
    d.polygon(hull, outline=GREEN, width=4)
    d.polygon([(q + 340, q + 206), (q + 350, q + 150), (q + 405, q + 150), (q + 412, q + 205)], outline=GREEN, width=4)
    for x in (130, 200, 268, 330, 385, 430):
        d.line((q + x, q + 212, q + x, q + 308), fill=(30, 130, 70), width=3)
    d.text((q + 256, q + 70), "НЕРЕЙ", fill=GREEN, font=font(46), anchor="mm")
    d.text((q + 256, q + 400), "ОТСЕЦИ: 7", fill=GREEN, font=font(32), anchor="mm")
    glow.save(OUT / "T_Bridge_Screen.png")


if __name__ == "__main__":
    main(sys.argv[1])
