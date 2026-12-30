"""Рисува текстурите на новите ръце: тъмната ръкавица (4096), кожата на китката и ситния камуфлаж.

Ръкавицата тръгва от картите на alixor22 (CC BY 4.0, 2048): оттам са шевовете, гънките и кои части са плат, кожа и гума.
Цветът, протриването, прахът и фините подробности са нови.
Пускане след make_hands.py --prepare:
  uv run --with pillow --with numpy --with scipy python Nerey/Tools/models/hand_textures.py [glove] [skin] [camo]
За бърза проба на ръкавицата: --draft (2048 вместо 4096).
"""
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage as N

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import hands_layout as L  # noqa: E402

ASSETS = Path(__file__).resolve().parents[2] / "SourceAssets"
MAPS = ASSETS / "Downloads" / "glove" / "fbx" / "textures"
WORK = ASSETS / "Downloads" / "glove" / "work"
OUT = ASSETS / "Textures"
SIZE = 2048 if "--draft" in sys.argv else 4096
POOL = ThreadPoolExecutor(8)


def store(name, data):
    Image.fromarray((np.clip(data, 0, 1) * 255 + 0.5).astype(np.uint8)).save(OUT / f"{name}.png")


def srgb(c):
    c = np.clip(c, 0, 1)
    return np.where(c <= 0.0031308, c * 12.92, 1.055 * np.maximum(c, 0.0031308) ** (1 / 2.4) - 0.055)


def noise(p, frequency, seed):
    """Плавен шум от -1 до 1 за точки (N, 3). Смята се на части, едновременно."""
    parts = np.array_split(p, max(1, len(p) // 400000))
    return np.concatenate(list(POOL.map(lambda q: noise_part(q, frequency, seed), parts)))


def noise_part(p, frequency, seed):
    q = (p * frequency + seed * 17.31).astype(np.float32)
    base = np.floor(q).astype(np.int64)
    f = q - base
    f = f * f * f * (f * (f * 6 - 15) + 10)
    total = np.zeros(len(p), np.float32)
    for corner in range(8):
        o = np.array([corner & 1, corner >> 1 & 1, corner >> 2 & 1])
        c = base + o
        h = (c[:, 0] * 73856093 ^ c[:, 1] * 19349663 ^ c[:, 2] * 83492791 ^ seed * 2654435761) & 0xFFFFFFFF
        h = ((h ^ h >> 13) * 1274126177) & 0xFFFFFFFF
        total += (((h ^ h >> 16) & 0xFFFF) / 32767.5 - 1).astype(np.float32) * np.prod(np.where(o, f, 1 - f), 1).astype(np.float32)
    return total


def raster(data, size):
    """Точка, нормала и парче за всеки пиксел."""
    where, facing = np.zeros((size, size, 3), np.float32), np.zeros((size, size, 3), np.float32)
    part = np.full((size, size), -1, np.int16)
    for t, p, n, k in zip(data["uv"] * size, data["points"], data["normals"], data["part"]):
        lo, hi = np.floor(t.min(0)).astype(int) - 1, np.ceil(t.max(0)).astype(int) + 1
        lo, hi = np.maximum(lo, 0), np.minimum(hi, size - 1)
        a, b, c = t
        area = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if abs(area) < 1e-9 or (hi < lo).any():
            continue
        x, y = np.meshgrid(np.arange(lo[0], hi[0] + 1), np.arange(lo[1], hi[1] + 1))
        px, py = x + 0.5, y + 0.5
        w1 = ((px - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (py - a[1])) / area
        w2 = ((b[0] - a[0]) * (py - a[1]) - (px - a[0]) * (b[1] - a[1])) / area
        w0 = 1 - w1 - w2
        inside = (w0 > -0.03) & (w1 > -0.03) & (w2 > -0.03)
        w = np.stack([w0[inside], w1[inside], w2[inside]], 1)
        r, s = size - 1 - y[inside], x[inside]
        where[r, s], facing[r, s], part[r, s] = w @ p, w @ n, k
    return where, facing, part


def large(name, mode):
    image = Image.open(MAPS / f"guante_militar_{name}.jpg").convert(mode)
    # Леко изглаждане преди уголемяването: JPEG квадратчетата не бива да станат релеф.
    return np.asarray(image.resize((SIZE, SIZE), Image.LANCZOS), np.float32) / 255


def blur(a, s):
    return N.gaussian_filter(a, s, mode="nearest")


def inner_blur(a, inside, s):
    """Размиване само вътре в парчето: съседните парчета не влияят."""
    w = blur(inside.astype(np.float32), s)
    return blur(np.where(inside, a, 0).astype(np.float32), s) / np.maximum(w, 1e-3)


def glove():
    data = np.load(WORK / "glove.npz")
    where, facing, part = raster(data, SIZE)
    filled = part >= 0
    color, rough, metal, normal = large("color", "RGB"), large("roughness", "L"), large("metallic", "L"), large("normal_map", "RGB")
    grey = color @ np.array([0.3, 0.55, 0.15], np.float32)
    rubber = np.isin(part, (1, 3, 4, 5, 6, 7, 8))
    velcro = (metal > 0.25) & filled & ~rubber
    cloth_zone = filled & ~rubber & ~velcro
    # В оригинала кожата е с грапавост 1, а платът с 0.83. Конците са светли в едното и тъмни в другото.
    bright = N.uniform_filter((rough > 0.94).astype(np.float32), 25) > 0.55
    leather = N.binary_closing(bright, iterations=8) & cloth_zone
    palm = (part == 2) & cloth_zone & ~leather
    fabric = cloth_zone & ~leather & ~palm
    soft = lambda m, s=1.6: blur(m.astype(np.float32), s)
    w_leather, w_palm, w_fabric, w_rubber, w_velcro = (soft(m) for m in (leather, palm, fabric, rubber, velcro))

    middle = N.median_filter(grey[::2, ::2], 13).repeat(2, 0).repeat(2, 1)
    holes = soft(((middle - grey) > 0.13) & (part == 2) & ~leather, 1.0)
    odd = np.abs(rough - N.median_filter(rough[::2, ::2], 15).repeat(2, 0).repeat(2, 1))
    stitch = soft((odd > 0.07) & (cloth_zone | rubber) & (N.distance_transform_edt(~velcro) > 14) & (N.distance_transform_edt(filled) > 5), 0.8)
    # Близо до ръба на парчето остават само истинските шевове.
    print("shares", {n: round(float(m[filled].mean()), 3) for n, m in (("fabric", fabric), ("leather", leather), ("palm", palm), ("rubber", rubber), ("velcro", velcro), ("stitch", stitch), ("holes", holes))})

    # Изпъкнало и вдлъбнато, от самия релеф, в три мащаба.
    nx, ny = normal[..., 0] * 2 - 1, normal[..., 1] * 2 - 1
    bend = np.zeros((SIZE, SIZE), np.float32)
    for s, share in ((3, 0.7), (10, 1.0), (28, 1.3)):
        a, b = inner_blur(nx, filled, s), inner_blur(ny, filled, s)
        d = (np.gradient(a, axis=1) + np.gradient(b, axis=0)) * s
        bend += share * d / max(float(np.percentile(np.abs(d[filled]), 96)), 1e-5)
    bend = np.clip(bend / 2, -1, 1)
    high, low = np.clip(bend, 0, 1), np.clip(-bend, 0, 1)

    p = where[filled]
    full = lambda v: put(v, filled)
    broad = full(noise(p, 0.55, 3)) * 0.6 + full(noise(p, 1.5, 4)) * 0.4
    mid, fine, grain = full(noise(p, 4.0, 5)), full(noise(p, 14.0, 6)), full(noise(p, 45.0, 7))
    # Къде се носи: върховете на пръстите, кокалчетата, дланта.
    reach = np.clip((where[..., 1] - 21.0) / 4.0, 0, 1)
    use = np.clip(0.35 * broad + 0.9 * high + 0.35 * reach + 0.25 * mid - 0.22, 0, 1)
    detail = grey / np.maximum(inner_blur(grey, filled, 22), 0.05)
    detail = np.clip(detail, 0.55, 1.5)

    def paint(base, worn, amount):
        return np.array(base, np.float32) * (1 - amount[..., None]) + np.array(worn, np.float32) * amount[..., None]
    c_fabric = paint((0.030, 0.031, 0.034), (0.088, 0.088, 0.090), np.clip(use * 0.65, 0, 0.7)) * (0.25 + 0.75 * detail[..., None])
    c_leather = paint((0.021, 0.020, 0.020), (0.092, 0.082, 0.072), np.clip(use * 0.8 + 0.10 * fine, 0, 0.75)) * (0.45 + 0.55 * detail[..., None])
    c_palm = paint((0.026, 0.025, 0.025), (0.100, 0.090, 0.079), np.clip(use * 0.85 + 0.08 * fine, 0, 0.8))
    c_rubber = paint((0.0135, 0.0135, 0.0145), (0.052, 0.052, 0.054), np.clip(high * 0.55 + 0.25 * broad * high + 0.06 * fine, 0, 0.7))
    c_velcro = paint((0.010, 0.010, 0.011), (0.034, 0.034, 0.035), np.clip(0.3 + 0.5 * fine + 0.5 * grain, 0, 1))
    total = np.maximum(w_leather + w_palm + w_fabric + w_rubber + w_velcro, 1e-3)[..., None]
    out = sum(c * w[..., None] for c, w in ((c_fabric, w_fabric), (c_leather, w_leather), (c_palm, w_palm), (c_rubber, w_rubber), (c_velcro, w_velcro))) / total
    out *= (1 + 0.10 * broad + 0.07 * mid + 0.05 * grain)[..., None]
    out = out * (1 - 0.8 * holes[..., None])
    thread = np.array((0.105, 0.105, 0.108), np.float32) * (1 + 0.25 * grain)[..., None]
    k = np.clip(stitch * 1.5, 0, 1)[..., None]
    out = out * (1 - k) + thread * k
    # Прах от пода и малко стара смазка: в гънките и по ниското.
    dust = np.clip(0.42 * low + 0.34 * np.clip(broad + 0.15, 0, 1) + 0.16 * fine - 0.10, 0, 1) * (1 - 0.45 * w_rubber)
    dust = np.clip(dust * 0.42, 0, 0.32)
    out = out * (1 - dust[..., None]) + np.array((0.150, 0.132, 0.108), np.float32) * dust[..., None]
    grease = np.clip(full(noise(p, 0.9, 11)) + 0.4 * mid - 0.55, 0, 1) * (w_leather + w_palm)
    out *= (1 - 0.5 * grease)[..., None]

    r = (0.90 * w_fabric + (0.66 - 0.20 * use) * (w_leather + w_palm) + (0.56 - 0.10 * high) * w_rubber + 0.96 * w_velcro) / total[..., 0]
    r = r + 0.05 * mid + 0.04 * grain + 0.25 * dust - 0.22 * grease
    r = r * (1 - k[..., 0]) + 0.78 * k[..., 0]
    ao = np.clip(1 - 0.55 * low - 0.6 * holes, 0.3, 1)
    # Синьо: кой ситен релеф добавя материалът. 0 е кожа, 0.5 нищо, 1 плат.
    kind = (1.0 * w_fabric + 0.0 * (w_leather + w_palm) + 0.5 * (w_rubber + w_velcro)) / total[..., 0]
    kind = kind * (1 - k[..., 0]) + 0.5 * k[..., 0]

    # Релефът на дълбоките части остава, а шестоъгълниците по протекторите се смекчават: меки са.
    n = normal * 2 - 1
    gentle = np.clip(1 - 0.45 * w_rubber, 0, 1)
    n[..., 0] *= gentle
    n[..., 1] *= gentle
    # Фибрите на велкрото и порите на кожата на 4096 точки.
    tiny = grain * (0.10 * w_velcro + 0.02 * (w_leather + w_palm) + 0.012 * w_rubber)
    n[..., 0] -= np.gradient(tiny, axis=1) * 6
    n[..., 1] -= np.gradient(tiny, axis=0) * 6
    n[..., 2] = np.maximum(n[..., 2], 0.15)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)

    grow = N.distance_transform_edt(~filled, return_distances=False, return_indices=True)
    spread = lambda a: a[tuple(grow)]
    store("T_Glove_diffuse", spread(srgb(out)))
    store("T_Glove_nor_dx", spread(n * 0.5 + 0.5))
    store("T_Glove_arm", spread(np.stack([ao, np.clip(r, 0.05, 1), np.clip(kind, 0, 1)], -1)))
    print("glove linear mean", out[filled].mean(0).round(4))


def put(values, filled):
    full = np.zeros(filled.shape, np.float32)
    full[filled] = values
    return full


def skin():
    """Кожа около китката: нормални пори, ситни линии, бледи вени и съвсем малко тънки косъмчета."""
    size = 2048
    v, u = (np.mgrid[0:size, 0:size] + 0.5) / size
    angle, y = 2 * np.pi * u, L.SKIN[0] + (L.SKIN[1] - L.SKIN[0]) * v
    # Развивката е u по обиколката, v по дължината: един пиксел е около 0.1 мм.
    p = np.stack([np.cos(angle) * 3.0, y, np.sin(angle) * 3.4], -1).reshape(-1, 3)
    shape = lambda a: a.reshape(size, size)
    at = lambda stretch, f, s: shape(noise(p * stretch, f, s))
    one = np.array([1.0, 1.0, 1.0])
    back = np.clip(-np.cos(angle) * 1.4 + 0.35, 0, 1)      # -X е гърбът
    # Ситните линии на кожата вървят на ромбове, по-ясни напречно.
    height = 0.018 * at(one, 2.2, 1) + 0.014 * at(one, 6.0, 2)
    for k, (stretch, f) in enumerate(((np.array([1, .55, 1]), 13.0), (np.array([.6, 1, .6]), 15.0), (one, 24.0))):
        ridge = np.clip(1 - np.abs(at(stretch, f, 10 + k)) * 3.0, 0, 1)
        height -= ridge ** 2 * (0.020, 0.024, 0.012)[k]
    pores = np.clip(at(one, 26.0, 20) - 0.5, 0, 1) * 2
    height -= pores * 0.030
    for y0, depth in ((4.9, 0.10), (4.4, 0.07)):
        height -= depth * np.exp(-((y - y0 - 0.10 * at(one, 1.2, 30)) / 0.05) ** 2) * (1 - back)
    warp = p + np.stack([noise(p, 0.4, 41), noise(p, 0.4, 42), noise(p, 0.4, 43)], 1) * 0.8
    vein = np.exp(-(np.abs(shape(noise(warp * [1, .28, 1], 0.7, 44))) / 0.05) ** 2) * np.clip(at(one, 0.35, 45) + 0.35, 0, 1)
    height += blur(vein, 6) * 0.22
    tone = np.array([0.40, 0.235, 0.165]) * (1 + 0.08 * at(one, 0.7, 50) + 0.10 * at(one, 2.4, 51) + 0.07 * at(one, 8.0, 52) + 0.05 * at(one, 24.0, 54))[..., None]
    tone = tone * (1 + 0.10 * at(one, 1.1, 53)[..., None] * np.array([0.1, 0.8, 0.5]))
    veil = (blur(vein, 7) * 0.36)[..., None]
    tone = tone * (1 - veil) + np.array([0.24, 0.21, 0.20]) * veil
    tone *= 1 - np.clip(-height * 8, 0, 0.45)[..., None] * np.array([0.6, 1, 1])
    dirt = np.clip(at(one, 1.3, 60) * 0.7 + at(one, 5.0, 61) * 0.4 - 0.3, 0, 1)[..., None] * 0.22
    tone = tone * (1 - dirt) + np.array([0.08, 0.066, 0.052]) * dirt
    # Тънки, редки косъмчета: отдалеч почти не личат.
    big = size * 2
    hair = np.zeros((big, big), np.float32)
    rng = np.random.default_rng(7)
    for _ in range(620):
        a, b = rng.random(2)
        if rng.random() > 0.10 + 0.90 * np.clip(-np.cos(2 * np.pi * a) * 1.4 + 0.35, 0, 1):
            continue
        way, bow, length, dark = rng.normal(0.35, 0.28), rng.normal(0, 0.0032), int(rng.uniform(60, 150)), rng.uniform(0.30, 0.65)
        x, z = a * big, b * big
        for k in range(length):
            fade = dark * (1 - k / length) ** 0.7
            i, j = int(z), int(x) % big
            if 0 <= i < big:
                hair[i, j] = max(hair[i, j], fade)
            x, z = x + np.sin(way), z - np.cos(way)
            way += bow
    hair = blur(hair, 0.7).reshape(size, 2, size, 2).mean((1, 3))
    tone = tone * (1 - hair[..., None]) + np.array([0.09, 0.055, 0.035]) * hair[..., None]
    height += hair * 0.02
    rough = 0.52 + 0.05 * at(one, 2.0, 70) + 0.08 * pores - 0.10 * np.clip(at(one, 0.8, 71), 0, 1)
    pixel = 2 * np.pi * 3.2 / size * 10, abs(L.SKIN[1] - L.SKIN[0]) / size * 10    # милиметри
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) / (2 * pixel[0])
    dy = np.gradient(height, axis=0) / pixel[1]
    n = np.stack([-dx, -dy, np.ones_like(dx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    store("T_Wrist_diffuse", srgb(tone))
    store("T_Wrist_nor_dx", n * 0.5 + 0.5)
    store("T_Wrist_arm", np.stack([np.clip(1 + np.minimum(height, 0) * 3, 0.5, 1), np.clip(rough, 0.2, 1), np.zeros_like(rough)], -1))
    print("skin pixel mm", np.round(pixel, 3))


def camo():
    """Същата тъмносиня шарка, но с ситни пиксели: 256 x 256, всеки 1.2 милиметра. Собствена рисунка."""
    n, scale = 256, 16

    def field(high, wide, seed):
        noise_ = np.random.default_rng(seed).standard_normal((n, n))
        y, x = np.fft.fftfreq(n)[:, None], np.fft.fftfreq(n)[None]
        band = np.exp(-2 * np.pi ** 2 * ((y * high) ** 2 + (x * wide) ** 2)) * (1 - np.exp(-((y * n / 3.2) ** 2 + (x * n / 3.2) ** 2)))
        out = np.fft.ifft2(np.fft.fft2(noise_) * band).real
        return (out - out.mean()) / out.std()
    speck = lambda seed, amount: field(0.5, 0.8, seed) * amount
    palette = {"navy": (27, 38, 63), "black": (15, 21, 35), "slate": (54, 72, 95), "green": (47, 66, 77), "light": (118, 133, 156)}
    grid = np.full((n, n, 3), palette["navy"], float)
    dark = field(3.0, 6.4, 1) + speck(2, 0.42)
    grid[dark > 0.72] = palette["black"]
    slate = field(2.6, 5.8, 3) + speck(4, 0.50)
    grid[slate > 0.78] = palette["slate"]
    green = field(2.6, 6.0, 5) + speck(6, 0.50)
    grid[green > 0.98] = palette["green"]
    edge = np.roll(slate, 2, 0) - np.roll(slate, -2, 0)
    light = field(1.1, 2.6, 7) + speck(8, 0.55) + np.clip(edge, -0.6, 0.9) * 0.55
    grid[light > 1.95] = palette["light"]
    grid *= 1 + np.random.default_rng(9).normal(0, 0.035, (n, n, 1))
    image = grid.repeat(scale, 0).repeat(scale, 1)
    # Боята се разлива по нишките: ръбът на пиксела не е права линия.
    size = n * scale
    rng = np.random.default_rng(10)
    yy, xx = np.mgrid[0:size, 0:size]
    wobble = lambda: N.gaussian_filter(rng.standard_normal((size, size)).astype(np.float32), 2.0, mode="wrap") * 7
    image = image[(yy + wobble().round().astype(int)) % size, (xx + wobble().round().astype(int)) % size]
    image = N.gaussian_filter(image, (1.2, 1.2, 0), mode="wrap")
    # 2048 точки стигат: 6.7 на милиметър.
    Image.fromarray(np.clip(image, 0, 255).astype(np.uint8)).resize((2048, 2048), Image.BOX).save(OUT / "T_CamoFine.png")


wanted = [a for a in sys.argv[1:] if a != "--draft"] or ["glove", "skin", "camo"]
for step in wanted:
    {"glove": glove, "skin": skin, "camo": camo}[step]()
