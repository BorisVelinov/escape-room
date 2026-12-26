"""Рисува скалата и табелите на загадка 3 (T_Steam), капките конденз (T_Drops) и облачето пара (T_Puff). Нужни са Pillow, numpy и scipy.

Пускане: uv run --with pillow --with numpy --with scipy python Tools/models/steam_signs.py <път до Roboto-Bold.ttf>
"""
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
from scipy.ndimage import gaussian_filter

from steam_layout import LAYOUT, SIZE

OUT = Path(__file__).resolve().parents[2] / "SourceAssets" / "Textures"
RNG = np.random.default_rng(12)
CREAM, BLACK, RED, WHITE, BROWN, YELLOW = (222, 216, 196), (24, 24, 24), (150, 26, 20), (222, 220, 210), (112, 62, 28), (206, 158, 28)
# Скалата е същата като в SteamValves.cpp: от 0 до 12, 270 градуса, 6 е горе.
DIAL_MAXIMUM = 12


def noise(size, cells):
    """Гладък шум, който се повтаря без шев."""
    grid = RNG.random((cells, cells))
    x = np.arange(size) * cells / size
    i = x.astype(int)
    f = x - i
    f = f * f * (3 - 2 * f)
    j = (i + 1) % cells
    a = grid[np.ix_(i, i)] * (1 - f) + grid[np.ix_(i, j)] * f
    b = grid[np.ix_(j, i)] * (1 - f) + grid[np.ix_(j, j)] * f
    return a * (1 - f)[:, None] + b * f[:, None]


def signs(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), CREAM)
    font = lambda size: ImageFont.truetype(font_path, size)

    def sign(name, back, ink, lines, border=True):
        x, y, w, h = LAYOUT[name]
        tile = Image.new("RGB", (w, h), back)
        d = ImageDraw.Draw(tile)
        if border:
            d.rounded_rectangle((10, 10, w - 11, h - 11), 18, outline=ink, width=7)
        for text, size, cx, cy in lines:
            while d.textlength(text, font=font(size)) > w * 0.9 * min(1, 2 * min(cx, 1 - cx)):
                size -= 2
            d.text((w * cx, h * cy), text, fill=ink, font=font(size), anchor="mm")
        sheet.paste(tile, (x, y))
        return d, tile, (x, y)

    sign("plate", CREAM, BLACK, [("РАБОТНО НАЛЯГАНЕ: 6.", 92, 0.5, 0.31), ("МАКСИМУМ: 10", 92, 0.5, 0.69)])
    sign("valve_a", CREAM, BLACK, [("А", 210, 0.27, 0.5), ("+5", 170, 0.68, 0.5)])
    sign("valve_b", CREAM, BLACK, [("Б", 210, 0.27, 0.5), ("−3", 170, 0.68, 0.5)])
    sign("radio", BLACK, WHITE, [("РАДИОРУБКА", 130, 0.5, 0.5)])
    d, tile, at = sign("hot", YELLOW, BLACK, [("ВНИМАНИЕ", 104, 0.66, 0.3), ("ГОРЕЩА", 92, 0.66, 0.55), ("ПАРА", 92, 0.66, 0.77)])
    d.polygon([(190, 90), (350, 400), (30, 400)], outline=BLACK, width=22)
    for k in range(3):
        d.line([(145 + k * 45 + 11 * math.sin(t / 3.2), 360 - t * 6) for t in range(24 if k == 1 else 18)], fill=BLACK, width=15, joint="curve")
    sheet.paste(tile, at)
    for name, back, text, right in (("steam", RED, "СПОМАГАТЕЛНА ПАРА", True), ("condensate", BROWN, "КОНДЕНЗАТ", False), ("water", (30, 92, 60), "МОРСКА ВОДА", True)):
        sign(name, back, WHITE, [(text, 72 if len(text) > 12 else 96, 0.5, 0.5)], border=False)
        x, y, w, h = LAYOUT[name]
        d = ImageDraw.Draw(sheet)
        for k in (0.06, 0.94):
            cx, cy, s = x + w * k, y + h / 2, 30 if right else -30
            d.polygon([(cx - s, cy - 42), (cx + s, cy), (cx - s, cy + 42)], fill=WHITE)

    # Голямата скала
    x, y, w, h = LAYOUT["dial"]
    d = ImageDraw.Draw(sheet)
    cx, cy, r = x + w / 2, y + h / 2, w / 2
    d.rectangle((x, y, x + w - 1, y + h - 1), fill=(228, 224, 208))
    spin = lambda value: math.radians(135 + 270 * value / DIAL_MAXIMUM)
    d.arc((cx - r * 0.85, cy - r * 0.85, cx + r * 0.85, cy + r * 0.85), 135 + 270 * 10 / DIAL_MAXIMUM, 135 + 270, fill=RED, width=44)
    d.arc((cx - r * 0.93, cy - r * 0.93, cx + r * 0.93, cy + r * 0.93), 135, 45, fill=BLACK, width=6)
    for k in range(DIAL_MAXIMUM * 5 + 1):
        a = spin(k / 5)
        r0 = r * (0.76 if k % 5 == 0 else 0.86)
        d.line((cx + math.cos(a) * r0, cy + math.sin(a) * r0, cx + math.cos(a) * r * 0.93, cy + math.sin(a) * r * 0.93), fill=BLACK, width=13 if k % 5 == 0 else 5)
    for value in range(DIAL_MAXIMUM + 1):
        a = spin(value)
        d.text((cx + math.cos(a) * r * 0.63, cy + math.sin(a) * r * 0.63), str(value), fill=BLACK, font=font(84), anchor="mm")
    d.text((cx, cy + r * 0.36), "НАЛЯГАНЕ", fill=BLACK, font=font(50), anchor="mm")

    # Влага и години: ръждиви потеци надолу, петна, драскотини.
    data = np.asarray(sheet).astype(np.float32) / 255
    dirt = 0.5 * noise(SIZE, 14) + 0.3 * noise(SIZE, 52) + 0.2 * noise(SIZE, 230)
    data *= (0.68 + 0.42 * dirt)[..., None]
    drip = np.zeros((SIZE, SIZE), np.float32)
    for _ in range(170):
        px, py, length = int(RNG.integers(0, SIZE)), int(RNG.integers(0, SIZE)), int(RNG.integers(60, 260))
        end = min(SIZE, py + length)
        drip[py:end, px:px + int(RNG.integers(2, 6))] = (np.linspace(1, 0, end - py) * RNG.uniform(0.2, 0.75))[:, None]
    drip = np.clip(gaussian_filter(drip, (3, 1.6)), 0, 1)[..., None]
    chips = np.clip((dirt - 0.76) * 14, 0, 1)[..., None]
    # Върху числата и буквите няма петна: важни са за загадката.
    for name in ("plate", "valve_a", "valve_b"):
        left, top, wide, tall = LAYOUT[name]
        chips[top + 34:top + tall - 34, left + 34:left + wide - 34] = 0
        drip[top + 34:top + tall - 34, left + 34:left + wide - 34] *= 0.35
    data = data * (1 - drip) + data * np.array([0.55, 0.3, 0.16]) * drip
    data = data * (1 - chips) + np.array([0.16, 0.09, 0.055]) * chips
    # Скалата е зад стъкло и е по-чиста.
    dial = np.asarray(sheet).astype(np.float32)[y:y + h, x:x + w] / 255
    data[y:y + h, x:x + w] = dial * (0.8 + 0.2 * dirt[y:y + h, x:x + w, None]) * np.array([1.0, 0.97, 0.88])
    Image.fromarray((np.clip(data, 0, 1) * 255).astype(np.uint8)).save(OUT / "T_Steam.png")
    rough = np.clip(0.3 + 0.3 * dirt + 0.3 * chips[..., 0], 0, 1)
    arm = np.stack([np.ones_like(rough), rough, np.zeros_like(rough)], -1)
    Image.fromarray((arm * 255).astype(np.uint8)).save(OUT / "T_Steam_arm.png")


def drops(size=1024):
    """Конденз върху 50 x 50 см: дребни капчици, едри капки и потеци надолу. Повтаря се без шев.

    T_Drops_nor_dx е релефът, а T_Drops_arm: червено капки, зелено потеци.
    """
    height = np.zeros((size, size), np.float32)

    def drop(cx, cy, rx, ry, tall):
        x0, x1, y0, y1 = int(cx - rx) - 1, int(cx + rx) + 2, int(cy - ry) - 1, int(cy + ry) + 2
        yy, xx = np.mgrid[y0:y1, x0:x1]
        bump = tall * np.sqrt(np.clip(1 - ((xx - cx) / rx) ** 2 - ((yy - cy) / ry) ** 2, 0, None))
        iy, ix = np.ix_(np.arange(y0, y1) % size, np.arange(x0, x1) % size)
        height[iy, ix] = np.maximum(height[iy, ix], bump)
    crowd = noise(size, 7)
    for _ in range(9000):
        x, y = RNG.uniform(0, size, 2)
        if RNG.random() < crowd[int(y), int(x)] ** 1.5:
            r = RNG.uniform(1.2, 3.2)
            drop(x, y, r, r * RNG.uniform(1.0, 1.25), r * 0.8)
    for _ in range(420):
        x, y = RNG.uniform(0, size, 2)
        r = RNG.uniform(3.5, 7.5)
        drop(x, y, r, r * RNG.uniform(1.05, 1.5), r * 0.7)
    streaks = np.zeros((size, size), np.float32)
    for _ in range(26):
        x, y, length, r = RNG.uniform(0, size), RNG.uniform(0, size), int(RNG.uniform(200, 760)), RNG.uniform(4, 7)
        for step in range(length):
            x += RNG.normal(0, 0.28)
            row, share = int(y + step) % size, step / length
            half = r * (0.35 + 0.45 * share)
            columns = np.arange(int(x - half) - 1, int(x + half) + 2)
            across = np.clip(1 - ((columns - x) / half) ** 2, 0, None)
            height[row, columns % size] = np.maximum(height[row, columns % size] * (1 - (across > 0)), across * 1.3 * share)
            wide = np.arange(int(x - r * 2.4), int(x + r * 2.4) + 1)
            streaks[row, wide % size] = np.maximum(streaks[row, wide % size], np.clip(1 - np.abs(wide - x) / (r * 2.4), 0, 1) * (1 - share * 0.4))
        drop(x, y + length, r, r * 1.5, r * 0.8)
    height = gaussian_filter(height, 0.7, mode="wrap")
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) / 2
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) / 2
    # DirectX: зеленото сочи надолу по картинката.
    n = np.stack([-dx, -dy, np.ones_like(dx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    Image.fromarray(((n * 0.5 + 0.5) * 255).round().astype(np.uint8)).save(OUT / "T_Drops_nor_dx.png")
    mask = np.stack([np.clip(height * 1.2, 0, 1), np.clip(gaussian_filter(streaks, 1.5, mode="wrap"), 0, 1), np.zeros_like(height)], -1)
    Image.fromarray((mask * 255).astype(np.uint8)).save(OUT / "T_Drops_arm.png")


def puff(size=512):
    """Мек накъсан шум за парата, без шев. Червено: едри валма, зелено: дребни."""
    def cloud(first, octaves):
        total = sum(noise(size, first * 2 ** k) * 0.55 ** k for k in range(octaves))
        total -= total.min()
        return total / total.max()
    data = np.stack([cloud(4, 5), cloud(9, 4), np.zeros((size, size))], -1)
    Image.fromarray((data * 255).astype(np.uint8)).save(OUT / "T_Puff_arm.png")


if __name__ == "__main__":
    signs(sys.argv[1])
    drops()
    puff()
