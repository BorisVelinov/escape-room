"""Рисува драскотините и каишката на часовника. Ръкавицата, кожата и камуфлажът са в hand_textures.py.

Пускане от корена: uv run --with pillow --with numpy python Nerey/Tools/models/arm_textures.py
"""
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[2] / "SourceAssets" / "Textures"
RNG = np.random.default_rng(71)
RNG.normal(size=(128, 128))                      # тук се рисуваше старият камуфлаж: без този ред драскотините излизат други


def field(rows, columns, high, wide, seed):
    """Плавен случаен релеф, който се повтаря без шев. high и wide са размерът на петната в клетки."""
    noise = np.random.default_rng(seed).standard_normal((rows, columns))
    y, x = np.fft.fftfreq(rows)[:, None], np.fft.fftfreq(columns)[None]
    # Ниските честоти се махат, за да няма голямо петно, което издава повторението.
    band = np.exp(-2 * (np.pi ** 2) * ((y * high) ** 2 + (x * wide) ** 2)) * (1 - np.exp(-((y * rows / 2.2) ** 2 + (x * columns / 2.2) ** 2)))
    out = np.fft.ifft2(np.fft.fft2(noise) * band).real
    return (out - out.mean()) / out.std()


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


scratches()
webbing()
