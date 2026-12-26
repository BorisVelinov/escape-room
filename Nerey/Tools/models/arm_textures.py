"""Рисува камуфлажа, драскотините и каишката на часовника. Шарката е собствена: само цветовете са като на морска униформа.

Пускане от корена: uv run --with pillow --with numpy python Nerey/Tools/models/arm_textures.py
Кожата се рисува от make_arm.py, защото зависи от формата на ръката.
"""
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[2] / "SourceAssets" / "Textures"
RNG = np.random.default_rng(71)


def field(rows, columns, high, wide, seed):
    """Плавен случаен релеф, който се повтаря без шев. high и wide са размерът на петната в клетки."""
    noise = np.random.default_rng(seed).standard_normal((rows, columns))
    y, x = np.fft.fftfreq(rows)[:, None], np.fft.fftfreq(columns)[None]
    # Ниските честоти се махат, за да няма голямо петно, което издава повторението.
    band = np.exp(-2 * (np.pi ** 2) * ((y * high) ** 2 + (x * wide) ** 2)) * (1 - np.exp(-((y * rows / 2.2) ** 2 + (x * columns / 2.2) ** 2)))
    out = np.fft.ifft2(np.fft.fft2(noise) * band).real
    return (out - out.mean()) / out.std()


def camouflage():
    """128 x 128 пиксела плат, всеки около 2.5 милиметра. По u е обиколката на ръкава, натам са разтеглени петната."""
    n = 128
    rough = lambda seed, amount: field(n, n, 0.55, 0.9, seed) * amount
    palette = {"navy": (27, 38, 63), "black": (15, 21, 35), "slate": (56, 75, 97), "green": (49, 70, 79), "light": (143, 157, 179)}
    grid = np.full((n, n, 3), palette["navy"], float)
    dark = field(n, n, 2.0, 4.4, 1) + rough(2, 0.35)
    grid[dark > 0.75] = palette["black"]
    slate = field(n, n, 1.7, 4.0, 3) + rough(4, 0.42)
    grid[slate > 0.72] = palette["slate"]
    green = field(n, n, 1.8, 4.2, 5) + rough(6, 0.42)
    grid[green > 0.92] = palette["green"]
    # Светлите пиксели са на малки групи по долния край на средните петна.
    edge = np.roll(slate, 1, 0) - np.roll(slate, -1, 0)
    light = field(n, n, 0.85, 2.0, 7) + rough(8, 0.45) + np.clip(edge, -0.6, 0.9) * 0.55
    grid[light > 1.62] = palette["light"]
    grid *= 1 + RNG.normal(0, 0.035, (n, n, 1))
    image = Image.fromarray(np.clip(grid, 0, 255).astype(np.uint8)).resize((1024, 1024), Image.NEAREST)
    # Боята леко се разлива по нишките.
    wide = Image.new("RGB", (1088, 1088))
    for x in (-1024 + 32, 32):
        for y in (-1024 + 32, 32):
            wide.paste(image, (x, y))
            wide.paste(image, (x + 1024, y))
            wide.paste(image, (x, y + 1024))
            wide.paste(image, (x + 1024, y + 1024))
    wide.filter(ImageFilter.GaussianBlur(0.9)).crop((32, 32, 1056, 1056)).save(OUT / "T_Camo.png")
    shares = {k: round(float((np.abs(grid / np.array(v) - 1).max(2) < 0.2).mean()), 2) for k, v in palette.items()}
    print("camouflage", shares)


def to_normal(height, strength):
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * strength
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * strength
    normal = np.stack([-dx, -dy, np.ones_like(dx)], -1)
    return normal / np.linalg.norm(normal, axis=-1, keepdims=True) * 0.5 + 0.5


def store(name, data):
    Image.fromarray((np.clip(data, 0, 1) * 255).astype(np.uint8)).save(OUT / f"{name}.png")


def scratches():
    """Червено: драскотини до метала. Зелено: по-лъскави протрити места. Синьо: пръстови петна по стъклото."""
    size = 1024
    big = Image.new("L", (size * 2, size * 2), 0)
    draw = ImageDraw.Draw(big)
    for _ in range(150):
        x, y = RNG.uniform(0, size * 2, 2)
        angle = RNG.normal(0.5, 0.5) if RNG.random() < 0.7 else RNG.uniform(0, np.pi)
        length, bend = RNG.lognormal(4.2, 0.8), RNG.normal(0, 0.12)
        points = [(x + np.cos(angle + bend * t) * length * t, y + np.sin(angle + bend * t) * length * t) for t in np.linspace(0, 1, 8)]
        shade = int(RNG.uniform(60, 255))
        for ox in (-size * 2, 0, size * 2):
            for oy in (-size * 2, 0, size * 2):
                draw.line([(a + ox, b + oy) for a, b in points], fill=shade, width=int(RNG.integers(1, 4)))
    lines = np.asarray(big.resize((size, size), Image.LANCZOS), float) / 255
    worn = np.clip(field(size, size, 26, 34, 11) * 0.35 + 0.4, 0, 1)
    smudge = np.clip(field(size, size, 40, 60, 12) * 0.4 + field(size, size, 2, 9, 13) * 0.16, 0, 1)
    store("T_Scratch_arm", np.stack([lines, worn, smudge], -1))


def webbing():
    """Плътна тъкана лента за каишката: едра рибена кост. Един участък е 1.2 x 1.2 см."""
    size, threads = 512, 12
    y, x = np.mgrid[0:size, 0:size] / size
    column = np.floor(x * threads)
    across = x * threads - column
    lean = np.where(np.floor(column / 2) % 2 == 0, 1, -1)
    along = (y * threads * 0.5 + lean * (across - 0.5) * 0.5 + (column % 2) * 0.5) % 1
    height = np.sqrt(np.clip(np.sin(np.pi * across), 0, 1)) * (0.35 + 0.65 * np.sqrt(np.clip(np.sin(np.pi * along), 0, 1)))
    fuzz = field(size, size, 0.8, 0.8, 21) * 0.03
    store("T_Webbing_nor_dx", to_normal(height + fuzz, 7.0))
    store("T_Webbing_arm", np.stack([0.35 + 0.65 * height, 0.78 + 0.1 * height + fuzz, np.zeros_like(height)], -1))


camouflage()
scratches()
webbing()
