"""Общи дребни инсталации за коридорите и залите: скари с кабели, кутии, вентили, пожарогасители, уреди без функция."""
import math

from room import ALONG_X, flange, handwheel
from shapes import RNG, V, Frame, hang, rounded

CABLES = ("Rubber", "CableGrey", "Rubber", "PipeBrown", "CableGrey", "Rubber", "PipeBlue")


def tray(m, x0, x1, y, z, width=24, top=None, cables=7):
    """Скара с кабели по X. top: таванът, от който виси."""
    for side in (-1, 1):
        m.box(((x0 + x1) / 2, y + side * width / 2, z + 2), (x1 - x0, 0.4, 5), "Galvanized", bevel=0.08, wear=0.5)
    for k in range(int((x1 - x0) / 34) + 1):
        m.box((x0 + 8 + k * 34, y, z), (3, width, 0.5), "Galvanized", bevel=0.08, wear=0.4)
    for k in range(cables):
        at, thick = y - width / 2 + 2.5 + (width - 5) * k / max(1, cables - 1), RNG.uniform(0.7, 1.35)
        phase = RNG.uniform(0, 6)
        steps = max(2, int((x1 - x0) / 45))
        path = [(x0 + (x1 - x0) * i / steps, at + 0.6 * math.sin(i * 1.3 + phase), z + thick + 0.3 + 0.35 * abs(math.sin(i * 0.9 + phase))) for i in range(steps + 1)]
        m.tube(path, thick, CABLES[k % len(CABLES)], sides=9, wear=0)
    if top:
        for k in range(max(2, round((x1 - x0) / 150))):
            x = x0 + 20 + (x1 - x0 - 40) * k / max(1, round((x1 - x0) / 150) - 1)
            for side in (-1, 1):
                m.tube([(x, y + side * (width / 2 + 0.7), z - 1), (x, y + side * (width / 2 + 0.7), top)], 0.45, "Steel", sides=8, wear=0.4)


def clips(m, frame, points, radius=0.8):
    """Скоби, които държат тръба към стената."""
    for a, b in points:
        m.box((a, b, radius), (radius * 5, 1.4, radius * 2 + 0.5), "Steel", frame, bevel=0.2, wear=0.6)


def junction(m, frame, width=26, height=32, depth=9, up=40.0, plate=None):
    """Разпределителна кутия на стената с тръби нагоре. plate: (функция, която слага табелка)."""
    m.box((0, 0, depth / 2), (width, height, depth), "PaintGrey", frame, bevel=0.9)
    m.plate(rounded(width - 2.5, height - 2.5, 1.5), 1.1, "PaintGrey", frame.at(c=depth), bevel=0.35)
    for a in (-1, 1):
        for b in (-1, 1):
            m.bolt(frame.at(a * (width / 2 - 3), b * (height / 2 - 3), depth + 1.1), 0.55)
    for a in (-width * 0.25, width * 0.25):
        m.lathe([(1.2, 0), (2.1, 0), (2.1, 1.6), (1.5, 2.4), (1.0, 3.2)], "Brass", Frame(frame.point((a, height / 2, depth / 2)), frame.a, frame.c, frame.b), 6, 0.8, smooth=1)
        m.tube([(a, height / 2 + 1, depth / 2), (a, height / 2 + 12, depth / 2), (a, height / 2 + 18, 1.6), (a, height / 2 + up, 1.6)], 0.95, "Galvanized", frame, 10, bend=5, wear=0.2)
    if plate:
        plate(frame.at(c=depth + 1.25))


def valve(m, at, radius, mat, way):
    """Вентил на тръба по X. way е посоката на колелото."""
    x, y, z = at
    body = ALONG_X.at(y, z, x)
    m.lathe([(radius, -radius * 1.7), (radius * 1.35, -radius * 1.4), (radius * 1.75, -radius * 0.5), (radius * 1.75, radius * 0.5), (radius * 1.35, radius * 1.4), (radius, radius * 1.7)], mat, body, 26, 0.6, smooth=60)
    for c in (-1, 1):
        flange(m, body.at(c=c * radius * 2.1), radius, mat)
    way = V(way).normalized()
    side = way.cross(V((1, 0, 0))).normalized()
    stem = Frame((x, y, z), (1, 0, 0), side, way)
    m.lathe([(radius * 1.2, radius * 1.2), (radius * 1.2, radius * 2), (radius * 0.5, radius * 2.1), (radius * 0.4, radius * 2.7), (0, radius * 2.7)], mat, stem, 20, 0.6)
    m.tube([(0, 0, radius * 2.5), (0, 0, radius * 3.3)], radius * 0.2, "Steel", stem, 10, wear=0.5)
    handwheel(m, stem.at(c=radius * 3.1), radius * 1.6 + 1.5)


def extinguisher(m, frame):
    """Пожарогасител на скоба. Нулата е на стената, в средата на бутилката."""
    bottle = Frame(frame.point((0, -24, 9)), frame.a, frame.c, frame.b)
    m.lathe([(0, 0), (6.5, 0), (7.4, 1.2), (7.4, 36), (6.4, 40), (3.4, 43), (2.2, 44), (2.2, 46), (0, 46)], "Red", bottle, 32, 0.5, smooth=50)
    m.lathe([(1.9, 46), (1.9, 49), (1.2, 50), (0, 50)], "Brass", bottle, 14, 0.5)
    m.box((3.2, 26.4, 9), (10, 1.2, 1.8), "DarkSteel", frame, bevel=0.3)
    m.box((3.4, 23.6, 9), (9, 0.9, 1.5), "DarkSteel", frame, bevel=0.3)
    m.tube([(-1.5, 23.5, 9), (-9.5, 22, 10), (-10, 4, 10), (-9.2, -12, 10.5)], 1.0, "Rubber", frame, 12, bend=6, wear=0)
    m.lathe([(1.2, 0), (2.0, 7), (0, 7)], "Rubber", Frame(frame.point((-9.2, -12, 10.5)), frame.a, frame.c, -frame.b), 14, 0)
    for b in (-12, 9):
        m.lathe([(7.5, -1.4), (7.9, -1.4), (7.9, 1.4), (7.5, 1.4)], "Steel", Frame(frame.point((0, b, 9)), frame.a, frame.c, frame.b), 32, 0.6)
        m.box((0, b, 1), (10, 3, 2), "Steel", frame, bevel=0.3)


def hose(m, frame):
    """Пожарен маркуч на макара."""
    m.box((0, 0, 1), (14, 60, 2), "PaintDoor", frame, bevel=0.4)
    for c in (4, 15):
        m.lathe([(0, c), (24, c), (24, c + 0.8), (0, c + 0.8)], "Red", frame, 40, 0.7)
    for ring, radius in enumerate((13.5, 16.5, 19.5)):
        for k in range(3):
            loop = [(radius * math.cos(2 * math.pi * i / 40), radius * math.sin(2 * math.pi * i / 40), 6.5 + k * 3) for i in range(40)]
            m.tube(loop, 1.5, "CableGrey", frame, 10, closed=True, wear=0)
    m.lathe([(4, 0), (4, 17), (2.5, 18), (0, 18)], "Steel", frame, 20, 0.5)
    m.tube([(19.5, 0, 9.5), (20, -26, 10), (17, -40, 7), (14, -34, 4)], 1.5, "CableGrey", frame, 10, bend=8, wear=0)
    m.lathe([(1.6, 0), (2.3, 1), (2.3, 4), (1.1, 13), (1.4, 14), (0, 14)], "Brass", Frame(frame.point((14, -34, 4)), frame.a, frame.c, frame.b), 18, 0.5)


def rail(m, frame, a0, a1, b, reach=8, mat="Steel"):
    """Перило по стената, по оста a."""
    m.tube([(a0, b, 0), (a0, b, reach), (a1, b, reach), (a1, b, 0)], 1.7, mat, frame, 14, bend=5, wear=0.35)
    for k in range(1, max(2, round((a1 - a0) / 160))):
        a = a0 + (a1 - a0) * k / max(2, round((a1 - a0) / 160))
        m.tube([(a, b - 1, 0), (a, b - 4, reach * 0.6), (a, b - 1, reach)], 0.8, "DarkSteel", frame, 8, bend=3, wear=0.4)
        m.lathe([(3, 0), (3, 0.8), (0, 0.9)], "DarkSteel", frame.at(a, b - 1), 18, 0.5)


def dial(m, frame, radius, uv, mat, needle, glass=False):
    """Кръгъл уред. needle: ъгъл в градуси от горе, None: стрелката е отделна част. Лицето е на c = 0.35."""
    m.lathe([(radius * 1.17, -1), (radius * 1.17, 0.9), (radius * 1.12, 1.7), (radius * 1.03, 1.9), (radius, 1.5), (radius * 0.985, 0.35)], "DarkSteel", frame, 56, 0.55)
    l, t, r, b = uv
    count = 56
    P = [(0, 0, 0.35)] + [(math.cos(2 * math.pi * k / count) * radius, math.sin(2 * math.pi * k / count) * radius, 0.35) for k in range(count)]
    U = [((l + r) / 2 + p[0] / radius * (r - l) * 0.497, 1 - (t + b) / 2 + p[1] / radius * (b - t) * 0.497) for p in P]
    m.add(P, [(0, 0, 1)] * len(P), [[0, k + 1, (k + 1) % count + 1] for k in range(count)], U, mat, 0.0, frame)
    if needle is not None:
        m.box((0, radius * 0.3, 0.75), (radius * 0.06, radius * 0.95, 0.12), "Rubber", frame.at(spin=-needle), bevel=0.02, wear=0)
        m.lathe([(radius * 0.11, 0.5), (radius * 0.11, 0.95), (0, 1)], "Rubber", frame, 14, 0)
    if glass:
        m.lathe([(radius, 1.55), (radius * 0.6, 2.0), (0, 2.15)], "Clear_glass", frame, 48, 0, smooth=80)


def pilot(m, frame, mat="Rubber", radius=1.1):
    """Угаснала лампичка с обков."""
    m.lathe([(radius * 1.55, 0), (radius * 1.55, 0.5), (radius * 1.1, 0.8)], "Chrome", frame, 20, 0)
    m.lathe([(radius, 0.4), (radius, 1.0), (radius * 0.6, 1.5), (0, 1.65)], mat, frame, 18, 0, smooth=60)


def louvers(m, frame, width, height, step=2.6):
    """Вентилационни жалузи."""
    m.box((0, 0, -0.4), (width, height, 0.6), "Rubber", frame, bevel=0.1, wear=0)
    for k in range(int(height / step)):
        m.box((0, -height / 2 + step * (k + 0.5), 0.5), (width, step * 0.62, 0.5), "PaintGrey", frame.at(), bevel=0.15, wear=0.5)


def swag(m, a, b, sag, radius=0.9, mat="Rubber"):
    m.tube(hang(a, b, sag), radius, mat, sides=10, wear=0)
