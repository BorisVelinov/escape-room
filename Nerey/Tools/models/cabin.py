"""Загадка 2: коридорът с двата входа, столовата, капитанската каюта, сейфът и нещата в него.

Стаите и мебелите са в координатите на нивото. Предметите с местна нула гледат по +X, както ги очаква кодът.
"""
import math

from mathutils import noise

from cabin_layout import spot
from cabinets import CABINETS
from room import ALONG_X, carcass, ceiling, flange, handwheel, hull_profile, hull_strip, rib
from shapes import RNG, V, WORLD, Frame, Model, rounded

X0, X1 = 725, 1008
HALL = 100
DOOR = (820, 910, 200)
FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))


def wall_frame(kind, at):
    """Стена, гледана отвътре: a е надясно за гледащия, c е навън от стената."""
    a, c = {"+x": ((0, 1, 0), (-1, 0, 0)), "-x": ((0, -1, 0), (1, 0, 0)), "+y": ((-1, 0, 0), (0, -1, 0)), "-y": ((1, 0, 0), (0, 1, 0))}[kind]
    return Frame(at, a, (0, 0, 1), c)


def power(value, exponent):
    return math.copysign(abs(value) ** exponent, value)


def surface(m, mat, count_u, count_v, shape, toward, size, both=False):
    """Мека повърхност: shape(u, v) дава точка, toward(точка) посоката навън, size е размерът ѝ в см."""
    grid = [[V(shape(i / count_u, k / count_v)) for k in range(count_v + 1)] for i in range(count_u + 1)]
    P, N, U, F = [], [], [], []
    for i in range(count_u + 1):
        for k in range(count_v + 1):
            du = grid[min(i + 1, count_u)][k] - grid[max(i - 1, 0)][k]
            dv = grid[i][min(k + 1, count_v)] - grid[i][max(k - 1, 0)]
            hint = V(toward(grid[i][k]))
            n = du.cross(dv)
            n = n.normalized() if n.length > 1e-5 else hint.normalized()
            P.append(grid[i][k])
            N.append(n if n.dot(hint) >= 0 else -n)
            U.append((i / count_u * size[0] / 100, k / count_v * size[1] / 100))
    for i in range(count_u):
        for k in range(count_v):
            a = i * (count_v + 1) + k
            F.append([a, a + 1, a + count_v + 2, a + count_v + 1])
    m.add(P, N, F, U, mat)
    if both:
        m.add([p - n * 0.25 for p, n in zip(P, N)], [-n for n in N], F, U, mat)


# ------------------------------------------------------------------ Обвивката

def hall_side(name, side):
    """Стената на коридора: същият корпус, но с отвор за врата."""
    m = Model(name)
    profile = hull_profile(HALL, 40)
    n = (-1, 0)
    for x0, x1 in ((714, DOOR[0]), (DOOR[1], 1022)):
        for z0, z1, mat in ((0, 104, "PaintLower"), (104, 107, "PaintStripe"), (107, 200, "PaintUpper")):
            hull_strip(m, [(HALL, z0, n), (HALL, z1, n)], side, x0, x1, mat, 2)
        middle, width = (x0 + x1) / 2, x1 - x0
        m.box((middle, side * 106, 121), (width, 10, 250), "DarkSteel", bevel=0.1, wear=0)
        m.box((middle, side * (HALL - 1.5), 5), (width, 3, 10), "PaintLower", bevel=0.4)
        for z in (52, 150):
            m.box((middle, side * (HALL - 1.4), z), (width, 2.8, 0.8), "PaintLower" if z < 100 else "PaintUpper", bevel=0.15)
    hull_strip(m, profile[1:], side, 714, 1022, "PaintUpper", 6)
    m.box((865, side * 106, 226), (92, 10, 50), "DarkSteel", bevel=0.1, wear=0)
    # Каса от двете страни на отвора.
    for face in (wall_frame("+y" if side > 0 else "-y", (865, side * HALL, 100)), wall_frame("-y" if side > 0 else "+y", (865, side * 112, 100))):
        m.plate(rounded(106, 214, 9, (0, 1)), 3, "PaintDoor", face, rounded(89, 199, 5, (0, 0)), bevel=0.6, margin=1)
        for a in (-48.6, 48.6):
            for b in (-80, 0, 80):
                m.bolt(face.at(a, b, 3), 0.8)
    for x in (DOOR[0] + 0.4, DOOR[1] - 0.4):
        m.box((x, side * 106, 100), (0.8, 13, 200), "PaintDoor", bevel=0.1, wear=0.2)
    m.box((865, side * 106, 199.6), (90, 13, 0.8), "PaintDoor", bevel=0.1, wear=0.2)
    m.box((865, side * 106, -0.6), (90, 14, 1.8), "Steel", bevel=0.4)
    return m


def segments(side, depth):
    """Парчетата стена на стая: (рамка с нула на пода в средата, ширина, долу, горе)."""
    near, far = side * 112, side * depth
    length, middle = depth - 112, side * (112 + depth) / 2
    inner, outer = ("-y", "+y") if side > 0 else ("+y", "-y")
    return [(wall_frame("-x", (X0, middle, 0)), length, 0, 240), (wall_frame("+x", (X1, middle, 0)), length, 0, 240),
            (wall_frame(outer, ((X0 + X1) / 2, far, 0)), X1 - X0, 0, 240),
            (wall_frame(inner, ((X0 + DOOR[0]) / 2, near, 0)), DOOR[0] - X0, 0, 240),
            (wall_frame(inner, ((DOOR[1] + X1) / 2, near, 0)), X1 - DOOR[1], 0, 240),
            (wall_frame(inner, (865, near, 0)), 90, DOOR[2], 240)]


def canteen_shell():
    """Боядисана стомана с ребра, под от линолеум, тръби и въздуховод по тавана."""
    m = Model("SM_Canteen_Walls")
    for frame, width, low, high in segments(-1, 430):
        for z0, z1, mat in ((0, 96, "CanteenLower"), (96, 98.5, "Steel"), (98.5, 240, "CanteenUpper")):
            if z1 > low:
                z0 = max(z0, low)
                m.box((0, (z0 + z1) / 2, -0.6 if width < 100 or low else -5), (width, z1 - z0, 1.2 if width < 100 or low else 10), mat, frame, bevel=0.1, wear=0)
        if low or width < 100:
            continue
        m.box((0, 5, 0.8), (width, 10, 1.6), "Rubber", frame, bevel=0.3, wear=0)
        for k in range(1, int(width // 90)):
            a = -width / 2 + k * width / (width // 90)
            m.box((a, 170, 2.5), (0.9, 140, 5), "CanteenUpper", frame, bevel=0.2)
            m.box((a, 170, 5.2), (6, 140, 0.9), "CanteenUpper", frame, bevel=0.2)
    floor = Model("SM_Canteen_Floor")
    floor.box((866.5, -271, -5), (300, 330, 10), "Lino", bevel=0.1, wear=0)
    top = Model("SM_Canteen_Ceiling")
    top.box((866.5, -271, 246), (300, 342, 12), "CanteenUpper", bevel=0.1, wear=0)
    for y in (-165, -345):
        top.box((866.5, y, 236), (283, 1, 8), "CanteenUpper", bevel=0.2)
        top.box((866.5, y, 231.8), (283, 7, 0.9), "CanteenUpper", bevel=0.2)
    along = Frame((0, 0, 0), (1, 0, 0), (0, 0, 1), (0, 1, 0))
    for x, z, r, mat in ((741, 221, 6, "PipeGreen"), (756, 229, 3, "PipeBlue"), (992, 224, 5, "PipeBrown")):
        top.tube([(x, -432, z), (x, -112, z)], r, mat, sides=24)
        for y in (-390, -290, -190):
            flange(top, along.at(x, z, y), r, mat)
    for y in range(-425, -115, 104):
        top.box((960, y + 51, 226), (30, 101, 22), "Galvanized", bevel=0.5)
        top.box((960, y + 102, 226), (34, 2.4, 26), "Galvanized", bevel=0.3)
    grille = Frame((944.8, -320, 226), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    for k in range(7):
        top.box((0, -7 + k * 2.3, 0.4), (40, 1.7, 0.4), "PaintUpper", grille, bevel=0.1)
    # Кабел към лампата и ключ до входа.
    top.tube([(866, -112.5, 238.6), (866, -200, 238.6)], 0.8, "Rubber", sides=10)
    switch = wall_frame("+y", (926, -112, 125))
    top.box((0, 0, 1.4), (8, 8, 2.8), "Bakelite", switch, bevel=0.6)
    top.box((0, 0, 3.2), (2.4, 4, 1.6), "Ceramic", switch, bevel=0.4)
    return [m, floor, top]


def cabin_shell():
    """Дървена ламперия на плоскости с тъмни летви, под от линолеум с килимче."""
    m = Model("SM_Cabin_Walls")
    for frame, width, low, high in segments(1, 330):
        thin = width < 100 or low
        m.box((0, (low + high) / 2, -1.6 if thin else -6), (width, high - low, 0.8 if thin else 9), "WoodDark", frame, bevel=0.1, wear=0)
        count = max(1, round(width / 72))
        step = width / count
        for k in range(count):
            a = -width / 2 + step * (k + 0.5)
            for z0, z1 in ((10, 98), (104, 236)) if not low else ((low + 1, 238),):
                m.plate(rounded(step - 1.2, z1 - z0, 0.5, (0, (z0 + z1) / 2)), 1.2, "WoodPanel", frame.at(a, 0, -1.2), bevel=0.25, wear=0.0)
        if not low:
            m.box((0, 101, 0.2), (width, 5, 1.8), "WoodDark", frame, bevel=0.5, wear=0)
            m.box((0, 5, 0.2), (width, 9, 1.8), "WoodDark", frame, bevel=0.4, wear=0)
            m.box((0, 238, 0.6), (width, 4, 2.4), "WoodDark", frame, bevel=0.6, wear=0)
    floor = Model("SM_Cabin_Floor")
    floor.box((866.5, 221, -5), (300, 230, 10), "LinoCabin", bevel=0.1, wear=0)

    def rug(u, v):
        x, y = 842 + 58 * u, 208 + 78 * v
        return x + noise.noise(V((y * 0.05, 1, 2))) * 1.5, y, 1.0 + noise.noise(V((x * 0.07, y * 0.06, 5))) * 0.7
    surface(floor, "Rug", 24, 32, rug, lambda p: (0, 0, 1), (58, 78))
    top = Model("SM_Cabin_Ceiling")
    top.box((866.5, 221, 246), (300, 242, 12), "CabinCeiling", bevel=0.1, wear=0)
    for x in (795, 938):
        top.box((x, 221, 239), (4, 218, 2.4), "WoodDark", bevel=0.4, wear=0)
    # Тръба, която минава и през каютата: това все пак е подводница.
    top.tube([(X0 - 2, 124, 229), (X1 + 2, 124, 229)], 4.5, "CabinCeiling", sides=24)
    for x in (770, 960):
        flange(top, ALONG_X.at(124, 229, x), 4.5, "CabinCeiling")
    return [m, floor, top]


def steam_start():
    """Първите метри от коридора с пара."""
    parts = []
    for name, side in (("SM_Steam_Left", -1), ("SM_Steam_Right", 1)):
        m = Model(name)
        n = (-1, 0)
        for z0, z1, mat in ((0, 104, "PaintLower"), (104, 107, "PaintStripe")):
            hull_strip(m, [(HALL, z0, n), (HALL, z1, n)], side, 1034, 1300, mat, 5)
        hull_strip(m, [(HALL, 107, n)] + hull_profile(HALL, 40)[1:], side, 1034, 1300, "PaintUpper", 5)
        m.box((1167, side * 110, 120), (266, 18, 270), "DarkSteel", bevel=0.1, wear=0)
        parts.append(m)
    parts += [ceiling("SM_Steam_Ceiling", 1034, 1300, 60), rib("SM_Steam_Ribs", (1110, 1230), HALL, 40)]
    m = Model("SM_Steam_Floor")
    m.box((1160, 0, -9), (288, 220, 12), "DarkSteel", bevel=0.1)
    for i in range(3):
        for j in range(2):
            m.box((1066 + i * 100, -50 + j * 100, -1.5), (99.3, 99.3, 3), "Floor", bevel=0.35)
    m.box((1021, 0, -1.6), (16, 104, 3), "DarkSteel", bevel=0.3)
    parts.append(m)
    m = Model("SM_Steam_Pipes")
    m.box((1306, 0, 120), (12, 224, 270), "PaintLower", bevel=0.1, wear=0)
    for y, z, r, mat in ((-74, 200, 9, "Galvanized"), (-82, 176, 5, "PipeBrown"), (78, 204, 7, "Galvanized"), (88, 60, 6, "PipeBrown")):
        m.tube([(1034, y, z), (1302, y, z)], r, mat, sides=26)
        for x in (1080, 1190, 1280):
            flange(m, ALONG_X.at(y, z, x), r, mat)
    m.tube([(1150, 88, 60), (1150, 84, 130), (1150, 78, 200)], 3, "PipeBrown", bend=12)
    handwheel(m, Frame((1150, 78, 120), (1, 0, 0), (0, 0, 1), (0, -1, 0)), 11)
    parts.append(m)
    return parts


# ------------------------------------------------------------------ Столовата

def mug(m, frame, mat):
    m.lathe([(0, 0.4), (3.6, 0.4), (3.9, 0), (4.1, 0.5), (4.1, 8.6), (4.3, 9), (3.9, 9), (3.8, 8.5), (3.8, 1), (0, 0.9)], mat, frame, 28, 0.5)
    m.tube([(4, 0, 7.4), (6.6, 0, 7.2), (6.9, 0, 4), (4, 0, 2.2)], 0.42, mat, frame, 10, bend=1.6)


def bowl(m, frame, mat, filled=True):
    m.lathe([(0, 0.6), (4, 0.6), (4.2, 0), (4.8, 0.2), (7.6, 2.6), (8.9, 5.4), (9.1, 5.6), (8.7, 5.6), (7.2, 2.9), (4.4, 1), (0, 0.9)], mat, frame, 32, 0.45, smooth=60)
    if filled:
        m.lathe([(8.0, 3.7), (0, 3.7)], "Soup", frame, 32, 0.0)


def dish(m, frame, mat):
    m.lathe([(0, 0.3), (6.5, 0.3), (6.8, 0), (7.4, 0.3), (11.8, 1.9), (12, 2.1), (11.6, 2.2), (7.2, 0.8), (0, 0.7)], mat, frame, 36, 0.4, smooth=60)


def spoon(m, frame):
    m.tube([(0, 0, 0.5), (6, 0, 1.4), (13, 0, 0.7)], 0.28, "Chrome", frame, 8, bend=4)
    m.lathe([(0, 0.2), (1.2, 0.35), (1.9, 0.9), (1.8, 1.0), (0, 0.5)], "Chrome", frame.at(-2.2, 0), 18, 0, smooth=70, squash=0.7)


def puddle(m, center, radius, mat, frame=WORLD, seed=0.0):
    points = []
    for k in range(48):
        a = 2 * math.pi * k / 48
        r = radius * (1 + 0.55 * noise.noise(V((math.cos(a) * 1.3, math.sin(a) * 1.3, seed))))
        points.append((center[0] + math.cos(a) * r, center[1] + math.sin(a) * r * 0.75, center[2]))
    m.add([center] + points, [(0, 0, 1)] * 49, [[0, k + 1, (k + 1) % 48 + 1] for k in range(48)], [(p[0] / 100, p[1] / 100) for p in [center] + points], mat, 0.0, frame)


TABLE_TOP = 76


def canteen_table():
    m = Model("SM_Canteen_Table")
    m.box((794, -300, 74), (62, 190, 3.6), "Laminate", bevel=0.8, wear=0.3)
    # Борд, за да не падат чиниите при клатене.
    for x in (763.4, 824.6):
        m.box((x, -300, 75.6), (1.2, 191, 3.4), "Steel", bevel=0.3)
    for y in (-395, -205):
        m.box((794, y, 75.6), (62, 1.2, 3.4), "Steel", bevel=0.3)
    for y in (-365, -235):
        m.box((794, y, 71), (44, 6, 2.4), "DarkSteel", bevel=0.4)
        m.lathe([(13, 0), (13, 1), (5, 2.4), (3.6, 4), (3.6, 71)], "PaintGrey", Frame((794, y, 0)), 24, 0.6)
        for k in range(4):
            a = math.pi / 4 + k * math.pi / 2
            m.bolt(Frame((794 + math.cos(a) * 10.5, y + math.sin(a) * 10.5, 1)), 0.8)
    # Пейка до стената и дълга пейка откъм пътеката.
    for x, depth, y, length, spin in ((741, 28, -300, 196, 0), (853, 26, -304, 176, 3.0)):
        seat = Frame((x, y, 0)).at(spin=spin)
        m.box((0, 0, 44), (depth, length, 5), "SeatLeather", seat, bevel=1.8, wear=0)
        m.box((0, 0, 40.6), (depth - 2, length - 2, 2), "PaintGrey", seat, bevel=0.4)
        for b in (-length * 0.36, length * 0.36):
            m.box((0, b, 20), (depth - 8, 4, 40), "PaintGrey", seat, bevel=0.5)
            m.box((0, b, 0.7), (depth - 2, 8, 1.4), "PaintGrey", seat, bevel=0.3)
    m.box((727.6, -300, 72), (4, 196, 34), "SeatLeather", bevel=1.6, wear=0)
    return m


def canteen_dishes():
    """Вечеря, прекъсната по средата: пълни купи, паднала чаша, разсипан чай."""
    m = Model("SM_Canteen_Dishes")
    top = lambda x, y, spin=0.0, c=0.0: Frame((x, y, TABLE_TOP + c)).at(spin=spin)
    for x, y, spin, filled in ((779, -372, 20, True), (810, -352, 130, True), (780, -322, 75, False), (809, -222, 200, True)):
        dish(m, top(x, y), "Enamel")
        bowl(m, top(x + 0.8, y - 0.5, spin, 0.9).at(tilt=1.5), "Enamel", filled)
    spoon(m, top(797, -376, 65))
    spoon(m, top(793, -338, 160))
    spoon(m, Frame((812, -226, TABLE_TOP + 6.4)).at(spin=230, tilt=0))
    for x, y, spin, mat in ((800, -384, 40, "Enamel"), (770, -346, 200, "EnamelBlue"), (822, -238, 110, "Enamel")):
        mug(m, top(x, y, spin), mat)
        m.lathe([(3.7, 6.2), (0, 6.2)], "Tea", top(x, y), 24, 0)
    # Преобърнатата чаша и чаят, стигнал до ръба.
    mug(m, Frame((792, -214, TABLE_TOP + 4.2), (0, 0, 1), V((0.5, 0.86, 0)), V((0.86, -0.5, 0))), "EnamelBlue")
    puddle(m, (806, -223, TABLE_TOP + 0.06), 13, "Tea", seed=3.0)
    puddle(m, (872, -236, 0.08), 17, "Tea", seed=8.0)
    # На пода: изпусната табла, купа и лъжица.
    tray = Frame((925, -398, 1.6)).at(spin=24)
    m.plate(rounded(44, 32, 4), 0.9, "Steel", tray.at(c=-1.4), bevel=0.3)
    m.plate(rounded(44, 32, 4), 2.6, "Steel", tray.at(c=-1.4), rounded(41, 29, 3), bevel=0.3, margin=0.4)
    bowl(m, Frame((897, -405, 9.0)).at(spin=30, tilt=196), "Enamel", False)
    spoon(m, Frame((905, -376, 0)).at(spin=70))
    # Хляб на дъската се слага от нивото. Тук са трохите и салфетката.
    for _ in range(26):
        x, y = 795 + RNG.gauss(0, 9), -290 + RNG.gauss(0, 13)
        m.box((x, y, TABLE_TOP + 0.3), (RNG.uniform(0.3, 0.9), RNG.uniform(0.3, 0.8), 0.5), "Crumb", bevel=0.12, wear=0)

    def napkin(u, v):
        x, y = 806 + 17 * u, -300 + 16 * v
        return x, y, TABLE_TOP + 0.7 + 1.3 * abs(noise.noise(V((x * 0.16, y * 0.13, 4)))) + 2.2 * max(0, u - 0.7)
    surface(m, "Sheet", 16, 16, napkin, lambda p: (0, 0, 1), (17, 16), both=True)
    return m


def galley():
    """Кухненски плот с мивка, котлон, шкафчета и рафт с чинии."""
    m = Model("SM_Canteen_Galley")
    y0, y1, front = -428, -238, 960
    m.box((985, (y0 + y1) / 2, 88), (47, y1 - y0, 4), "Stainless", bevel=0.7, wear=0.1)
    m.box((1006, (y0 + y1) / 2, 99), (2, y1 - y0, 18), "Stainless", bevel=0.4, wear=0.1)
    carcass(m, wall_frame("+x", (969, -333, 0)), (-93, -46.5, 0, 46.5, 93), (8.8, 84.4), 37, "PaintGrey")
    # Тенджери и буркани за сметка на празните рафтове.
    for y, r, h, mat in ((-412, 9, 14, "Stainless"), (-392, 7, 11, "Galvanized"), (-345, 11, 17, "Stainless"), (-272, 6, 19, "PipeBlue")):
        m.lathe([(0, 0), (r, 0), (r, h), (r - 0.4, h), (r - 0.4, 0.8), (0, 0.8)], mat, Frame((993, y, 9.7)), 32, 0.4)
    m.box((986, (y0 + y1) / 2, 4), (36, y1 - y0 - 6, 8), "Rubber", bevel=0.2, wear=0)
    # Мивка с чешма, която капе.
    sink = Frame((983, -270, 90.1))
    m.plate(rounded(38, 46, 6), 0.7, "Stainless", sink, rounded(31, 39, 5), bevel=0.25, margin=0.4)
    m.plate(rounded(32, 40, 5), 0.2, "Burnt", sink.at(c=-0.05), bevel=0.05)
    m.plate(rounded(31, 39, 5), 0.3, "Stainless", sink.at(c=-0.02), rounded(24, 32, 4), bevel=0.1, margin=0.2)
    m.lathe([(2.4, 0), (2.4, 0.5), (1.6, 0.8), (0, 0.6)], "Chrome", sink.at(c=0.2), 20, 0)
    m.lathe([(2.6, 0), (2.6, 1), (1.6, 2), (1.5, 6)], "Chrome", Frame((1000, -270, 90)), 20, 0.2)
    m.tube([(1000, -270, 94), (1000, -270, 116), (984, -270, 119), (982, -270, 108)], 1.0, "Chrome", bend=7, sides=14)
    for y in (-277, -263):
        m.lathe([(1.4, 0), (1.4, 3), (0.6, 3.4), (0.6, 5), (2.2, 5), (2.2, 6.4), (0, 6.8)], "Chrome", Frame((1000, y, 90)), 18, 0.2)
    # Котлон с две плочи.
    m.box((984, -342, 92.6), (40, 58, 5), "Stainless", bevel=0.6, wear=0.2)
    for y in (-356, -328):
        m.lathe([(11.5, 0), (11.5, 0.8), (10.6, 1.4), (3, 1.4), (2.6, 1.1), (0, 1.1)], "Burnt", Frame((986, y, 95)), 36, 0.0)
        m.lathe([(1.9, 0), (1.9, 1.6), (1.5, 2), (0, 2)], "Bakelite", Frame((964, y, 92.6), (0, 1, 0), (0, 0, 1), (-1, 0, 0)), 18, 0.0)
    # Рафт с чинии, чаши и летва.
    for z in (148, 178):
        m.box((994, -333, z), (28, 186, 1.6), "Stainless", bevel=0.4, wear=0.1)
        m.tube([(981, -425, z + 5), (981, -241, z + 5)], 0.5, "Chrome", sides=10)
        for y in (-424, -333, -242):
            m.box((994, y, z - 5), (26, 1.2, 9), "Stainless", bevel=0.2, wear=0.1)
            m.tube([(981, y, z), (981, y, z + 5)], 0.4, "Chrome", sides=8)
    for y, count in ((-406, 9), (-379, 6)):
        for k in range(count):
            dish(m, Frame((994, y + RNG.uniform(-0.4, 0.4), 148.8 + k * 1.15)), "Enamel")
    for k in range(4):
        bowl(m, Frame((995, -350, 148.8 + k * 1.9)), "Enamel", False)
    for k, y in enumerate((-320, -308, -296, -272, -260)):
        mug(m, Frame((994 + RNG.uniform(-3, 3), y, 178.8 if k > 2 else 148.8)).at(spin=RNG.uniform(0, 360)), ("Enamel", "EnamelBlue")[k % 2])
    for y, r, h, mat in ((-410, 6, 17, "Galvanized"), (-394, 5, 13, "PipeBrown"), (-380, 5, 13, "PaintLower"), (-366, 6, 17, "Galvanized")):
        m.lathe([(0, 0), (r, 0), (r, h), (r + 0.4, h), (r + 0.4, h + 2), (0, h + 2.2)], mat, Frame((995, y, 178.8)), 28, 0.5)
    # Кърпа, преметната през летвата на долния рафт. Далеч е от вратичките.
    def towel(u, v):
        y, s = -262.5 + 18 * u, (v - 0.42) * 62
        wave = 0.8 * math.sin(u * 9 + 1) * min(1, abs(s) / 8) + 0.5 * noise.noise(V((y * 0.2, s * 0.08, 1)))
        a = max(-1.0, min(1.0, s / 1.4)) * math.pi / 2
        return 981 - 0.95 * math.sin(a) - max(0, s - 1.4) * 0.02 - wave * (1 if s > 0 else 0.4), y, 153.3 + 0.7 * math.cos(a) - max(0, abs(s) - 1.4)
    surface(m, "Towel", 26, 44, towel, lambda p: (p.x - 981, 0, 0.3), (18, 62), both=True)
    return m


def schedule_board():
    """Табло с графика. Листът гледа по +X."""
    m = Model("SM_Schedule")
    m.plate(rounded(78, 62, 1), 1.0, "Cork", FACE, bevel=0.2, wear=0)
    m.plate(rounded(80, 64, 1), 2.2, "WoodDark", FACE, rounded(75, 59, 0.5), bevel=0.4, margin=0.6, wear=0)
    m.picture(36, 49.5, spot("schedule"), "Cabin", FACE.at(-15, 1, 1.25, spin=0.8))
    for a, b, spin in ((22, 13, -4), (20, -13, 6)):
        m.picture(24, 20, spot("scribble"), "Cabin", FACE.at(a, b, 1.2, spin=spin))
    for a, b in ((-15, 24.5), (22, 22), (20, -4)):
        m.lathe([(0.9, 0), (0.9, 0.5), (0.5, 0.8), (0, 0.9)], "Red", FACE.at(a, b, 1.2), 14, 0.2)
    return m


def launch_plate():
    m = Model("SM_Launch_Plate")
    m.plate(rounded(70, 38, 2), 1.6, "WoodDark", FACE, bevel=0.5, wear=0)
    m.plate(rounded(64.6, 32.6, 0.6), 2.2, "Brass", FACE, bevel=0.2)
    m.picture(64, 32, spot("plate"), "Cabin", FACE.at(c=2.35))
    for a in (-30, 30):
        for b in (-14, 14):
            m.lathe([(0.9, 0), (0.8, 0.4), (0, 0.6)], "Brass", FACE.at(a, b, 2.35), 14, 0.4)
    return m


# ------------------------------------------------------------------ Каютата

def knob(m, frame):
    m.lathe([(0.9, 0), (0.6, 0.4), (0.6, 1.2), (1.3, 1.8), (1.3, 2.4), (0.8, 2.9), (0, 3)], "Brass", frame, 18, 0.1, smooth=60)


def bunk():
    m = Model("SM_Cabin_Bunk")
    face = wall_frame("-x", (800, 230, 0))
    carcass(m, face, (-95.2, -31.5, 31.5, 95.2), (1, 41), 74, "WoodDark")
    for b, h in ((3.6, 5.6), (39.4, 3.4)):
        m.box((0, b, -1), (190, h, 2), "WoodDark", face, bevel=0.2, wear=0)
    m.box((800.5, 230, 45), (2.4, 192, 9), "WoodDark", bevel=0.8, wear=0)
    for y in (135, 325):
        m.box((763, y, 58), (76, 3, 36), "WoodDark", bevel=1.0, wear=0)
    m.box((763, 230, 49), (70, 186, 13), "Sheet", bevel=4, wear=0)

    def blanket(u, v):
        """Отметнато одеяло: тръгва от стената, минава през ръба и пада отпред."""
        s = u * 87
        y = 140 + 118 * v + 5 * noise.noise(V((s * 0.03, 7, 1))) * v
        folds = 2.8 * noise.noise(V((s * 0.045, y * 0.05, 1))) + 1.3 * noise.noise(V((s * 0.13, y * 0.09, 6)))
        rise = 7 * math.exp(-((v - 0.93) / 0.055) ** 2) * (0.75 + 0.5 * noise.noise(V((s * 0.06, 3, 3))))
        if s < 70:
            return 729 + s, y, 57.6 + abs(folds) + rise
        bend = min((s - 70) / 6, 1) * math.pi / 2
        down = max(0, s - 76)
        return 799 + (5.6 + max(folds, -1.2) * 0.7) * math.sin(bend) + rise * 0.4, y, 57.6 - 3.8 * (1 - math.cos(bend)) - down + abs(folds) * math.cos(bend) + rise * math.cos(bend)
    surface(m, "Blanket", 64, 80, blanket, lambda p: (max(0, p.x - 790) * 0.3, 0, 1), (87, 118), both=True)

    def pillow(u, v):
        a, b = 2 * math.pi * u, math.pi * (v - 0.5)
        ring = max(math.cos(b), 0) ** 0.55
        x, y, z = 27 * ring * power(math.cos(a), 0.5), 17 * ring * power(math.sin(a), 0.5), 6.5 * math.sin(b)
        dent = 2.6 * math.exp(-(x * x / 160 + y * y / 70)) if z > 0 else 0
        wrinkle = 0.7 * noise.noise(V((x * 0.12, y * 0.14, 2)))
        return 763 + x, 303 + y + x * 0.08, 62 + z - dent + wrinkle
    surface(m, "Sheet", 64, 28, pillow, lambda p: p - V((763, 303, 61)), (110, 40))

    # Шкафчета над леглото.
    carcass(m, wall_frame("-x", (768, 230, 0)), (-95, -31.5, 31.5, 95), (174.5, 221.5), 41, "WoodDark")
    for k, mat in enumerate(("Blanket", "Sheet", "Blanket")):
        m.box((746, 230 + k, 177.4 + k * 4.4), (32, 44 - k * 2, 4.2), mat, bevel=1.6, wear=0)
    # Завеса на релса, събрана при краката.
    # Релсата стига до двете стени и е захваната с розетки.
    m.tube([(799, 112, 170), (799, 330, 170)], 0.7, "Brass", sides=14)
    for y, out in ((112.6, 1), (329.4, -1)):
        m.lathe([(2.4, 0), (2.4, 0.5), (1.5, 1.0), (1.1, 2.2), (0.7, 2.4)], "Brass", Frame((799, y, 170), (1, 0, 0), (0, 0, 1), (0, out, 0)), 24, 0.1)
    for k in range(10):
        y = 138.5 + k * 2.9
        m.tube([(799 + 1.15 * math.cos(t * math.pi / 8), y, 170 + 1.15 * math.sin(t * math.pi / 8) - 0.35) for t in range(16)], 0.14, "Brass", sides=6, closed=True)

    def curtain(u, v):
        y, z = 138 + 27 * u, 169 - 104 * v
        return 799 + 2.3 * math.sin(u * 30 + 0.8 * v) * (0.7 + 0.4 * v), y + 1.5 * math.sin(v * 3), z
    surface(m, "Curtain", 90, 20, curtain, lambda p: (1, 0, 0), (75, 104), both=True)
    return m


def desk():
    m = Model("SM_Cabin_Desk")
    m.box((975, 262, 73), (66, 124, 4), "WoodDark", bevel=0.9, wear=0)
    m.box((966, 256, 75.1), (40, 62, 0.6), "Leather", bevel=0.25, wear=0)
    front = wall_frame("+x", (948, 306, 0))
    carcass(m, front, (-15.4, 15.4), (2, 70.2), 58, "WoodDark")
    for b, h in ((4, 2.6), (31.5, 1.4), (50.5, 1.4)):
        m.box((0, b, -0.8), (30, h, 1.6), "WoodDark", front, bevel=0.15, wear=0)
    m.box((975, 203, 36), (60, 4, 71), "WoodDark", bevel=0.6, wear=0)
    m.box((1004, 262, 52), (2, 120, 38), "WoodDark", bevel=0.3, wear=0)
    # Борд отзад и отстрани, за да не падат нещата.
    m.box((1006, 262, 77), (1.6, 124, 5), "WoodDark", bevel=0.4, wear=0)
    # Карта, листове и молив.
    m.picture(50, 26.5, spot("chart"), "Cabin", Frame((978, 236, 75.65), (0, 1, 0), (1, 0, 0), (0, 0, 1)).at(spin=7))
    m.picture(17, 14, spot("scribble"), "Cabin", Frame((962, 270, 75.75), (0, 1, 0), (1, 0, 0), (0, 0, 1)).at(spin=-12))
    pencil = Frame((958, 256, 76.0), V((0.3, 0.95, 0)).normalized(), (0, 0, 1), V((0.95, -0.3, 0)).normalized())
    m.tube([(-7, 0, 0), (7, 0, 0)], 0.36, "PaintStripe", pencil, 6, wear=0)
    m.lathe([(0.36, 0), (0.08, 1.4), (0, 1.5)], "Ceramic", Frame(pencil.point((7, 0, 0)), pencil.b, pencil.c, pencil.a), 6, 0)
    return m


def safe_cabinet():
    """Шкафче под сейфа, рафт за книги над него и гардероб до вратата."""
    m = Model("SM_Cabin_Cabinets")
    face = wall_frame("+y", (866, 292, 0))
    carcass(m, face, (-30.2, 0, 30.2), (7.4, 84.6), 37, "WoodDark")
    m.box((0, 3.2, -19), (60, 6.4, 36), "WoodDark", face, bevel=0.3, wear=0)
    m.box((0, 87.7, -18.5), (62, 4.6, 39), "WoodDark", face, bevel=0.7, wear=0)
    m.box((866, 318, 166), (120, 23, 2.4), "WoodDark", bevel=0.5, wear=0)
    m.tube([(807, 307.5, 172), (925, 307.5, 172)], 0.45, "Brass", sides=10)
    for x in (807, 866, 925):
        m.tube([(x, 307.5, 167), (x, 307.5, 172)], 0.35, "Brass", sides=8)
        m.box((x, 319, 160.5), (2, 20, 9), "WoodDark", bevel=0.5, wear=0)
    face = wall_frame("-y", (969, 152, 0))
    carcass(m, face, (-37.2, 0, 37.2), (6.4, 91, 208.4), 39.5, "WoodDark")
    m.box((0, 2.8, -19.5), (74, 5.6, 38), "WoodDark", face, bevel=0.3, wear=0)
    m.box((0, 210.6, -19.5), (76, 3, 40), "WoodDark", face, bevel=0.6, wear=0)
    # Лост за дрехи, празна закачалка и сгънато одеяло.
    for a in (-18.6, 18.6):
        m.tube([(a - 18, 199, -20), (a + 18, 199, -20)], 0.9, "Brass", face, 14)
    m.tube([(18.6, 201.4, -20), (19.6, 200.2, -20), (18.6, 197, -20), (18.6, 195, -20)], 0.2, "Steel", face, 8, bend=0.8)
    m.tube([(18.6, 195, -20), (18.6, 188, -4), (18.6, 188, -36), (18.6, 195, -20)], 0.55, "WoodPanel", face, 10, bend=1.5, wear=0)
    for k, mat in enumerate(("Blanket", "Sheet")):
        m.box((18.6, 9.6 + k * 5, -20), (30, 4.8, 30), mat, face, bevel=1.8, wear=0)
    return m


def leaf(c):
    """Вратичка. Нулата е на пантата, лицето е по +X."""
    m = Model(c.model)
    side = 1 if c.opening == "L" else -1
    face = FACE.at(side * c.width / 2)
    w, h = c.width, c.height
    if c.style == "Wood":
        m.plate(rounded(w, h, 1), 1.5, "WoodPanel", face, bevel=0.4, wear=0)
        m.plate(rounded(w, h, 1), 0.3, "WoodDark", Frame(face.point((0, 0, 0)), face.a * -1, face.b, face.c * -1), bevel=0.05, wear=0)
        knob(m, face.at(side * (w / 2 - 4), -h / 2 + 14 if h < 60 else 6, 1.5))
    else:
        m.plate(rounded(w, h, 1), 1.8, "PaintGrey", face, bevel=0.4)
        m.plate(rounded(w - 10, h - 12, 1), 2.4, "PaintGrey", face, rounded(w - 12, h - 14, 0.6), bevel=0.2, margin=0.4)
        a = side * (w / 2 - 6)
        m.tube([(a, 26, 1.6), (a, 26, 4.4), (a, 14, 4.4), (a, 14, 1.6)], 0.5, "Chrome" if c.style == "Metal" else "Steel", face, 10, bend=1.2)
        if c.style == "Vent":
            for k in range(9):
                m.box((0, -20 + k * 3.4, 2.1), (36, 1.6, 1.0), "PaintGrey", face, bevel=0.35)
                m.box((0, -21.7 + k * 3.4, 1.86), (35, 1.3, 0.1), "Rubber", face, bevel=0.02, wear=0)
    for b in (-h / 2 + 7, h / 2 - 7):
        m.cylinder(0.5, 5, "Brass" if c.style == "Wood" else "Steel", Frame((0.8, 0, b - 2.5)), 12, 0.1)
    return m


def drawer(c):
    """Чекмедже. Нулата е средата на лицето, което гледа по +X."""
    m = Model(c.model)
    w, h, d = c.width, c.height, c.depth
    m.plate(rounded(w, h, 0.8), 1.5, "WoodPanel", FACE, bevel=0.35, wear=0)
    inner, low = w - 3, -h / 2 + 1.6
    tall = h - 5
    m.box((0, low, -d / 2), (inner, 0.8, d), "WoodDark", FACE, bevel=0.1, wear=0)
    for a in (-inner / 2 + 0.5, inner / 2 - 0.5):
        m.box((a, low + tall / 2, -d / 2), (1, tall, d), "WoodDark", FACE, bevel=0.15, wear=0)
    for depth in (0.5, d - 0.5):
        m.box((0, low + tall / 2, -depth), (inner, tall, 1), "WoodDark", FACE, bevel=0.15, wear=0)
    for a in ((-15, 15) if w > 40 else (0,)):
        knob(m, FACE.at(a, 1, 1.5))
    return m


def leaves():
    """По един модел за всеки различен размер."""
    made = {}
    for c in CABINETS:
        if c.model not in made:
            made[c.model] = drawer(c) if c.is_drawer else leaf(c)
    return list(made.values())


def first_aid():
    """Тенекиена аптечка. Нулата е средата на дъното, лицето с ключалката е по +X."""
    m = Model("SM_First_Aid")
    m.box((0, 0, 3.1), (17, 25, 6.2), "PipeGreen", bevel=0.7, wear=0.5)
    m.box((0, 0, 7.4), (17, 25, 2.2), "PipeGreen", bevel=0.7, wear=0.5)
    m.box((0, 0, 6.25), (17.3, 25.3, 0.35), "Steel", bevel=0.12, wear=0.4)
    m.picture(19, 11.4, spot("aid"), "Cabin", Frame((0.4, 0, 8.65), (0, -1, 0), (-1, 0, 0), (0, 0, 1)))
    for y in (-7, 7):
        latch = Frame((8.5, y, 5.6), (0, -1, 0), (0, 0, 1), (1, 0, 0))
        m.box((0, 0, 0.3), (2.4, 3.4, 0.5), "Chrome", latch, bevel=0.15, wear=0.3)
    m.tube([(8.4, -3.4, 3.4), (10.2, -3.4, 3.0), (10.2, 3.4, 3.0), (8.4, 3.4, 3.4)], 0.3, "Chrome", bend=0.9, sides=10)
    return m


def paper(name, tile, width, height):
    """Листче. Лицето е по +X."""
    m = Model(name)
    m.box((0, 0, 0.05), (width, height, 0.1), "Paper", FACE, bevel=0.02, wear=0)
    m.picture(width - 0.1, height - 0.1, spot(tile), "Cabin", FACE.at(c=0.22))
    return m


def books():
    """Книги на рафта над сейфа. Гърбовете са към стаята, последните две са се наклонили."""
    m = Model("SM_Cabin_Books")
    l, t, r, b = spot("books")
    count, x = 13, 885.0
    for k in range(count):
        width, height, depth = RNG.uniform(2.6, 4.2), RNG.uniform(18.5, 24), RNG.uniform(13, 16)
        lean = 0 if k < count - 2 else 9
        x -= width + 0.15 + (2.2 if k == count - 2 else 0)
        # Местна система: a надясно за гледащия, b нагоре, c към стаята.
        book = wall_frame("+y", (x + width / 2, 312, 167.3)).at(spin=-lean)
        cover = ("Leather", "Felt", "SafePaint", "WoodDark")[k % 4]
        for a in (-width / 2 + 0.15, width / 2 - 0.15):
            m.box((a, height / 2, -depth / 2), (0.3, height, depth), cover, book, bevel=0.1, wear=0)
        m.box((0, height / 2, -0.15), (width, height, 0.5), cover, book, bevel=0.15, wear=0)
        m.box((0, height / 2, -depth / 2 - 0.2), (width - 0.6, height - 0.7, depth - 0.9), "Paper", book, bevel=0.05, wear=0)
        m.picture(width - 0.25, height - 0.3, (l + (r - l) * k / count, t, l + (r - l) * (k + 1) / count, b), "Cabin", book.at(0, height / 2, 0.32))
    return m


def picture(m, frame, width, height, name, mat="WoodDark"):
    m.plate(rounded(width + 5, height + 5, 0.4), 2.0, mat, frame, rounded(width - 0.6, height - 0.6, 0.2), bevel=0.5, margin=0.5, wear=0)
    m.picture(width, height, spot(name), "Cabin", frame.at(c=0.9))


def cabin_photos():
    m = Model("SM_Cabin_Photos")
    wall = wall_frame("+x", (X1 - 0.1, 0, 0))
    picture(m, wall_frame("-x", (X0 + 0.1, 232, 132)).at(spin=0.6), 39, 26, "coast")
    picture(m, wall.at(285, 161, 0, spin=-1.2), 30, 21, "lake", "Brass")
    return m


def captain_photo():
    m = Model("SM_Captain_Photo")
    picture(m, FACE, 40, 30, "cake")
    return m


def safe_note():
    """Бележка, забодена с кабарче. Долният ѝ край се е подвил."""
    m = Model("SM_Safe_Note")
    l, t, r, b = spot("note")
    P, N, U, F = [], [], [], []
    for k in range(9):
        v = k / 8
        out = 0.4 + 2.2 * v ** 3
        for h in (0, 1):
            P.append((out, 14 - 28 * h, 9.6 - 19.2 * v))
            N.append((1, 0, 0.2 * v))
            U.append((l + (r - l) * h, 1 - t - (b - t) * v))
    for k in range(8):
        F.append([2 * k, 2 * k + 1, 2 * k + 3, 2 * k + 2])
    m.add(P, N, F, U, "Cabin")
    m.lathe([(1.0, 0), (1.0, 0.6), (0.5, 1), (0, 1.1)], "Brass", FACE.at(0, 8.2, 0.4), 16, 0)
    return m


def cabin_door():
    """Нулата е пантата, крилото е по +X. Коридорът го гледа откъм -Y."""
    m = Model("SM_Cabin_Door")
    for face in (Frame((44, 0, 99.8), (1, 0, 0), (0, 0, 1), (0, -1, 0)), Frame((44, 0, 99.8), (-1, 0, 0), (0, 0, 1), (0, 1, 0))):
        m.plate(rounded(87, 197, 4), 2, "PaintDoor", face, bevel=0.5)
        m.plate(rounded(74, 92, 2, (0, 42)), 2.7, "WoodPanel", face, bevel=0.4, wear=0)
        m.plate(rounded(74, 60, 2, (0, -58)), 2.7, "WoodPanel", face, bevel=0.4, wear=0)
        for k in range(6):
            m.box((0, -22 + k * 2.6, 2.4), (52, 1.6, 1.0), "PaintDoor", face, bevel=0.3)
        side = 1 if face.a.x > 0 else -1
        lock = face.at(side * 37.5, -4, 2)
        m.plate(rounded(5, 20, 2), 0.6, "Brass", lock, bevel=0.2)
        m.lathe([(1.5, 0.5), (1.2, 1), (1.0, 4.4), (0, 4.4)], "Brass", lock.at(0, 3), 16, 0.2)
        m.tube([(0, 3, 4), (-side * 5, 3, 4.6), (-side * 11.5, 2.6, 4.2)], 0.85, "Brass", lock, 12, bend=2)
        m.lathe([(0.7, 0.55), (0.5, 0.75), (0, 0.4)], "Burnt", lock.at(0, -5), 12, 0)
    for z in (28, 100, 172):
        m.cylinder(1.3, 11, "Brass", Frame((0, 0, z - 5.5)), 16, 0.3)
    return m


def cabin_lamp():
    """Кръгла каютна лампа с млечно стъкло. Нулата е на тавана."""
    base, dome = Model("SM_Cabin_Lamp"), Model("SM_Cabin_Lamp_Glass")
    down = Frame((0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, -1))
    base.lathe([(17, 0), (17, 1.6), (15.6, 3), (14.6, 3.4), (13.6, 3.2)], "Brass", down, 48, 0.1, smooth=50)
    for k in range(3):
        a = 2 * math.pi * k / 3
        base.lathe([(1, 2.6), (1, 4), (0, 4.4)], "Brass", down.at(math.cos(a) * 15.4, math.sin(a) * 15.4), 12, 0.1)
    dome.lathe([(14.2, 2.8), (13.6, 5), (11, 7.4), (6.5, 9), (0, 9.5)], "Glow", down, 48, 0.0, smooth=70)
    return [base, dome]


# ------------------------------------------------------------------ Сейфът и нещата в него

def safe():
    """Нулата на корпуса е средата на гърба, лицето е по +X. Нулата на вратата е пантата, крилото е по -Y."""
    body = Model("SM_Safe_Body")
    body.box((1.5, 0, 0), (3, 56, 50), "SafePaint", bevel=0.4)
    for z in (-23, 23):
        body.box((18, 0, z), (36, 56, 4), "SafePaint", bevel=0.8)
    for y in (-26, 26):
        body.box((18, y, 0), (36, 4, 49.6), "SafePaint", bevel=0.8)
    # Светла рамка около отвора, вътре тъмен плат и рафтче.
    body.plate(rounded(50, 44, 1.5), 0.8, "Steel", FACE.at(c=35), rounded(46, 40, 1), bevel=0.2, margin=0.3)
    body.box((3.3, 0, 0), (0.6, 47.8, 41.8), "Felt", bevel=0.1, wear=0)
    body.box((19, 0, -20.8), (32, 47.8, 0.6), "Felt", bevel=0.1, wear=0)
    for y in (-23.8, 23.8):
        body.box((19, y, 0), (32, 0.6, 41.8), "Felt", bevel=0.1, wear=0)
    for z in (-14, 0, 14):
        body.cylinder(1.0, 5, "Steel", Frame((34.9, -23.4, z), (1, 0, 0), (0, 0, 1), (0, 1, 0)).at(c=-1.6), 14, 0.2)

    leaf = Model("SM_Safe_Door")
    face = Frame((0, -28, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
    leaf.plate(rounded(55.6, 49.6, 1.6), 4, "SafePaint", face, bevel=0.8)
    back = Frame((0, -28, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    leaf.plate(rounded(45, 39, 1.2), 1.6, "Steel", back, bevel=0.4)
    for b in (-14, 0, 14):
        leaf.lathe([(1.1, 0), (1.1, 2.4), (0.8, 2.8), (0, 2.8)], "Chrome", Frame(back.point((-21.5, b, 0.8)), (1, 0, 0), (0, 0, 1), (0, -1, 0)), 16, 0.1)
    # Пулт с дисплей и гнезда за бутоните.
    pad = face.at(-6, 0, 4)
    leaf.plate(rounded(31, 45, 2), 0.7, "Bakelite", pad, bevel=0.3, wear=0)
    leaf.plate(rounded(30.6, 11, 1, (0, 17)), 1.3, "DarkSteel", pad, rounded(28, 9, 0.4, (0, 17)), bevel=0.3, margin=0.3)
    # Лост и лампа.
    lever = face.at(18, -5, 4)
    leaf.lathe([(5, 0), (5, 0.8), (4, 1.4), (2.2, 1.8), (2, 4.6), (0, 4.8)], "Chrome", lever, 30, 0.1)
    for k in range(3):
        a = math.radians(90 + 120 * k)
        leaf.tube([(0, 0, 3.6), (math.cos(a) * 7.4, math.sin(a) * 7.4, 4.4)], 0.6, "Chrome", lever, 12)
        leaf.lathe([(0, 0), (1.0, 0.3), (1.2, 1.1), (0.8, 2), (0, 2.2)], "Bakelite", lever.at(math.cos(a) * 7.4, math.sin(a) * 7.4, 3.3), 16, 0, smooth=70)
    leaf.lathe([(3.2, 0), (3.2, 0.7), (2.6, 1.1), (2.4, 0.6)], "Chrome", face.at(18, 17, 4), 24, 0.1)
    for z in (-16, 16):
        leaf.cylinder(1.5, 9, "Steel", Frame((1.4, 0.6, z - 4.5)), 16, 0.3)

    button = Model("SM_Safe_Button")
    button.plate(rounded(7.2, 6.2, 1), 1.5, "Rubber", FACE.at(c=-0.75), bevel=0.4, wear=0)
    lamp = Model("SM_Safe_Lamp")
    lamp.lathe([(2.3, -1), (2.3, 0), (1.8, 0.9), (0.9, 1.4), (0, 1.5)], "Glow", FACE, 24, 0, smooth=70)
    return [body, leaf, button, lamp]


def key(name="SM_Key_1", metal="Brass", tagged=True):
    """Ключ, който лежи по Y. Нулата е средата. Истинският е месингов, с етикет „1“."""
    m = Model(name)
    m.tube([(0, -4.4, 0), (0, 1.6, 0)], 0.42, metal, sides=14, wear=0.2)
    m.tube([(1.55 * math.cos(k * math.pi / 14), 3.1 + 1.55 * math.sin(k * math.pi / 14), 0) for k in range(28)], 0.38, metal, sides=12, closed=True, wear=0.2)
    m.lathe([(0.7, 0), (0.75, 0.3), (0.7, 0.6)], metal, Frame((0, 1.0, 0), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 14, 0.2)
    for y, w in ((-4.0, 1.5), (-3.2, 1.0), (-2.5, 1.6)):
        m.box((w / 2 + 0.2, y, 0), (w, 0.55, 0.3), metal, bevel=0.06, wear=0.3)
    if not tagged:
        return m
    m.tube([(0, 4.5, 0), (-1.4, 5.6, 0.2), (-2.6, 5.0, 0), (-1.6, 4.3, -0.2)], 0.1, "Steel", sides=6, bend=0.8)
    tag = Frame((-3.6, 3.0, -0.2), (0, -1, 0), (-1, 0, 0), (0, 0, 1))
    m.plate(rounded(4.4, 3.4, 0.6), 0.3, "Red", tag, bevel=0.08, wear=0)
    m.picture(2.6, 2.6, spot("one"), "Cabin", tag.at(c=0.42))
    return m


def access_card(name="SM_Access_Card", tile="card"):
    m = Model(name)
    m.plate(rounded(8.6, 5.4, 0.35), 0.2, "Ceramic", FACE.at(c=-0.1), bevel=0.05, wear=0)
    m.picture(8.4, 5.25, spot(tile), "Cabin", FACE.at(c=0.21))
    return m


def logbook():
    """Подвързан дневник. Лежи, корицата е нагоре, нулата е средата на дъното."""
    m = Model("SM_Logbook")
    for z in (0.3, 3.7):
        m.box((0, 0, z), (15.6, 22, 0.5), "Leather", bevel=0.2, wear=0)
    m.box((-7.6, 0, 2), (0.8, 22, 3.9), "Leather", bevel=0.35, wear=0)
    m.box((0.1, 0, 2), (14.4, 21, 3), "Paper", bevel=0.1, wear=0)
    m.picture(11, 8.2, spot("logbook"), "Cabin", Frame((0.4, 0, 4.1), (0, -1, 0), (-1, 0, 0), (0, 0, 1)).at(0, 3))
    m.tube([(5.6, -11.2, 0), (5.6, -11.2, 4.05), (5.6, 11.2, 4.05), (5.6, 11.2, 0)], 0.14, "Red", sides=6, wear=0)
    return m


def hall_signs():
    """Табелки на вратите и четецът за карта."""
    m = Model("SM_Hall_Signs")

    def sign(name, frame, width):
        l, t, r, b = spot(name)
        height = width * (b - t) / (r - l)
        m.box((0, 0, 0.3), (width, height, 0.6), "Steel", frame, bevel=0.1, wear=0.4)
        m.picture(width - 0.3, height - 0.3, (l, t, r, b), "Cabin", frame.at(c=0.72))
    sign("cabin", wall_frame("+y", (782, HALL - 0.1, 161)), 32)
    sign("canteen", wall_frame("-y", (964, -HALL + 0.1, 161)), 32)
    front = wall_frame("+x", (1019.9, 0, 0))
    sign("steam", front.at(79, 158), 27)
    reader = front.at(79, 124)
    m.box((0, 0, 2.5), (13, 21, 5), "Bakelite", reader, bevel=0.8, wear=0)
    m.picture(11, 16.5, spot("reader"), "Cabin", reader.at(0, -1, 5.12))
    m.box((0, 11.2, 3.4), (10, 1.2, 2.2), "DarkSteel", reader, bevel=0.3)
    m.tube([(1018, 79, 113), (1018, 79, 8)], 0.8, "Rubber", sides=10)
    return m


def build_cabin():
    return [hall_side("SM_Hall_Canteen", -1), hall_side("SM_Hall_Cabin", 1), *canteen_shell(), *cabin_shell(), *steam_start(),
            canteen_table(), canteen_dishes(), galley(), schedule_board(), launch_plate(), bunk(), desk(), safe_cabinet(), books(), cabin_photos(),
            captain_photo(), safe_note(), cabin_door(), *cabin_lamp(), *safe(), key(), access_card(), logbook(), hall_signs(),
            *leaves(), key("SM_Old_Key", "Steel", False), access_card("SM_Old_Card", "old_card"),
            first_aid(), paper("SM_Cook_Note", "cook", 12, 12.25), paper("SM_Chess_Note", "scribble", 12, 10)]
