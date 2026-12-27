"""Рисува повърхността на служебния телефон: T_Phone_diffuse, T_Phone_arm и T_Phone_nor_dx.

Собствен дизайн, без реални марки. Графитена боя, протрита до метала по ръбовете, гума, прах във фугите, драскотини и отпечатъци.
Нужни са Pillow и numpy. Пускане: uv run --with pillow --with numpy python Tools/models/phone_signs.py <път до Roboto-Bold.ttf>
"""
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from phone_layout import BAND, BOLTS, CHARTS, COVER, GRILLE, KEY, KEYS, LATCH, PLATE, SHELL, SIZE, SOFT_KEY, SOFT_SLOT, SOFT_X, WELL, WINDOW

OUT = Path(__file__).resolve().parents[2] / "SourceAssets" / "Textures"
RNG = np.random.default_rng(71)
GRAPHITE, METAL, GREEN, KEY_RUBBER, PIT, DUST, INK = [np.array(c) / 255 for c in (
    (62, 65, 69), (150, 150, 147), (29, 41, 33), (43, 48, 47), (17, 18, 18), (139, 128, 108), (236, 232, 214))]


class Side:
    """Една страна: цвят, грапавост, метал и релеф в милиметри. Рисува се в сантиметри от средата ѝ."""

    def __init__(self, name, base, rough):
        self.name = name
        self.x, self.y, self.dots, wide, high = CHARTS[name]
        self.w, self.h = round(wide * self.dots), round(high * self.dots)
        self.color = np.ones((self.h, self.w, 3)) * base
        self.rough = np.full((self.h, self.w), rough)
        self.metal, self.height = np.zeros((self.h, self.w)), np.zeros((self.h, self.w))

    def mask(self, draw, soft=0.0):
        """draw(перо, място, мащаб) рисува в бяло. soft: размазване в сантиметри."""
        image = Image.new("L", (self.w * 3, self.h * 3), 0)
        k = self.dots * 3
        draw(ImageDraw.Draw(image), lambda x, y: (self.w * 1.5 + x * k, self.h * 1.5 - y * k), k)
        image = image.resize((self.w, self.h), Image.LANCZOS)
        if soft:
            image = image.filter(ImageFilter.GaussianBlur(soft * self.dots))
        return np.asarray(image).astype(np.float64) / 255

    def box(self, x, y, w, h, r=0.1, soft=0.0, line=0.0):
        """Заоблен правоъгълник, плътен или само контур."""
        def draw(d, at, k):
            style = {"outline": 255, "width": max(1, round(line * k))} if line else {"fill": 255}
            grow = line / 2
            d.rounded_rectangle((*at(x - w / 2 - grow, y + h / 2 + grow), *at(x + w / 2 + grow, y - h / 2 - grow)), (r + grow) * k, **style)
        return self.mask(draw, soft)

    def polygon(self, points, soft=0.0, line=0.0):
        def draw(d, at, k):
            spots = [at(*p) for p in points]
            if line:
                d.line(spots + spots[:2], fill=255, width=max(1, round(line * k)), joint="curve")
            else:
                d.polygon(spots, fill=255)
        return self.mask(draw, soft)

    def noise(self, cell, octaves=3):
        """Плавен шум от 0 до 1. cell е размерът на най-едрото петно в сантиметри."""
        total, weight = np.zeros((self.h, self.w)), 0
        for k in range(octaves):
            size = [max(2, round(v / self.dots / cell * 2 ** k) + 2) for v in (self.w, self.h)]
            small = Image.fromarray((RNG.random((size[1], size[0])) * 255).astype(np.uint8))
            total += np.asarray(small.resize((self.w, self.h), Image.BICUBIC)).astype(np.float64) / 255 / 2 ** k
            weight += 0.5 ** k
        return np.clip((total / weight - 0.5) * 1.7 + 0.5, 0, 1)

    def fill(self, mask, color, rough=None, metal=None):
        m = mask[..., None]
        self.color = self.color * (1 - m) + np.asarray(color) * m
        if rough is not None:
            self.rough = self.rough * (1 - mask) + rough * mask
        if metal is not None:
            self.metal = self.metal * (1 - mask) + metal * mask

    # ------------------------------------------------------------ Следи от употреба

    def grain(self, coat, amount=0.007):
        """Ситно зърно на матовата боя и по-едри петна."""
        fine = Image.fromarray((RNG.random((self.h, self.w)) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.9))
        fine = (np.asarray(fine).astype(np.float64) / 255 - 0.5) * 3
        self.height += fine * amount * coat
        self.color *= (1 + (self.noise(1.6) - 0.5) * 0.22 + fine * 0.05)[..., None]
        self.rough += (self.noise(0.9) - 0.5) * 0.14

    def worn(self, edges, amount, coat):
        """Боята е изтрита до метала там, където се пипа и опира."""
        bare = np.clip((np.clip(edges, 0, 1) * 0.62 + self.noise(0.5, 5) * 0.95 - 1.2 + amount) * 9, 0, 1) * coat
        halo = np.clip((np.clip(edges, 0, 1) - 0.35) * 1.5, 0, 1) * coat
        self.fill(halo * 0.3, GRAPHITE * 1.45)
        self.fill(bare, METAL * (0.82 + 0.3 * self.noise(0.2)[..., None]), 0.38, 0.9)
        self.height -= bare * 0.03

    def scratches(self, count, coat, longest=1.6):
        for deep, share in ((False, count), (True, count // 7)):
            def draw(d, at, k):
                for _ in range(share):
                    x, y = RNG.uniform(-self.w, self.w) / 2 / self.dots, RNG.uniform(-self.h, self.h) / 2 / self.dots
                    a, long = RNG.normal(1.1, 0.7), RNG.uniform(0.12, longest)
                    bend = RNG.normal(0, 0.15)
                    path = [at(x + math.cos(a + bend * t) * long * t, y + math.sin(a + bend * t) * long * t) for t in (0, 0.3, 0.6, 1)]
                    d.line(path, fill=int(RNG.uniform(70, 255)), width=max(1, round((0.014 if deep else 0.007) * k)))
            lines = self.mask(draw) * coat
            self.fill(lines * (0.75 if deep else 0.4), METAL * (0.95 if deep else 0.75), 0.42, 0.7 if deep else 0.1)
            self.height -= lines * (0.05 if deep else 0.015)

    def dust(self, seams, amount=0.75):
        """Прах, събран във фугите."""
        heap = np.clip(seams * (0.35 + 1.1 * self.noise(0.35, 4)) * amount, 0, 0.85)
        heap = np.clip(heap + np.clip(self.noise(0.05, 2) - 0.72, 0, 1) * 0.6 * np.clip(seams * 3, 0, 1), 0, 0.85)
        self.fill(heap, DUST * (0.75 + 0.4 * self.noise(0.1)[..., None]), 0.95, 0.0)

    def prints(self, spots):
        """Леки мазни отпечатъци: личат само на отблясък."""
        yy, xx = np.mgrid[0:self.h, 0:self.w]
        x, y = (xx - self.w / 2) / self.dots, (self.h / 2 - yy) / self.dots
        for cx, cy, turn, share in spots:
            c, s = math.cos(turn), math.sin(turn)
            u, v = (x - cx) * c + (y - cy) * s, -(x - cx) * s + (y - cy) * c
            inside = np.clip((1 - np.hypot(u / 0.62, v / 0.85)) * 3, 0, 1)
            ring = np.hypot(u * 1.15, v * 0.8 + 0.25)
            ridges = 0.5 + 0.5 * np.sin(ring * 2 * math.pi / 0.052 + 1.6 * np.sin(u * 3) + v * 2)
            grease = inside * (0.35 + 0.65 * ridges) * np.clip(self.noise(0.4) * 1.6 - 0.2, 0, 1) * share
            self.rough -= grease * 0.24
            self.color *= (1 + grease * 0.10)[..., None]

    def put(self, sheets):
        """Слага страната в общите картинки."""
        diffuse, arm, normal = sheets
        pixel = 10 / self.dots
        dx = (np.roll(self.height, -1, 1) - np.roll(self.height, 1, 1)) / (2 * pixel)
        dy = (np.roll(self.height, -1, 0) - np.roll(self.height, 1, 0)) / (2 * pixel)
        # Зелен канал надолу: както го очаква Unreal (DirectX).
        n = np.stack([-dx, -dy, np.ones_like(dx)], -1)
        n /= np.linalg.norm(n, axis=-1, keepdims=True)
        shade = np.clip(1 + np.minimum(self.height, 0) * 1.2, 0.4, 1)
        place = slice(self.y, self.y + self.h), slice(self.x, self.x + self.w)
        diffuse[place] = np.clip(self.color, 0, 1)
        arm[place] = np.stack([shade, np.clip(self.rough, 0.12, 1), np.clip(self.metal, 0, 1)], -1)
        normal[place] = n * 0.5 + 0.5


def chamfer(w, h, cut):
    w, h = w / 2, h / 2
    return [(w, -h + cut), (w, h - cut), (w - cut, h), (-w + cut, h), (-w, h - cut), (-w, -h + cut), (-w + cut, -h), (w - cut, -h)]


def legend(d, at, k, font, digit, letters, x, y):
    """Надписът на едно копче: едра цифра и буквите до нея."""
    big, small, center = font(0.58 * k), font(0.39 * k), at(x, y)
    put = lambda dx, dy, text, kind: d.text((center[0] + dx * k, center[1] - dy * k), text, fill=255, font=kind, anchor="mm")
    line = lambda points, width=0.045: d.line([(center[0] + a * k, center[1] - b * k) for a, b in points], fill=255, width=round(width * k), joint="curve")
    if letters == "oo":
        put(-0.33, 0, digit, big)
        for a in (0.1, 0.42):
            d.ellipse((center[0] + (a - 0.11) * k, center[1] - 0.11 * k, center[0] + (a + 0.11) * k, center[1] + 0.11 * k), outline=255, width=round(0.045 * k))
        line([(0.1, -0.09), (0.42, -0.09)])
    elif letters == "+":
        put(-0.28, -0.1, digit, big)
        put(0.28, 0, letters, small)
    elif letters == "_":
        put(-0.28, 0, digit, big)
        line([(0.08, 0.02), (0.08, -0.12), (0.46, -0.12), (0.46, 0.02)])
    elif letters == "^":
        put(0.28, 0, digit, big)
        line([(-0.28, 0.2), (-0.46, 0.0), (-0.36, 0.0), (-0.36, -0.17), (-0.2, -0.17), (-0.2, 0.0), (-0.1, 0.0), (-0.28, 0.2)], 0.035)
    else:
        right = x > 0.5
        put(0.45 if right else -0.45, 0, digit, big)
        # Четири букви са по-широки: шрифтът се свива, колкото да се поберат.
        size = 0.39
        while font(size * k).getlength(letters) > 0.80 * k:
            size -= 0.005
        put(-0.2 if right else 0.2, -0.03, letters, font(size * k))


def front(font):
    s = Side("front", GREEN, 0.82)
    s.grain(np.ones((s.h, s.w)), 0.012)
    shell = s.polygon(chamfer(*SHELL))
    holes = sum(s.box(*hole, 0.16) for hole in (WINDOW, SOFT_SLOT, WELL, GRILLE))
    coat = np.clip(shell - holes, 0, 1)
    s.fill(shell, GRAPHITE, 0.58)
    s.grain(coat)
    s.fill(np.clip(holes, 0, 1), PIT, 0.9)
    rims = np.clip(sum(s.box(*hole, 0.16, 0.035, 0.12) for hole in (WINDOW, SOFT_SLOT, WELL, GRILLE)), 0, 1)
    rim = s.polygon(chamfer(*SHELL), 0.05, 0.3)
    s.scratches(420, coat)
    s.worn(np.clip(rim * 1.25 + rims * 0.65, 0, 1.3), 0.06, coat)

    # Мъртвият дисплей: почти черен, с изтекло петно и следи от пукнатините.
    x, y, w, h = WINDOW
    glass = s.box(x, y, w, h, 0.05)
    s.fill(glass, np.array((25, 31, 27)) / 255, 0.35)
    s.height *= 1 - glass
    s.fill(s.box(x, y, w - 0.5, h - 0.46, 0.04) * 0.9, np.array((36, 44, 36)) / 255, 0.3)
    hit = (x + 0.62, y + 0.32)
    blot = [(hit[0] + math.cos(t) * r * 1.2, hit[1] + math.sin(t) * r) for t, r in ((2 * math.pi * k / 40, RNG.uniform(0.55, 0.95)) for k in range(40))]
    s.fill(s.polygon(blot, 0.03) * glass, np.array((7, 8, 9)) / 255, 0.22)

    def cracks(d, at, k):
        for ray in range(15):
            a, point = 2 * math.pi * ray / 15 + RNG.uniform(-0.15, 0.15), hit
            for _ in range(int(RNG.integers(3, 9))):
                a += RNG.uniform(-0.25, 0.25)
                after = (point[0] + math.cos(a) * 0.2, point[1] + math.sin(a) * 0.2)
                d.line((*at(*point), *at(*after)), fill=150, width=round(0.012 * k))
                point = after
    s.fill(s.mask(cracks) * glass * 0.6, np.array((90, 104, 92)) / 255, 0.5)

    # Копчетата.
    seams = np.clip(rims * 0.8 + s.polygon(chamfer(*SHELL), 0.03, 0.09) * 0.7, 0, 1)
    pads = [(a, b, *KEY, 0.24) for _, _, a, b in KEYS] + [(a, SOFT_SLOT[1], *SOFT_KEY, 0.1) for a in SOFT_X]
    rubber = np.clip(sum(s.box(*pad) for pad in pads), 0, 1)
    s.fill(rubber, KEY_RUBBER, 0.74)
    s.color *= (1 + (s.noise(0.5) - 0.5) * 0.16 * rubber)[..., None]
    shine = np.clip(sum(s.box(a, b, w * 0.55, h * 0.45, 0.15, 0.12) for a, b, w, h, _ in pads), 0, 1)
    s.rough -= shine * rubber * 0.16
    edges = np.clip(sum(s.box(a, b, w - 0.1, h - 0.1, r, 0.02, 0.05) for a, b, w, h, r in pads), 0, 1)
    s.fill(edges * rubber * np.clip(s.noise(0.3) * 1.4 - 0.3, 0, 1) * 0.5, KEY_RUBBER * 2.0, 0.6)
    s.scratches(90, rubber, 0.5)
    signs = s.mask(lambda d, at, k: [legend(d, at, k, font, *key) for key in KEYS])
    chipped = np.clip(1.1 - np.clip(s.noise(0.06, 2) - 0.9, 0, 1) * 4, 0.78, 1)
    seams = np.clip(seams + sum(s.box(a, b, w, h, r, 0.03, 0.07) for a, b, w, h, r in pads) * 0.8, 0, 1)

    # Болтовете и дупчицата на микрофона.
    for a, b in BOLTS:
        ring = lambda r, soft=0.0: s.box(a, b, 2 * r, 2 * r, r, soft)
        seams = np.clip(seams + ring(0.27, 0.03) - ring(0.2), 0, 1)
        s.fill(ring(0.22), METAL * 0.62, 0.42, 1.0)
        s.fill(ring(0.1), PIT, 0.8, 0.3)
    s.fill(s.box(0, -5.2, 0.13, 0.13, 0.06), PIT, 0.9, 0.0)
    s.height -= s.box(0, -5.2, 0.13, 0.13, 0.06, 0.008) * 0.3

    # Гравираната табела: светъл метал, буквите са хлътнали и тъмни.
    x, y, w, h = PLATE
    plate = s.box(x, y, w, h, 0.08)
    seams = np.clip(seams * (1 - plate) + s.box(x, y, w, h, 0.08, 0.03, 0.06) * 0.8, 0, 1)
    brushed = np.asarray(Image.fromarray((RNG.random((s.h, 8)) * 255).astype(np.uint8)).resize((s.w, s.h), Image.BICUBIC)).astype(np.float64) / 255
    s.fill(plate, np.array((128, 128, 122)) / 255 * (0.88 + 0.24 * brushed[..., None]), 0.46, 0.85)
    words = s.mask(lambda d, at, k: d.text(at(x, y), "НЕРЕЙ 071", fill=255, font=font(0.37 * k), anchor="mm"))
    frame = s.box(x, y, w - 0.12, h - 0.12, 0.05, 0, 0.018)
    s.fill(np.clip(words + frame * 0.6, 0, 1), np.array((22, 22, 21)) / 255, 0.85, 0.0)
    s.height -= np.clip(words + frame * 0.5, 0, 1) * 0.12

    s.dust(seams)
    s.fill(signs * chipped, INK, 0.62, 0.0)
    s.height += signs * 0.02
    s.prints([(1.55, 4.9, 0.4, 0.8), (-2.0, -4.8, -0.5, 0.9), (0.2, -5.0, 1.2, 0.7), (-1.6, 4.4, 0.9, 0.7), (1.5, -1.58, 0.3, 0.8), (0.0, -2.74, -0.2, 0.7)])
    return s


def rear():
    s = Side("back", GREEN, 0.82)
    s.grain(np.ones((s.h, s.w)), 0.012)
    body = s.polygon(chamfer(5.2, 11.8, 0.8))
    s.fill(body, GRAPHITE, 0.58)
    s.grain(body)
    x, y, w, h = COVER
    x = -x
    s.scratches(380, body, 2.2)
    edges = s.polygon(chamfer(5.2, 11.8, 0.8), 0.05, 0.3) * 1.2 + s.box(x, y, w - 0.08, h - 0.08, 0.3, 0.03, 0.12) * 0.8
    s.worn(np.clip(edges, 0, 1.3), 0.08, body)
    lx, ly, lw, lh = LATCH
    seams = s.box(x, y, w, h, 0.35, 0.025, 0.08) + s.box(lx, ly, lw, lh, 0.1, 0.025, 0.06) + s.polygon(chamfer(5.2, 11.8, 0.8), 0.03, 0.09) * 0.6
    s.fill(s.box(x, y, w, h, 0.35, 0, 0.045), PIT, 0.9, 0.0)
    # Стрелка: накъде се плъзга капакът.
    arrow = s.polygon([(-0.22, 4.55), (0.22, 4.55), (0, 4.2)])
    s.height -= arrow * 0.15
    s.fill(arrow * 0.7, PIT, 0.85, 0.0)
    s.dust(np.clip(seams, 0, 1), 0.85)
    s.prints([(1.3, 1.6, 0.5, 1.0), (-1.2, 0.4, -0.3, 0.9), (0.4, -2.2, 0.1, 0.9), (-1.5, 4.6, 0.8, 0.8), (1.6, 4.4, -0.6, 0.8)])
    return s


def edge(name):
    """Страните: гума в средата, отпред и отзад се вижда ръбът на корпуса."""
    s = Side(name, GRAPHITE, 0.58)
    s.grain(np.ones((s.h, s.w)))
    upright = name in ("left", "right")
    across = np.linspace(-s.w / 2, s.w / 2, s.w)[None] / s.dots if upright else np.linspace(s.h / 2, -s.h / 2, s.h)[:, None] / s.dots
    c = across * (1 if name != "right" else -1) * np.ones((s.h, s.w))
    band = np.clip((0.5 - np.abs(c + 0.05)) * 40 + 4, 0, 1)
    s.worn(np.clip((np.abs(c) - 0.66) * 5, 0, 1.25), 0.05, 1 - band)
    s.fill(band, GREEN * (0.85 + 0.3 * s.noise(0.7)[..., None]), 0.84, 0.0)
    s.fill(band * np.clip(s.noise(0.4) * 2 - 1.1, 0, 1) * 0.4, GREEN * 1.6, 0.66)
    s.dust(np.clip(1 - np.abs(np.abs(c + 0.05) - 0.56) * 11, 0, 1), 0.8)
    return s


def antenna():
    s = Side("antenna", np.array((30, 33, 32)) / 255, 0.8)
    s.grain(np.ones((s.h, s.w)), 0.012)
    s.fill(np.clip(s.noise(0.5) * 2.4 - 1.5, 0, 1) * 0.45, np.array((66, 70, 68)) / 255, 0.65)
    low = s.box(0, -1.17, 3.9, 0.1, 0.01, 0.03)
    s.dust(np.clip(low, 0, 1))
    return s


def main(font_path):
    font = lambda size: ImageFont.truetype(font_path, max(8, round(size)))
    sheets = np.ones((SIZE, SIZE, 3)) * PIT, np.ones((SIZE, SIZE, 3)) * (1, 0.8, 0), np.ones((SIZE, SIZE, 3)) * (0.5, 0.5, 1)
    for side in (front(font), rear(), *(edge(n) for n in ("left", "right", "top", "bottom")), antenna()):
        side.put(sheets)
    # Счупеният ръб на стъклото е белезникав.
    shard = Side("shard", np.array((112, 124, 117)) / 255, 0.4)
    shard.put(sheets)
    # Страните на копчетата, които се виждат само във фугите.
    Side("rubber", KEY_RUBBER * 0.62, 0.85).put(sheets)
    for name, sheet in zip(("diffuse", "arm", "nor_dx"), sheets):
        Image.fromarray((np.clip(sheet, 0, 1) * 255 + 0.5).astype(np.uint8)).save(OUT / f"T_Phone_{name}.png")


if __name__ == "__main__":
    main(sys.argv[1])
