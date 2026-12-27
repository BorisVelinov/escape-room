"""Служебният телефон „НЕРЕЙ 071“ със счупен екран: собствен дизайн, без реални марки.

Един и същ модел е на бюрото, в ръката и в картинката за инвентара. Лицето е по +X, както го очаква ItemPickup.
Повърхността е от phone_signs.py, мерките от phone_layout.py.
"""
import math
import random

from phone_layout import BACK, BAND, BOLTS, COVER, FRONT, GRILLE, KEY, KEYS, LATCH, PLATE, SHELL, SOFT_KEY, SOFT_SLOT, SOFT_X, WELL, WINDOW, uv
from shapes import V, Frame, Model, chamfered, rounded

FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
REAR = Frame((0, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
SKIN = "Phone"
GLASS = (0.74, 0.81)            # долна и горна страна на стъклото: хлътнало е под лицето
HIT = (WINDOW[0] + 0.62, WINDOW[1] + 0.32)


class Shell(Model):
    """Модел, който помни коя част от коя страна на картинката взима цвета си."""

    def __init__(self, name):
        super().__init__(name)
        self.sides = []

    def part(self, side="auto"):
        """Всичко добавено след последното викане е от тази страна."""
        self.sides += [side] * (len(self.faces) - len(self.sides))

    def unwrap(self):
        """Слага всяко лице на мястото му в T_Phone. Точките на границата между две страни се раздвояват."""
        self.part()
        points, normals, wear, uvs, faces, seen = [], [], [], [], [], {}
        for face, slot, side in zip(self.faces, self.slots, self.sides):
            spots = [(-p.y, p.z, p.x) for p in (self.points[i] for i in face)]
            glass = self.materials[slot] != SKIN
            if side == "auto" and not glass:
                n = sum((self.normals[i] for i in face), V((0, 0, 0)))
                n = V((-n.y, n.z, n.x)).normalized()
                side = ("front" if n.z > 0 else "back") if abs(n.z) > 0.5 else ("right" if n.x > 0 else "left") if abs(n.x) > abs(n.y) else ("top" if n.y > 0 else "bottom")
            result = []
            for i, (a, b, c) in zip(face, spots):
                own = self.uvs[i]
                # Осите са така, че никоя страна не е огледална.
                place = own if glass else {
                    "front": lambda: uv("front", a, b), "back": lambda: uv("back", -a, b), "left": lambda: uv("left", c, b), "right": lambda: uv("right", -c, b),
                    "top": lambda: uv("top", -a, c), "bottom": lambda: uv("bottom", a, c),
                    "antenna": lambda: uv("antenna", own[0] * 100 - 1.95, b - 7.02), **{name: lambda name=name: uv(name, 0.3 * math.sin(a * 9), 0.3 * math.sin(b * 7)) for name in ("shard", "rubber")}}[side]()
                tag = i, round(place[0], 5), round(place[1], 5)
                if tag not in seen:
                    seen[tag] = len(points)
                    points.append(self.points[i])
                    normals.append(self.normals[i])
                    wear.append(0.0)
                    uvs.append(place)
                result.append(seen[tag])
            faces.append(result)
        self.points, self.normals, self.wear, self.uvs, self.faces = points, normals, wear, uvs, faces
        return self


def pad(m, w, h, r, center, low, high):
    """Гумено копче: прави страни, мек ръб и леко изпъкнало лице."""
    shape = rounded(w, h, r, center)
    rings = [(0.0, low), (0.0, high - 0.09), (0.012, high - 0.055), (0.035, high - 0.028), (0.075, high - 0.01), (0.12, high), (max(0.3 * h, 0.16), high + 0.018)]
    P, N, F = [], [], []
    for k, (shrink, c) in enumerate(rings):
        before, after = rings[max(k - 1, 0)], rings[min(k + 1, len(rings) - 1)]
        across, up = after[0] - before[0], after[1] - before[1]
        ring = shape(shrink)
        for i, p in enumerate(ring):
            d = V(ring[(i + 1) % len(ring)]) - V(ring[i - 1])
            out = V((d.y, -d.x, 0)).normalized()
            P.append((*p, c))
            N.append(out * up + V((0, 0, across)))
    count = len(ring)
    for k in range(len(rings) - 1):
        for i in range(count):
            n = (i + 1) % count
            F.append([k * count + i, k * count + n, (k + 1) * count + n, (k + 1) * count + i])
    wall = count
    P.append((*center, high + 0.022))
    N.append((0, 0, 1))
    F += [[(len(rings) - 1) * count + i, (len(rings) - 1) * count + (i + 1) % count, len(P) - 1] for i in range(count)]
    # Правите страни са едноцветни: рисунката отгоре би се разтеглила по тях.
    m.add(P, N, F[:wall], [(0, 0)] * len(P), SKIN, 0.0, FACE)
    m.part("rubber")
    m.add(P, N, F[wall:], [(0, 0)] * len(P), SKIN, 0.0, FACE)
    m.part("front")


def clip(points, inside, cut):
    """Отрязва многоъгълник по права."""
    result = []
    for p, q in zip(points, points[1:] + points[:1]):
        if inside(p):
            result.append(p)
        if inside(p) != inside(q):
            result.append(cut(p, q))
    return result


def shards(rng):
    """Парчетата стъкло: лъчи от удара и пръстени между тях. Едно голямо парче и средата липсват."""
    x, y, w, h = WINDOW
    x0, x1, y0, y1 = x - w / 2 + 0.01, x + w / 2 - 0.01, y - h / 2 + 0.01, y + h / 2 - 0.01
    rays = 13
    angles = [2 * math.pi * k / rays + rng.uniform(-0.17, 0.17) for k in range(rays)]
    waves = [(rng.uniform(1.5, 3.2), rng.uniform(0, 6), rng.uniform(0.03, 0.09)) for _ in range(rays)]

    def at(ray, r):
        speed, start, size = waves[ray % rays]
        a = angles[ray % rays] + size * math.sin(r * speed + start) + (2 * math.pi if ray >= rays else 0)
        return HIT[0] + math.cos(a) * r, HIT[1] + math.sin(a) * r
    pieces = []
    for ray in range(rays):
        breaks = [0.0, rng.uniform(0.2, 0.34)]
        while breaks[-1] < 3.4:
            breaks.append(breaks[-1] + rng.uniform(0.3, 0.6) * (1 + breaks[-1]))
        gone = 1 if ray in (2, 7, 8, 11) else 3 if ray in (4, 5) else 2 if ray in (3, 6) else 0
        for k, (r0, r1) in enumerate(zip(breaks, breaks[1:])):
            if k < gone:
                continue
            tilt = [rng.uniform(-0.06, 0.06) for _ in range(2)]
            steps = [r0 + (r1 - r0) * t / 3 for t in range(4)]
            piece = [at(ray, r * (1 + tilt[0] * (0 < r < 3))) for r in steps] + [at(ray + 1, r * (1 + tilt[1] * (0 < r < 3))) for r in reversed(steps)]
            if k == 0:
                piece = piece[:-1]
            for axis, limit, sign in ((0, x0, 1), (0, x1, -1), (1, y0, 1), (1, y1, -1)):
                def cut(p, q, axis=axis, limit=limit):
                    t = (limit - p[axis]) / (q[axis] - p[axis])
                    return tuple(p[i] + (q[i] - p[i]) * t for i in range(2))
                piece = clip(piece, lambda p, axis=axis, limit=limit, sign=sign: (p[axis] - limit) * sign >= 0, cut) if piece else piece
            area = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(piece, piece[1:] + piece[:1])) / 2 if piece else 0
            if area > 0.004:
                pieces.append(piece)
    return pieces


def glass(m):
    """Плексигласът: всяко парче е с дебелина, малко отместено и наклонено, затова пукнатините имат дълбочина."""
    rng = random.Random(23)
    low, high = GLASS
    for piece in shards(rng):
        cx, cy = (sum(p[i] for p in piece) / len(piece) for i in range(2))
        near = math.exp(-math.hypot(cx - HIT[0], cy - HIT[1]) / 0.8)
        gap = 0.006 + rng.uniform(0.0, 0.012) + 0.010 * near
        reach = max(math.hypot(p[0] - cx, p[1] - cy) for p in piece)
        share = 1 - gap / max(reach, 0.1)
        spots = [(cx + (p[0] - cx) * share, cy + (p[1] - cy) * share) for p in piece]
        lean = [rng.uniform(-1, 1) * (0.012 + 0.05 * near) for _ in range(2)]
        drop = -0.05 * near * rng.random()
        level = lambda p, c: c + drop + (p[0] - cx) * lean[0] + (p[1] - cy) * lean[1]
        count = len(spots)
        up = (-lean[0], -lean[1], 1)
        # Горният ръб е очупен: хваща светлината и пукнатината се вижда и право отпред.
        chip = 1 - (0.012 + 0.012 * near + rng.uniform(0, 0.012)) / max(reach * share, 0.05)
        tops = [(cx + (p[0] - cx) * chip, cy + (p[1] - cy) * chip) for p in spots]
        for c, normal, ring in ((high, up, tops), (low, (0, 0, -1), spots)):
            m.add([(*p, level(p, c)) for p in ring] + [(cx, cy, c + drop)], [normal] * (count + 1), [[i, (i + 1) % count, count] for i in range(count)],
                  [(p[0] / 100, p[1] / 100) for p in ring] + [(cx / 100, cy / 100)], "Phone_glass", 0.0, FACE)
        m.part("front")
        for p, q, s, t in zip(spots, spots[1:] + spots[:1], tops, tops[1:] + tops[:1]):
            out = (q[1] - p[1], p[0] - q[0], 0)
            if math.hypot(*out) < 0.004:
                continue
            m.add([(*p, level(p, low)), (*q, level(q, low)), (*t, level(t, high)), (*s, level(s, high))], [out] * 4, [[0, 1, 2, 3]], [(0, 0)] * 4, SKIN, 0.0, FACE)
        m.part("shard")
    # Трохи стъкло върху дисплея, там където е паднало парчето.
    for _ in range(26):
        a, r = rng.uniform(0, 2 * math.pi), abs(rng.gauss(0, 0.45))
        x, y = HIT[0] + math.cos(a) * r, HIT[1] + math.sin(a) * r - 0.1
        if abs(x - WINDOW[0]) < 1.85 and abs(y - WINDOW[1]) < 1.1:
            size = rng.uniform(0.02, 0.055)
            m.box((0, 0, size * 0.3), (size, size * rng.uniform(0.5, 1.4), size * 0.6), SKIN, FACE.at(x, y, 0.42, spin=rng.uniform(0, 90), tilt=rng.uniform(-20, 20)), bevel=0.004, wear=0)
    m.part("shard")


def phone():
    m = Shell("SM_Phone")
    # Лицето с всичките му отвори, гърбът и гумената лента между тях.
    holes = [rounded(w, h, r, (x, y)) for (x, y, w, h), r in ((WINDOW, 0.1), (SOFT_SLOT, 0.16), (WELL, 0.2), (GRILLE, 0.12))]
    m.plate(chamfered(*SHELL, soft=0.25), FRONT - 0.3, SKIN, FACE.at(c=0.3), holes, bevel=0.07, margin=0.02, wear=0)
    m.plate(chamfered(5.2, 11.8, 0.8, 0.25), 0.6, SKIN, REAR.at(c=0.4), rounded(COVER[2], COVER[3], 0.35, COVER[:2]), bevel=0.16, margin=0.05, wear=0)
    m.plate(chamfered(*BAND, soft=0.3), 0.5, SKIN, FACE.at(c=-0.05), chamfered(4.9, 11.4, 0.7), bevel=0.1, margin=0.04, wear=0)
    m.plate(chamfered(*BAND, soft=0.3), 0.5, SKIN, REAR.at(c=0.05), chamfered(4.9, 11.4, 0.7), bevel=0.1, margin=0.04, wear=0)
    # Насечки за хващане отстрани и по скосените ъгли.
    for side in (-1, 1):
        m.box((side * 2.76, 0.3, -0.05), (0.24, 7.4, 0.94), SKIN, FACE, bevel=0.07, wear=0)
        for k in range(15):
            m.box((side * 2.87, 0.3 + (k - 7) * 0.46, -0.05), (0.09, 0.2, 0.8), SKIN, FACE, bevel=0.03, wear=0)
    # Капакът на батерията, грапавините за пръста и ключалката му.
    x, y, w, h = COVER
    m.plate(rounded(w - 0.07, h - 0.07, 0.32, (x, y)), -BACK - 0.45, SKIN, REAR.at(c=0.45), bevel=0.06, margin=0.05, wear=0)
    for k in range(5):
        m.box((0, 2.55 - k * 0.2, -BACK - 0.03), (1.9 - 0.12 * k, 0.09, 0.1), SKIN, REAR, bevel=0.03, wear=0)
    x, y, w, h = LATCH
    m.box((x, y, 0.99), (w - 0.06, h - 0.06, 0.16), SKIN, REAR, bevel=0.05, wear=0)
    for k in range(-3, 4):
        m.box((k * 0.18, y, 1.06), (0.07, h - 0.2, 0.06), SKIN, REAR, bevel=0.02, wear=0)
    m.part()

    # Дъната на отворите.
    for (x, y, w, h), top in ((WINDOW, 0.42), (SOFT_SLOT, 0.62), (WELL, 0.6), (GRILLE, 0.62)):
        m.box((x, y, top - 0.1), (w + 0.06, h + 0.06, 0.2), SKIN, FACE, bevel=0.01, wear=0)
    m.part("front")
    for _, _, a, b in KEYS:
        pad(m, *KEY, 0.24, (a, b), 0.58, FRONT + 0.15)
    for a in SOFT_X:
        pad(m, *SOFT_KEY, 0.1, (a, SOFT_SLOT[1]), 0.6, FRONT + 0.07)
    # Решетката на говорителя: отвесни ребра и едно напречно, вземат цвета на корпуса под нея.
    x, y, w, h = GRILLE
    for k in range(-5, 6):
        m.box((x + k * 0.19, y, 0.80), (0.085, h + 0.04, 0.16), SKIN, FACE, bevel=0.03, wear=0)
    m.box((x, y, 0.77), (w + 0.04, 0.07, 0.14), SKIN, FACE, bevel=0.02, wear=0)
    m.part("back")

    x, y, w, h = PLATE
    m.plate(rounded(w, h, 0.08, (x, y)), 0.06, SKIN, FACE.at(c=FRONT - 0.01), bevel=0.02, margin=0.02, wear=0)
    for k, (a, b) in enumerate(BOLTS):
        bolt = FACE.at(a, b, FRONT - 0.01, spin=k * 23)
        m.lathe([(0.2, 0), (0.2, 0.05), (0.17, 0.085), (0.1, 0.09)], SKIN, bolt, 24, 0)
        m.lathe([(0.1, 0.09), (0.095, 0.02), (0, 0.02)], SKIN, bolt, 6, 0, smooth=1)
    m.part("front")
    glass(m)

    # Къса дебела антена.
    base = Frame(FACE.point((1.55, 5.7, -0.22)), FACE.a, FACE.c, FACE.b)
    m.lathe([(0.62, 0), (0.62, 0.42), (0.57, 0.5), (0.49, 0.52), (0.49, 0.6), (0.55, 0.65), (0.53, 2.2), (0.49, 2.42), (0.38, 2.56), (0.2, 2.63), (0, 2.64)], SKIN, base, 40, 0, smooth=50)
    for k in range(6):
        c = 0.85 + k * 0.24
        m.lathe([(0.535, c - 0.05), (0.575, c - 0.02), (0.575, c + 0.02), (0.53, c + 0.05)], SKIN, base, 40, 0, smooth=60)
    m.part("antenna")
    return m.unwrap()
