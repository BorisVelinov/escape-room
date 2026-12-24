"""Електроотсекът: корпус, под, врата, тръби, кабели, мебели. Всичко е в координатите на нивото."""
import math

from shapes import (BACK, CEILING, FLOOR, FRONT, LEFT, RIGHT, RNG, V, WORLD, Frame, Model, hang, rounded)
from sign_layout import rect

LENGTH, HALF, HEIGHT = 700, 200, 240
CURVE = 75
RIBS = (120, 350, 580)


def hull_profile(half=HALF, curve=CURVE, steps=10):
    """Полупрофил на корпуса отдолу нагоре: (y, z, нормала навътре)."""
    points = [(half, 0, (-1, 0)), (half, HEIGHT - curve, (-1, 0))]
    for k in range(1, steps + 1):
        a = math.radians(90 * k / steps)
        n = (-math.cos(a), -math.sin(a))
        points.append((half - curve - curve * n[0], HEIGHT - curve - curve * n[1], n))
    return points


def hull_strip(model, points, side, x0, x1, mat, steps):
    P, N, U, F = [], [], [], []
    walked = 0
    for i, (y, z, n) in enumerate(points):
        if i:
            walked += math.dist((y, z), points[i - 1][:2])
        for k in range(steps + 1):
            x = x0 + (x1 - x0) * k / steps
            P.append((x, side * y, z))
            N.append((0, side * n[0], n[1]))
            U.append((x / 100, (points[0][1] + walked) / 100))
    for i in range(len(points) - 1):
        for k in range(steps):
            a = i * (steps + 1) + k
            F.append([a, a + 1, a + steps + 2, a + steps + 1])
    model.add(P, N, F, U, mat, 0.0)


def hull_side(name, side, x0=0, x1=LENGTH, half=HALF, curve=CURVE):
    m = Model(name)
    full = hull_profile(half, curve)
    split, stripe = 104, 107
    n = (-1, 0)
    steps = max(1, int((x1 - x0) / 50))
    hull_strip(m, [(half, 0, n), (half, split, n)], side, x0, x1, "PaintLower", steps)
    hull_strip(m, [(half, split, n), (half, stripe, n)], side, x0, x1, "PaintStripe", steps)
    hull_strip(m, [(half, stripe, n)] + full[1:], side, x0, x1, "PaintUpper", steps)
    # Гърбът дава дебелина, за да не минава светлина.
    m.box(((x0 + x1) / 2, side * (half + 12), 120), (x1 - x0, 20, 270), "DarkSteel", bevel=0.1)
    for z in (52, 150):
        m.box(((x0 + x1) / 2, side * (half - 1.4), z), (x1 - x0, 2.8, 0.8), "PaintLower" if z < 100 else "PaintUpper", bevel=0.15)
        m.box(((x0 + x1) / 2, side * (half - 2.9), z - 1.4), (x1 - x0, 0.7, 3.6), "PaintLower" if z < 100 else "PaintUpper", bevel=0.15)
    for x in range(int(x0) + 175, int(x1), 175):
        m.tube([(x, side * y, z) for y, z, _ in full], 0.45, "PaintUpper", sides=6, wear=0.7)
    m.box(((x0 + x1) / 2, side * (half - 1.5), 5), (x1 - x0, 3, 10), "PaintLower", bevel=0.4)
    return m


def ceiling(name="SM_Ceiling", x0=0, x1=LENGTH, half=HALF - CURVE):
    m = Model(name)
    steps = int((x1 - x0) / 50)
    P, N, U, F = [], [], [], []
    for i, y in enumerate((-half, 0, half)):
        for k in range(steps + 1):
            x = x0 + (x1 - x0) * k / steps
            P.append((x, y, HEIGHT))
            N.append((0, 0, -1))
            U.append((x / 100, y / 100))
    for i in range(2):
        for k in range(steps):
            a = i * (steps + 1) + k
            F.append([a, a + 1, a + steps + 2, a + steps + 1])
    m.add(P, N, F, U, "PaintUpper", 0.0)
    m.box(((x0 + x1) / 2, 0, HEIGHT + 8), (x1 - x0, 2 * (half + 90), 14), "DarkSteel", bevel=0.1)
    for y in (-half * 0.62, half * 0.62):
        m.box(((x0 + x1) / 2, y, HEIGHT - 2), (x1 - x0, 1, 4), "PaintUpper", bevel=0.15)
        m.box(((x0 + x1) / 2, y, HEIGHT - 4.3), (x1 - x0, 5, 0.8), "PaintUpper", bevel=0.15)
    return m


def rib(name, xs, half=HALF, curve=CURVE):
    """Т-образни ребра по целия профил."""
    m = Model(name)
    right = hull_profile(half, curve, 14)
    path = [(y, z, n) for y, z, n in right] + [(-y, z, (-n[0], n[1])) for y, z, n in right[::-1]]

    def sweep(x, half_width, d0, d1, mat="PaintUpper"):
        corners = [(-half_width, d0), (half_width, d0), (half_width, d1), (-half_width, d1)]
        for (a0, b0), (a1, b1), direction in zip(corners, corners[1:] + corners[:1], ((0, -1), (1, 0), (0, 1), (-1, 0))):
            P, N, U, W, F = [], [], [], [], []
            walked = 0
            for i, (y, z, n) in enumerate(path):
                if i:
                    walked += math.dist((y, z), path[i - 1][:2])
                for a, b in ((a0, b0), (a1, b1)):
                    P.append((x + a, y + n[0] * b, z + n[1] * b))
                    N.append((direction[0], n[0] * direction[1], n[1] * direction[1]))
                    U.append((walked / 100, (a + b) / 100))
                    W.append(0.75)
            for i in range(len(path) - 1):
                F.append([2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2])
            m.add(P, N, F, U, mat, W)
    for x in xs:
        sweep(x, 0.7, 0, 9)
        sweep(x, 4.5, 8.2, 9.6)
    return m


def floor():
    m = Model("SM_Floor")
    m.box((350, 0, -9), (740, 440, 12), "DarkSteel", bevel=0.1)
    for i in range(7):
        for j in range(4):
            c = (50 + i * 100, -150 + j * 100)
            m.box((c[0], c[1], -1.5), (99.3, 99.3, 3), "Floor", bevel=0.35, inset=3)
            for sx in (-1, 1):
                for sy in (-1, 1):
                    m.lathe([(1.5, 0), (1.45, 0.12), (0, 0.12)], "Steel", FLOOR.at(c[0] + sx * 45, c[1] + sy * 45, 0), 12, 0.6)
    for side in (-1, 1):
        m.box((350, side * 194, 1), (700, 12, 2.4), "DarkSteel", bevel=0.4)
    return m


def carcass(m, frame, a_edges, b_edges, depth, mat, t=1.6):
    """Кух шкаф: стени по a_edges, рафтове по b_edges и гръб. Лицето е на c = 0, навътре е отрицателно."""
    a0, a1, b0, b1 = a_edges[0], a_edges[-1], b_edges[0], b_edges[-1]
    for a in a_edges:
        m.box((a, (b0 + b1) / 2, -depth / 2), (t, b1 - b0 + t, depth), mat, frame, bevel=0.25, wear=0.25)
    for b in b_edges:
        m.box(((a0 + a1) / 2, b, -depth / 2), (a1 - a0, t, depth - 0.4), mat, frame, bevel=0.25, wear=0.25)
    m.box(((a0 + a1) / 2, (b0 + b1) / 2, -depth + 0.5), (a1 - a0, b1 - b0, 1), mat, frame, bevel=0.1, wear=0)


def end_wall(name, frame, hole=None):
    """Челна стена с ребра. Местните оси: a е Y на стаята, b нагоре, c навътре."""
    m = Model(name)
    outline = lambda s: [(-212, -8), (212, -8), (212, 250), (-212, 250)]
    base = frame.at(c=-14)
    m.plate(outline, 14, "PaintUpper", base, hole, bevel=0.2, wear=0.0)
    return m


def handwheel(m, frame, radius, mat="Red", spokes=5, dish=3.0):
    ring = [(radius * math.cos(2 * math.pi * k / 40), radius * math.sin(2 * math.pi * k / 40), dish) for k in range(40)]
    m.tube(ring, radius * 0.075 + 0.25, mat, frame, 10, closed=True, wear=0.45)
    for k in range(spokes):
        a = 2 * math.pi * k / spokes
        m.tube([(math.cos(a) * radius * 0.12, math.sin(a) * radius * 0.12, 0.6), (math.cos(a) * radius * 0.55, math.sin(a) * radius * 0.55, dish * 0.6),
                (math.cos(a) * radius, math.sin(a) * radius, dish)], radius * 0.05 + 0.15, mat, frame, 8, bend=4, wear=0.5)
    m.lathe([(0, -0.6), (radius * 0.2, -0.6), (radius * 0.22, 0.2), (radius * 0.2, 1.4), (radius * 0.09, 1.6), (radius * 0.09, 2.6), (0, 2.6)], mat, frame, 20, 0.7)


def back_wall():
    m = end_wall("SM_Wall_Back", BACK)
    m.box((0, 52, 0.5), (400, 104, 0.4), "PaintLower", BACK, bevel=0.1, wear=0)
    m.box((0, 105.5, 0.55), (400, 3, 0.5), "PaintStripe", BACK, bevel=0.1, wear=0.3)
    for a in (-160, -60, 35, 175):
        m.box((a, 120, 3), (1.2, 240, 6), "PaintUpper", BACK, bevel=0.2)
        m.box((a, 120, 6.4), (8, 240, 1.2), "PaintUpper", BACK, bevel=0.2)
    # Капак на съседната камера с колело и болтове.
    hatch = BACK.at(114, 116, 0)
    m.lathe([(46, 0), (46, 3), (45, 4), (38, 4), (38, 2)], "PaintUpper", hatch, 48, 0.7)
    m.lathe([(37, 2), (37, 5.5), (35.5, 6.5), (30, 7.2), (18, 9.2), (0, 10)], "PaintLower", hatch, 48, 0.6, smooth=30)
    for k in range(18):
        a = 2 * math.pi * k / 18
        m.bolt(hatch.at(math.cos(a) * 42, math.sin(a) * 42, 4), 1.1)
    handwheel(m, hatch.at(c=12), 15)
    return m


DOOR_WALL_HOLE = rounded(102, 206.5, 17, (0, 102.2))


def front_wall():
    m = end_wall("SM_Wall_Door", FRONT.at(c=-6), DOOR_WALL_HOLE)
    m.box((-131, 52, -5.7), (148, 104, 0.4), "PaintLower", FRONT, bevel=0.1, wear=0)
    m.box((131, 52, -5.7), (148, 104, 0.4), "PaintLower", FRONT, bevel=0.1, wear=0)
    for a in (-131, 131):
        m.box((a, 105.5, -5.65), (148, 3, 0.5), "PaintStripe", FRONT, bevel=0.1, wear=0.3)
    # Рамката около отвора.
    outer = rounded(122, 226, 27, (0, 102.2))
    m.plate(outer, 8.5, "PaintDoor", FRONT.at(c=-6), DOOR_WALL_HOLE, bevel=0.8, margin=1.5)
    for a, b, spin in ((-56, 30, 0), (-56, 105, 0), (-56, 180, 0), (56, 30, 0), (56, 105, 0), (56, 180, 0)):
        m.bolt(FRONT.at(a, b, 2.5), 1.2)
    for a in (-100, 100, 160):
        m.box((a, 120, -3), (1.2, 240, 6), "PaintUpper", FRONT, bevel=0.2)
        m.box((a, 120, 0.4), (8, 240, 1.2), "PaintUpper", FRONT, bevel=0.2)
    return m


def door_leaf():
    """Крилото. Нулата е пантата, крилото е по +Y, играчът в отсека го гледа откъм -X."""
    m = Model("SM_Door_Leaf")
    inside = Frame((-3.5, 50, 102.2), (0, -1, 0), (0, 0, 1), (-1, 0, 0))
    outline = rounded(98.6, 203.4, 15.5)
    # Две лица, гръб в гръб.
    for face in (Frame((0, 50, 102.2), (0, -1, 0), (0, 0, 1), (-1, 0, 0)), Frame((0, 50, 102.2), (0, 1, 0), (0, 0, 1), (1, 0, 0))):
        m.plate(outline, 3.5, "PaintDoor", face, bevel=0.7)
        m.plate(rounded(92, 197, 13), 5.2, "PaintDoor", face, rounded(82, 187, 9), bevel=0.6, margin=1)
        for b in (-46, 46):
            m.box((0, b, 4.2), (84, 6, 2.6), "PaintDoor", face, bevel=0.5)
        m.lathe([(17, 3.4), (17, 4.6), (16, 5.4), (6, 5.8), (5, 9), (0, 9)], "PaintDoor", face, 36, 0.8)
        handwheel(m, face.at(c=9), 19, "Red")
        # Лостове към резетата.
        for k, (a, b) in enumerate(((-38, 62), (38, 62), (-38, 0), (38, 0), (-38, -62), (38, -62))):
            m.box((a, b, 5.2), (15, 4, 1.8), "Steel", face.at(), bevel=0.4)
            m.lathe([(3.4, 3.4), (3.4, 7), (2.6, 7.6), (0, 7.6)], "Steel", face.at(a - math.copysign(5, a), b), 18, 0.8)
            m.tube([(a - math.copysign(5, a), b, 6), (math.copysign(4, a), b * 0.12, 6)], 0.9, "Steel", face, 8, wear=0.5)
    # Гумено уплътнение и панти.
    ring = rounded(95, 200, 14)
    m.tube([(p[0], p[1], 0.3) for p in ring(0)], 0.9, "Rubber", inside, 8, closed=True)
    for z in (38, 166):
        m.cylinder(2.6, 18, "Steel", Frame((0, -1, z - 9)), 18, 0.5)
        m.box((3, 7, z), (2.4, 15, 9), "Steel", bevel=0.5)
    return m


# ------------------------------------------------------------------ Инсталации

def flange(m, frame, radius, mat):
    m.lathe([(radius, -1.8), (radius * 1.62, -1.8), (radius * 1.66, -1.5), (radius * 1.66, -0.15), (radius * 1.6, 0), (radius * 1.6, 0.02),
             (radius * 1.66, 0.15), (radius * 1.66, 1.5), (radius * 1.62, 1.8), (radius, 1.8)], mat, frame, 28, 0.7, smooth=20)
    for k in range(8):
        a = 2 * math.pi * k / 8
        p = (math.cos(a) * radius * 1.38, math.sin(a) * radius * 1.38)
        m.bolt(frame.at(*p, 1.8), 0.75)
        m.lathe([(0.75, -2.7), (0.75, -1.8)], "Steel", frame.at(*p), 6, 0.8, smooth=1)


ALONG_X = Frame((0, 0, 0), (0, 1, 0), (0, 0, 1), (1, 0, 0))


def pipe_label(m, name, at, radius, length=30):
    """Цветна лента с надпис върху тръба по X, обърната към стаята и леко надолу."""
    side = 1 if at[1] < 0 else -1
    n = V((0, side * 0.8, -0.6))
    up = V((0, side * 0.6, 0.8))
    right = V((side, 0, 0))
    l, t, r, b = rect(name)
    P, N, U, F = [], [], [], []
    span = math.radians(52)
    for i in range(7):
        a = span * (i / 6 - 0.5) * 2
        d = n * math.cos(a) + up * math.sin(a)
        for k in range(2):
            P.append(V(at) + d * (radius + 0.08) + right * length * (k - 0.5))
            N.append(d)
            U.append((l + (r - l) * k, 1 - b + (b - t) * i / 6))
    for i in range(6):
        F.append([2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2])
    m.add(P, N, F, U, "Signs", 0.0)


def hanger(m, at, radius, top):
    m.tube([(at[0], at[1] + radius * math.cos(k * 0.45) * 1.08, at[2] - radius * math.sin(k * 0.45) * 1.08) for k in range(8)], 0.5, "DarkSteel", sides=6)
    m.box((at[0], at[1], (at[2] + radius + top) / 2), (3, 0.8, top - at[2] - radius), "DarkSteel", bevel=0.1)


def pipes_left():
    m = Model("SM_Pipes_Left")
    lines = ((-158, 204, 8, "PipeGreen", (70, 262, 470, 640)), (-174, 183, 4.5, "PipeBlue", (40, 300, 560)), (-137, 219, 5, "PipeBrown", (160, 420)))
    for y, z, r, mat, joints in lines:
        m.tube([(-4, y, z), (704, y, z)], r, mat, sides=28)
        for x in joints:
            flange(m, ALONG_X.at(y, z, x), r, mat)
    pipe_label(m, "water", (205, -158, 204), 8, 36)
    pipe_label(m, "water", (545, -158, 204), 8, 36)
    pipe_label(m, "air", (420, -174, 183), 4.5, 24)
    pipe_label(m, "hydraulics", (320, -137, 219), 5, 26)
    # Спускане към пода с вентил.
    m.tube([(470, -158, 204), (470, -158, 178), (470, -181, 160), (470, -181, -2)], 6, "PipeGreen", sides=24, bend=16)
    for z in (30, 148):
        flange(m, Frame((470, -181, z)), 6, "PipeGreen")
    body = Frame((470, -181, 88))
    m.lathe([(6, -14), (9, -13), (11.5, -5), (11.5, 5), (9, 13), (6, 14)], "PipeGreen", body, 28, 0.6, smooth=60)
    for z in (-15, 15):
        flange(m, body.at(c=z), 6, "PipeGreen")
    stem = Frame((470, -181, 88), (1, 0, 0), (0, 0, 1), (0, 1, 0))
    m.lathe([(8, 6), (8, 13), (10, 13), (10, 15), (4.5, 16), (4, 22), (1.4, 22), (1.4, 31), (0, 31)], "PipeGreen", stem, 28, 0.7)
    handwheel(m, stem.at(c=27), 13)
    # Тънки линии с манометър.
    m.tube([(520, -174, 183), (520, -186, 168), (520, -193, 120), (520, -193, 40), (560, -193, 40), (560, -193, -2)], 1.3, "Copper", bend=7, sides=12)
    m.tube([(528, -174, 183), (528, -186, 168), (528, -193, 128), (528, -193, 48), (568, -193, 48), (568, -193, -2)], 1.3, "Copper", bend=7, sides=12)
    for z in (70, 110):
        m.box((524, -196.5, z), (16, 5, 3), "Steel", bevel=0.4)
    gauge(m, LEFT.at(520, 138, 8), 7, "pressure_dial", 0.2)
    m.tube([(520, -193, 122), (520, -193, 131)], 1.0, "Steel", sides=10)
    for x in (120, 350, 580):
        hanger(m, (x + 9, -158, 204), 8, 228)
    return m


def gauge(m, frame, radius, dial, needle):
    m.lathe([(radius * 0.96, -4), (radius * 1.02, -3.4), (radius * 1.02, 0.4), (radius * 1.12, 0.6), (radius * 1.12, 1.6), (radius, 1.9), (radius * 0.94, 0.6)],
            "DarkSteel", frame, 36, 0.7)
    l, t, r, b = rect(dial)
    count = 36
    P = [(0, 0, 0.6)] + [(math.cos(2 * math.pi * k / count) * radius * 0.95, math.sin(2 * math.pi * k / count) * radius * 0.95, 0.6) for k in range(count)]
    U = [((l + r) / 2 + p[0] / radius * (r - l) * 0.49, 1 - (t + b) / 2 + p[1] / radius * (b - t) * 0.49) for p in P]
    m.add(P, [(0, 0, 1)] * len(P), [[0, k + 1, (k + 1) % count + 1] for k in range(count)], U, "Signs", 0.0, frame)
    m.add([(-0.35, -radius * 0.18, 0), (0.35, -radius * 0.18, 0), (0, radius * 0.78, 0)], [(0, 0, 1)] * 3, [[0, 1, 2]], [(0, 0)] * 3, "Rubber", 0.0,
          frame.at(c=0.9, spin=135 - 270 * needle))
    m.lathe([(0.9, 0.6), (0.9, 1.2), (0, 1.3)], "Rubber", frame, 12, 0.0)


def pipes_right():
    m = Model("SM_Pipes_Right")
    m.tube([(-4, 163, 202), (704, 163, 202)], 6, "PipeBrown", sides=24)
    for x in (30, 215, 400, 610):
        flange(m, ALONG_X.at(163, 202, x), 6, "PipeBrown")
    pipe_label(m, "hydraulics", (300, 163, 202), 6, 28)
    pipe_label(m, "hydraulics", (520, 163, 202), 6, 28)
    m.tube([(-4, 145, 217), (704, 145, 217)], 3, "PipeBlue", sides=18)
    for x in (120, 350, 580):
        hanger(m, (x + 9, 163, 202), 6, 224)
    # Отдушник: правоъгълен въздуховод с фланци и решетки.
    for x in range(0, 700, 100):
        m.box((x + 50, 88, 224), (98.5, 34, 24), "Galvanized", bevel=0.5)
        m.box((x + 100, 88, 224), (2.4, 38, 28), "Galvanized", bevel=0.3)
    for x in (250, 550):
        grille = Frame((x, 88, 212), (1, 0, 0), (0, 1, 0), (0, 0, -1))
        m.plate(rounded(44, 24, 1), 1.4, "PaintUpper", grille, rounded(38, 18, 0.5), margin=0.8)
        for k in range(9):
            m.box((0, -8 + k * 2, 0.7), (38, 1.6, 0.3), "PaintUpper", grille.at(b=0, tilt=0), bevel=0.05)
    # Вертикална тръба до задната стена.
    m.tube([(12, 60, -2), (12, 60, 242)], 6.5, "PipeGreen", sides=24)
    for z in (60, 172):
        flange(m, Frame((12, 60, z)), 6.5, "PipeGreen")
    return m


def cables():
    m = Model("SM_Cables")
    # Кабелна скара по тавана.
    y, z = -88, 222
    for dy in (-15, 15):
        m.box((350, y + dy, z), (700, 1.2, 5), "Galvanized", bevel=0.2)
    for x in range(10, 700, 25):
        m.box((x, y, z - 1.8), (2.4, 30, 1.2), "Galvanized", bevel=0.2)
    for x in range(60, 700, 145):
        for dy in (-15, 15):
            m.tube([(x, y + dy, z), (x, y + dy, 241)], 0.5, "Steel", sides=8)
    for k in range(9):
        r = RNG.choice((0.8, 1.1, 1.5))
        base = y - 12 + k * 3
        path = [(x, base + RNG.uniform(-0.8, 0.8), z - 1.2 + r + RNG.uniform(0, 0.5)) for x in range(-4, 721, 45)]
        m.tube(path, r, RNG.choice(("Rubber", "Rubber", "CableGrey")), sides=10, bend=20)
    # От скарата към главното табло и шкафа.
    for k, x in enumerate((410, 418, 426, 434, 442, 450)):
        r = (1.3, 1.0, 1.5, 1.0, 1.3, 1.0)[k]
        m.tube([(x, -80, z), (x, -50, 236), (x, 60, 237.5), (x, 112, 237.5), (x, 172, 218), (x, 194, 190), (x, 194, 176)], r, "Rubber", bend=16, sides=12)
        m.lathe([(r + 0.1, 0), (r + 1.1, 0), (r + 1.1, 2), (r + 0.7, 2.6), (r, 4)], "Brass", Frame((x, 194, 177.5)), 6, 0.8, smooth=1)
    for y0 in (60, 112):
        m.box((430, y0, 239), (52, 3, 0.8), "Galvanized", bevel=0.2)
    for x in (512, 524, 536):
        m.tube([(x, 112, 237.5), (x, 172, 218), (x, 190, 194), (x, 190, 162)], 1.4, "Rubber", bend=16, sides=12)
    m.tube([(450, 112, 237.0), (500, 112, 237.0), (524, 112, 237.5)], 1.4, "Rubber", bend=10, sides=12)
    # Към кутията на задната стена.
    for k, y1 in enumerate((-96, -88)):
        m.tube([(6, y1, 130), (6, y1, 205), (10, y1, 221), (40, y1, 222)], 1.1, "Rubber", bend=14, sides=12)
    for z1 in (150, 185):
        m.box((6, -92, z1), (3, 16, 2), "Galvanized", bevel=0.2)
    # Скъсаните кабели над счупената кутия и на пода.
    for k, (a, b) in enumerate((((604, 150, 214), (612, 172, 150)), ((612, 145, 217), (625, 160, 132)), ((598, 150, 212), (600, 158, 128)))):
        path = [V(a), V(a) + V((2, 9, -8)), V(b) + V((-3, 5, 26)), V(b)]
        m.tube(path, 1.0, "Rubber", bend=14, sides=10)
        d = (V(b) - (V(b) + V((-3, 5, 26)))).normalized()
        for s in range(4):
            tip = V(b) + d * 3.2 + V((RNG.uniform(-1, 1), RNG.uniform(-1, 1), 0))
            m.tube([V(b), tip], 0.16, "Copper", sides=6)
    m.tube([(640, 190, 114), (640, 188, 84), (632, 150, 6), (600, 128, 1.1), (560, 140, 1.1), (530, 122, 1.1), (505, 128, 1.1)], 1.1, "Rubber", bend=26, sides=12)
    return m


# ------------------------------------------------------------------ Мебели

def bench():
    m = Model("SM_Bench")
    m.box((270, -164, 82), (180, 68, 4.5), "PaintGrey", bevel=0.6)
    m.box((270, -164, 84.4), (174, 62, 0.5), "RubberMat", bevel=0.2, wear=0.2)
    m.box((270, -130.5, 78), (176, 2, 4), "PaintGrey", bevel=0.4)
    for x in (185, 355):
        for y in (-192, -136):
            m.box((x, y, 40), (5, 5, 80), "PaintGrey", bevel=0.5)
            m.box((x, y, 0.5), (11, 11, 1), "PaintGrey", bevel=0.2)
        m.box((x, -164, 22), (4, 54, 4), "PaintGrey", bevel=0.4)
    m.box((270, -192, 22), (166, 4, 4), "PaintGrey", bevel=0.4)
    # Менгеме
    vise = Frame((350, -142, 84.6))
    m.box((0, 0, 1), (16, 14, 2), "PipeGreen", vise)
    m.box((0, 3, 6), (12, 7, 9), "PipeGreen", vise, bevel=0.9)
    m.box((0, -7, 7), (12, 4, 8), "PipeGreen", vise, bevel=0.9)
    m.box((0, -3.6, 10.6), (12.5, 1, 2.6), "Steel", vise, bevel=0.2)
    m.box((0, -0.8, 10.6), (12.5, 1, 2.6), "Steel", vise, bevel=0.2)
    m.tube([(0, -18, 6), (0, 4, 6)], 1.2, "Steel", vise, 12)
    m.tube([(-7, -17, 6), (7, -17, 6)], 0.55, "Steel", vise, 10)
    return m


def tool_board():
    """Табло за инструменти над масата."""
    m = Model("SM_Tool_Board")
    m.box((262, 134, 6), (120, 44, 1.2), "PaintGrey", LEFT, bevel=0.3)
    for a in (206, 318):
        m.box((a, 134, 3), (4, 40, 6), "PaintGrey", LEFT, bevel=0.3)
    for a in (216, 228, 242, 262, 282, 300):
        m.tube([(a, 148, 6.4), (a, 148, 9.4), (a, 149.6, 9.8)], 0.35, "Steel", LEFT, 8, bend=0.6)
    return m


def locker():
    m = Model("SM_Locker")
    m.box((130, 189.2, 97), (84, 1.2, 190), "PaintGrey", bevel=0.2)
    for x in (88.8, 171.2):
        m.box((x, 177.5, 97), (1.6, 40, 190), "PaintGrey", bevel=0.4)
        m.box((x + (1.2 if x < 130 else -1.2), 158.4, 97), (3, 1.6, 190), "PaintGrey", bevel=0.3)
    for z in (3, 60, 112, 191):
        m.box((130, 173.5, z), (81, 31, 1.8), "PaintGrey", bevel=0.4)
        m.box((130, 158.6, z - 1), (81, 1.4, 3.6), "PaintGrey", bevel=0.3)
    # Няколко предмета на рафтовете.
    m.lathe([(0, 0), (6, 0), (6.4, 0.6), (6.4, 15), (6, 15.8), (2.6, 16.4), (2.6, 19), (0, 19)], "PipeBlue", Frame((158, 179, 60.9)), 28, 0.7)
    m.lathe([(0, 0), (5, 0), (5.2, 0.5), (5.2, 11), (5, 11.4), (0, 11.4)], "PipeBrown", Frame((144, 181, 60.9)), 28, 0.7)
    for k in range(5):
        r = 9 - k * 0.1
        m.tube([(105 + r * math.cos(t * math.pi / 16), 175 + r * math.sin(t * math.pi / 16), 62 + k * 1.8) for t in range(32)], 0.9, "Rubber", sides=8, closed=True)
    m.box((110, 175.5, 120), (30, 22, 14), "PaintLower", bevel=0.8)
    return m


def locker_door():
    """Нулата е пантата, вратата е по +X, лицето гледа към -Y."""
    m = Model("SM_Locker_Door")
    face = Frame((42, 0, 97), (1, 0, 0), (0, 0, 1), (0, -1, 0))
    m.plate(rounded(83.4, 187, 1), 1.4, "PaintGrey", face, bevel=0.35)
    m.plate(rounded(70, 172, 2), 2.0, "PaintGrey", face, rounded(66, 168, 1.6), bevel=0.3, margin=0.5)
    for z in (62, 57, 52, 47, -62, -57, -52, -47):
        m.box((0, z, 1.7), (44, 1.3, 1.0), "PaintGrey", face.at(), bevel=0.35)
        m.box((0, z - 1.3, 1.42), (43, 1.2, 0.1), "Rubber", face, bevel=0.02, wear=0)
    m.plate(rounded(7, 18, 1.5, (32, 4)), 2.6, "Steel", face, bevel=0.4, margin=0.4)
    m.tube([(32, 9.5, 2.4), (32, 9.5, 5), (32, -2, 5), (32, -2, 2.4)], 0.7, "Steel", face, 10, bend=1.4, wear=0.4)
    m.box((42, 1.2, 97), (82, 1.4, 186), "PaintGrey", bevel=0.3)
    for z in (22, 97, 172):
        m.cylinder(0.9, 9, "Steel", Frame((0, -0.4, z - 4.5)), 12, 0.2)
    return m


def cabinet():
    """Шкаф за управление с уреди, вдясно от главното табло."""
    m = Model("SM_Control_Cabinet")
    m.box((529, 181, 121.5), (62, 34, 85), "PaintGrey", bevel=0.8)
    carcass(m, Frame((529, 164, 0), (-1, 0, 0), (0, 0, 1), (0, -1, 0)), (-30.2, 30.2), (5.5, 78.5), 34, "PaintGrey")
    m.box((529, 181, 2), (64, 36, 5), "DarkSteel", bevel=0.4)
    front = Frame((529, 164, 0), (-1, 0, 0), (0, 0, 1), (0, -1, 0))
    m.plate(rounded(56, 78, 1.5, (0, 120)), 1.6, "PaintGrey", front, bevel=0.4)
    gauge(m, front.at(-14, 141, 2.4), 10, "volt_dial", 0.0)
    gauge(m, front.at(14, 141, 2.4), 10, "amp_dial", 0.0)
    for k, a in enumerate((-17, 0, 17)):
        m.lathe([(2.6, 1.6), (2.6, 2.4), (1.9, 2.8), (1.7, 2.2)], "Steel", front.at(a, 116), 20, 0.6)
        knob = front.at(a, 97, 1.6)
        m.lathe([(3.4, 0), (3.4, 0.6), (2.6, 1), (2.4, 2.6), (0, 2.8)], "Rubber", knob, 20, 0.2)
        m.box((0, 0, 3), (1.3, 5.6, 1.8), "Rubber", knob.at(spin=(35, -20, 0)[k]), bevel=0.4, wear=0.3)
    m.picture(46, 9.6, rect("lights"), "Signs", front.at(0, 108.5, 1.72))
    for a in (-25, 25):
        for b in (84, 156):
            m.bolt(front.at(a, b, 1.6), 0.6)
    return m


def broken_box():
    """Изгоряла разклонителна кутия: оттук идват искрите."""
    m = Model("SM_Broken_Box")
    face = Frame((630, 199, 138), (-1, 0, 0), (0, 0, 1), (0, -1, 0))
    m.plate(rounded(44, 52, 2), 2, "Burnt", face, bevel=0.3)
    m.plate(rounded(44, 52, 2), 16, "PaintGrey", face, rounded(40, 48, 1), bevel=0.5, margin=0.5)
    m.plate(rounded(38, 46, 1), 4, "Burnt", face, bevel=0.3)
    for k in range(4):
        m.box((-12 + k * 8, 8, 6), (5, 12, 5), "Burnt", face, bevel=0.4)
        m.box((-12 + k * 8, 15.5, 5), (1.6, 5, 0.6), "Copper", face, bevel=0.1)
    for a, b, c, d in ((-14, -6, 8, -20), (-4, -4, 2, -18), (8, -8, 15, -14), (14, 0, 16, -19)):
        m.tube([(a, b, 6), (a + 1, b - 4, 11), (c, d, 9)], 0.45, "Rubber", face, 8, bend=3)
    # Вратичката виси отворена.
    lid = Frame((652, 184, 138), V((0.35, -0.93, -0.06)).normalized(), V((0.02, -0.06, 1)).normalized(), V((-0.93, -0.35, 0.0)).normalized())
    m.plate(rounded(44, 52, 2, (22, 0)), 1.2, "PaintGrey", lid, bevel=0.3)
    m.picture(26, 13, rect("voltage"), "Signs", Frame(lid.point((22, 4, -0.1)), -lid.a, lid.b, -lid.c))
    return m


def case():
    """Метален сандък за резервни части. Нулата е средата на дъното."""
    m = Model("SM_Case")
    m.box((0, 0, 11), (80, 50, 21.4), "PaintLower", bevel=0.9)
    m.box((0, 0, 25.8), (80, 50, 7.6), "PaintLower", bevel=0.9)
    m.box((0, 0, 21.9), (81.4, 51.4, 1.6), "Steel", bevel=0.4)
    for x in (-26, 0, 26):
        m.box((x, 0, 15), (4, 51, 29.6), "PaintLower", bevel=0.6)
    for sx in (-1, 1):
        for sy in (-1, 1):
            for z in (2.6, 27.4):
                m.box((sx * 38, sy * 23, z), (5, 5, 5.4), "Steel", bevel=1.2)
        end = Frame((sx * 40, 0, 13), (0, 1, 0), (0, 0, 1), (sx, 0, 0))
        m.tube([(-7, 1, 0), (-7, 1, 2.4), (-7, -3, 3), (7, -3, 3), (7, 1, 2.4), (7, 1, 0)], 0.6, "Steel", end, 10, bend=1.4, wear=0.4)
        for x in (-14, 14):
            latch = Frame((x, sx * 25.2, 21), (1, 0, 0), (0, 0, 1), (0, sx, 0))
            m.box((0, -1, 0.8), (4.4, 8, 1), "Steel", latch, bevel=0.3)
            m.box((0, 3.6, 1.1), (5.4, 1.6, 1.8), "Steel", latch, bevel=0.4)
    m.picture(30, 7.5, rect("compartment"), "Signs", Frame((13, 0, 29.95), (1, 0, 0), (0, -1, 0), (0, 0, 1)))
    return m


def open_case():
    """Същият сандък, но кух и с отделен капак. Нулата на капака е на пантата, по +X е към отварящия."""
    m, lid = Model("SM_Case_Body"), Model("SM_Case_Lid")
    for sx, size in ((-1, 0), (1, 0)):
        m.box((sx * 39, 0, 11), (2, 50, 21.4), "PaintLower", bevel=0.4)
        m.box((0, sx * 24, 11), (80, 2, 21.4), "PaintLower", bevel=0.4)
        m.box((0, sx * 24.6, 21.6), (81.4, 2.2, 1.4), "Steel", bevel=0.4)
        m.box((sx * 39.6, 0, 21.6), (2.2, 51.4, 1.4), "Steel", bevel=0.4)
        for sy in (-1, 1):
            m.box((sx * 38, sy * 23, 2.6), (5, 5, 5.4), "Steel", bevel=1.2)
        end = Frame((sx * 40, 0, 13), (0, 1, 0), (0, 0, 1), (sx, 0, 0))
        m.tube([(-7, 1, 0), (-7, 1, 2.4), (-7, -3, 3), (7, -3, 3), (7, 1, 2.4), (7, 1, 0)], 0.6, "Steel", end, 10, bend=1.4, wear=0.4)
    m.box((0, 0, 0.9), (78, 48, 1.6), "PaintLower", bevel=0.2)
    m.box((0, 0, 1.9), (76, 46, 0.5), "RubberMat", bevel=0.1, wear=0)
    for x in (-26, 0, 26):
        for sy in (-1, 1):
            m.box((x, sy * 25.2, 11), (4, 1.2, 21), "PaintLower", bevel=0.4)
    # Капакът: X е напречно на сандъка, Y по дължината.
    lid.box((25.4, 0, 6.6), (50, 80, 1.6), "PaintLower", bevel=0.5)
    for sy in (-1, 1):
        lid.box((25.4, sy * 39, 3.4), (50, 2, 6.6), "PaintLower", bevel=0.4)
    for x in (1.4, 49.4):
        lid.box((x, 0, 3.4), (2, 80, 6.6), "PaintLower", bevel=0.4)
    for y in (-26, 0, 26):
        lid.box((25.4, y, 7.2), (51, 4, 1.4), "PaintLower", bevel=0.5)
    for y in (-14, 14):
        latch = Frame((50.6, y, 0), (0, 1, 0), (0, 0, 1), (1, 0, 0))
        lid.box((0, 0, 0.8), (4.4, 8, 1), "Steel", latch, bevel=0.3)
        lid.cylinder(0.8, 8, "Steel", Frame((0, y - 4, 0), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 14, 0.2)
    lid.picture(30, 7.5, rect("compartment"), "Signs", Frame((25.4, 13, 8.05), (0, -1, 0), (-1, 0, 0), (0, 0, 1)))
    return [m, lid]


def junction_box():
    m = Model("SM_Junction_Box")
    m.box((14, -115, 116), (27, 80, 30), "PaintGrey", bevel=0.8)
    m.box((14, -115, 130.4), (28.5, 82, 1.2), "PaintGrey", bevel=0.4)
    front = Frame((27.5, -115, 116), (0, 1, 0), (0, 0, 1), (1, 0, 0))
    m.plate(rounded(72, 23, 1.5), 1.2, "PaintGrey", front, bevel=0.4)
    for a in (-33, 33):
        for b in (-8.5, 8.5):
            m.bolt(front.at(a, b, 1.2), 0.7)
    m.picture(20, 10, rect("voltage"), "Signs", Frame((28.8, -127, 116), (0, -1, 0), (0, 0, 1), (1, 0, 0)))
    for y in (-96, -88):
        m.lathe([(1.2, 0), (2.4, 0), (2.4, 2), (1.8, 2.8), (1.1, 4)], "Brass", Frame((6, y, 131)), 6, 0.8, smooth=1)
    return m


def extinguisher():
    m = Model("SM_Extinguisher")
    base = Frame((688, 178, 62))
    m.lathe([(0, 0), (6.5, 0), (7.6, 1), (7.8, 2), (7.8, 38), (7, 42), (4.5, 45), (2.4, 46.4), (2.4, 49), (0, 49)], "Red", base, 32, 0.6, smooth=45)
    m.box((0, 0, 50.5), (4, 4, 4), "Brass", base, bevel=0.5)
    m.box((-4, 0, 54), (13, 2.2, 0.8), "DarkSteel", base, bevel=0.3)
    m.box((-4, 0, 51), (11, 2, 0.8), "DarkSteel", base, bevel=0.3)
    m.tube([(0, -2, 50), (-1, -9, 49), (-3, -11.5, 34), (-3, -10, 14)], 1.1, "Rubber", base, 12, bend=7)
    m.lathe([(2.0, -7), (2.4, -7), (1.2, 0)], "Rubber", base.at(-3, -10, 14), 16, 0.1)
    for z in (12, 34):
        m.lathe([(7.85, z), (8.2, z), (8.2, z + 2), (7.85, z + 2)], "DarkSteel", base, 32, 0.4)
        m.box((6, 0, z + 1), (11, 5, 2), "DarkSteel", base, bevel=0.3)
    # Етикет по дъгата
    l, t, r, b = rect("extinguisher")
    P, N, U, F = [], [], [], []
    for k in range(9):
        a = math.radians(180 - 48 + 96 * k / 8)
        for h in (0, 1):
            P.append((math.cos(a) * 7.86, math.sin(a) * 7.86, 18 + 11 * h))
            N.append((math.cos(a), math.sin(a), 0))
            U.append((r - (r - l) * k / 8, 1 - b + (b - t) * h))
    F = [[2 * k, 2 * k + 1, 2 * k + 3, 2 * k + 2] for k in range(8)]
    m.add(P, N, F, U, "Signs", 0.0, base)
    return m


def signs():
    m = Model("SM_Signs")

    def sign(name, frame, width, holes=True):
        l, t, r, b = rect(name)
        height = width * (b - t) / (r - l)
        m.box((0, 0, 0.1), (width, height, 0.24), "Steel", frame, bevel=0.06, wear=0.4)
        m.picture(width - 0.2, height - 0.2, (l, t, r, b), "Signs", frame.at(c=0.36))
        if holes:
            for sa in (-1, 1):
                m.lathe([(0.55, 0.2), (0.5, 0.42), (0, 0.45)], "Steel", frame.at(sa * (width / 2 - 1.6), height / 2 - 1.6), 10, 0.5)
                m.lathe([(0.55, 0.2), (0.5, 0.42), (0, 0.45)], "Steel", frame.at(sa * (width / 2 - 1.6), -height / 2 + 1.6), 10, 0.5)
    # Дясната и предната стена се гледат отвътре, затова a сочи обратно.
    right = Frame((0, 200, 0), (-1, 0, 0), (0, 0, 1), (0, -1, 0))
    front = Frame((706, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    sign("voltage", right.at(-315, 132, 0.1), 34)
    sign("gas", right.at(-250, 132, 0.1), 40)
    sign("exit", front.at(0, 224, 0.1), 24)
    sign("door", front.at(-78, 136, 0.1), 30)
    sign("compartment", Frame((0.1, -10, 160), (0, -1, 0), (0, 0, 1), (1, 0, 0)), 44)
    sign("compartment", Frame((400, -199.9, 128), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 48)
    sign("extinguisher", front.at(178, 134, 0.1), 18)
    # Ленти по прага на вратата
    m.picture(100, 7, rect("stripes"), "Signs", Frame((683, 0, 0.16), (0, 1, 0), (-1, 0, 0), (0, 0, 1)))
    return m


def hall():
    """Коридорът зад вратата: същият корпус, по-тесен."""
    parts = []
    for name, side in (("SM_Hall_Left", -1), ("SM_Hall_Right", 1)):
        parts.append(hull_side(name, side, 714, 1022, 100, 40))
    parts.append(ceiling("SM_Hall_Ceiling", 714, 1022, 60))
    parts.append(rib("SM_Hall_Ribs", (800, 930), 100, 40))
    m = Model("SM_Hall_Floor")
    m.box((868, 0, -9), (308, 220, 12), "DarkSteel", bevel=0.1)
    for i in range(3):
        for j in range(2):
            m.box((766 + i * 100, -50 + j * 100, -1.5), (99.3, 99.3, 3), "Floor", bevel=0.35)
    m.box((707, 0, -1.6), (16, 104, 3), "DarkSteel", bevel=0.3)
    parts.append(m)
    end = Frame((1020, 0, 0), (0, -1, 0), (0, 0, 1), (-1, 0, 0))
    m = Model("SM_Hall_End")
    m.plate(lambda s: [(-112, -8), (112, -8), (112, 250), (-112, 250)], 14, "PaintUpper", end.at(c=-14), bevel=0.2, wear=0)
    m.plate(rounded(122, 226, 27, (0, 102.2)), 6, "PaintDoor", end, rounded(102, 206, 17, (0, 102.2)), bevel=0.8, margin=1.5)
    parts.append(m)
    m = Model("SM_Hall_Pipes")
    m.tube([(712, -78, 206), (1022, -78, 206)], 6, "PipeGreen", sides=24)
    m.tube([(712, -62, 220), (1022, -62, 220)], 4, "PipeBlue", sides=20)
    m.tube([(712, 76, 208), (1022, 76, 208)], 5, "PipeBrown", sides=20)
    for x in (760, 960):
        flange(m, ALONG_X.at(-78, 206, x), 6, "PipeGreen")
        flange(m, ALONG_X.at(76, 208, x), 5, "PipeBrown")
    for k in range(5):
        m.tube([(x, 50 - k * 2.6 + RNG.uniform(-0.5, 0.5), 234) for x in range(712, 1023, 44)], 1, "Rubber", bend=12, sides=8)
    parts.append(m)
    return parts


def build_room():
    return [hull_side("SM_Hull_Left", -1), hull_side("SM_Hull_Right", 1), ceiling(), rib("SM_Ribs", RIBS), floor(), back_wall(), front_wall(),
            door_leaf(), pipes_left(), pipes_right(), cables(), bench(), tool_board(), locker(), locker_door(), cabinet(), broken_box(),
            case(), *open_case(), junction_box(), extinguisher(), signs()] + hall()
