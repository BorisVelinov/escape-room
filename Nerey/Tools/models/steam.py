"""Загадка 3: коридорът с пара и първите метри от радиорубката, направо в координатите на нивото.

Манометърът и вентилите са с местна нула на стената и гледат по +X, както ги очаква SteamValves.cpp.
Материалите с Wet_ са същите бои и метали, но мокри: с капки и потеци.
"""
import math

from room import ALONG_X, ceiling, flange, handwheel, hull_side, rib
from shapes import RNG, V, WORLD, Frame, Model, hang, rounded
from steam_layout import spot

X0, X1 = 1034, 2086
HALF, CURVE = 80, 30
LEAK = 1580
RIBS = (1160, 1305, 1660, 1810, 1960)
FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
RIGHT_WALL = Frame((0, HALF, 0), (-1, 0, 0), (0, 0, 1), (0, -1, 0))
DRY = {"Rubber", "RubberMat", "Steam", "Glow", "Sheet", "Burnt", "Bilge"}


def wet(m):
    m.materials = [name if name in DRY else f"Wet_{name}" for name in m.materials]
    return m


def label(m, name, at, radius, length=30, side=None):
    """Лента с надпис върху тръба по X, обърната към прохода."""
    side = side or (1 if at[1] < 0 else -1)
    n, up = V((0, side * 0.9, -0.43)), V((0, side * 0.43, 0.9))
    # Надясно за този, който гледа тръбата от прохода.
    right = V((side, 0, 0))
    l, t, r, b = spot(name)
    P, N, U, F = [], [], [], []
    for i in range(9):
        a = math.radians(50) * (i / 8 - 0.5) * 2
        d = (n * math.cos(a) + up * math.sin(a)).normalized()
        for k in range(2):
            P.append(V(at) + d * (radius + 0.1) + right * length * (k - 0.5))
            N.append(d)
            U.append((l + (r - l) * k, 1 - b + (b - t) * i / 8))
    for i in range(8):
        F.append([2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2])
    m.add(P, N, F, U, "Steam", 0.0)


def sign(m, name, frame, width):
    l, t, r, b = spot(name)
    height = width * (b - t) / (r - l)
    m.box((0, 0, 0.3), (width, height, 0.6), "Steel", frame, bevel=0.1, wear=0.4)
    m.picture(width - 0.3, height - 0.3, (l, t, r, b), "Steam", frame.at(c=0.72))
    for a in (-1, 1):
        for b in (-1, 1):
            m.lathe([(0.5, 0.6), (0.45, 0.9), (0, 0.95)], "Steel", frame.at(a * (width / 2 - 1.1), b * (height / 2 - 1.1)), 10, 0.5)


def clamp(m, y, z, radius, x, wall):
    """Скоба, която държи тръбата към стената."""
    m.tube([(x, y + math.cos(k * 0.449) * (radius + 0.25), z + math.sin(k * 0.449) * (radius + 0.25)) for k in range(14)], 0.45, "DarkSteel", sides=6, closed=True)
    m.box((x, (y + wall) / 2, z), (3.2, abs(wall - y) - radius, 1.2), "DarkSteel", bevel=0.15)
    m.box((x, wall - math.copysign(0.5, wall), z), (6, 1, 9), "DarkSteel", bevel=0.25)


# ------------------------------------------------------------------ Обвивката

def floor():
    """Решетка върху греди, под нея трюм с вода и тръби. Отстрани са рифелови листове."""
    m = Model("SM_Steam_Floor")
    length, middle = X1 - 1016, (X1 + 1016) / 2
    m.box((middle, 0, -46), (length, 200, 6), "DarkSteel", bevel=0.1, wear=0)
    for side in (-1, 1):
        m.box((middle, side * 88, -22), (length, 14, 44), "DarkSteel", bevel=0.1, wear=0)
        m.box((middle, side * 68, -1), (length, 26, 2), "Floor", bevel=0.25)
        m.box((middle, side * 55.4, -4), (length, 1.2, 8), "DarkSteel", bevel=0.2)
    for x in (1016 + 0.5, X1 - 0.5):
        m.box((x, 0, -20), (3, 170, 40), "DarkSteel", bevel=0.2, wear=0)
    m.box((1028, 0, -1.2), (24, 109, 2.6), "DarkSteel", bevel=0.3)
    x = 1041.0
    while x < X1 - 5:
        end = min(x + 104, X1 - 1)
        m.box((x - 0.6, 0, -9), (4, 110, 12), "DarkSteel", bevel=0.3)
        for y in (-53.4, 53.4):
            m.box(((x + end) / 2, y, -1.6), (end - x - 1.6, 0.8, 3.2), "Galvanized", bevel=0.12)
        for a in (x + 1, end - 1):
            m.box((a, 0, -1.6), (0.8, 106, 3.2), "Galvanized", bevel=0.12)
        # Носещите ленти са напречно, усуканите пръти надлъж.
        count = int((end - x - 2) / 4)
        for k in range(1, count):
            m.box((x + 1 + (end - x - 2) * k / count, 0, -1.6), (0.55, 106, 3.0), "Galvanized", bevel=0.08, wear=0.6)
        for y in range(-45, 46, 10):
            m.box(((x + end) / 2, y, -0.5), (end - x - 2, 0.7, 0.8), "Galvanized", bevel=0.1, wear=0.8)
        for a in (x + 6, end - 6):
            for y in (-49, 49):
                m.box((a, y, -0.1), (3.4, 5, 0.5), "Steel", bevel=0.12)
                m.bolt(Frame((a, y, 0.1)), 0.7)
        x += 104.6
    for y, z, r, mat in ((-30, -26, 5, "PipeGreen"), (-17, -30, 3, "PipeBrown"), (22, -27, 6.5, "Galvanized"), (38, -30, 2.4, "PipeBlue")):
        m.tube([(1018, y, z), (X1 - 2, y, z)], r, mat, sides=16)
        for x in range(1120, X1, 230):
            flange(m, ALONG_X.at(y, z, x), r, mat)
    return wet(m)


def bilge():
    m = Model("SM_Steam_Bilge")
    m.add([(1018, -81, -33), (X1 - 2, -81, -33), (X1 - 2, 81, -33), (1018, 81, -33)], [(0, 0, 1)] * 4, [[0, 1, 2, 3]], [(0, 0), (10.6, 0), (10.6, 1.6), (0, 1.6)], "Bilge")
    return m


# ------------------------------------------------------------------ Тръби

def pipes_left():
    """Страната на манометъра. Паропроводът идва по тавана и слиза при пробива."""
    m = Model("SM_Steam_Pipes_Left")
    # Изолиран паропровод: ламаринена обвивка с пръстени.
    m.tube([(X0 - 2, -56, 214), (LEAK, -56, 214), (LEAK, -66, 196), (LEAK, -66, 149)], 7, "Galvanized", sides=28, bend=16)
    for x in range(1070, LEAK - 30, 62):
        m.lathe([(7, -1), (7.35, -0.8), (7.35, 0.8), (7, 1)], "Steel", ALONG_X.at(-56, 214, x), 28, 0.8)
    for z in (190, 160):
        m.lathe([(7, -1), (7.35, -0.8), (7.35, 0.8), (7, 1)], "Steel", Frame((LEAK, -66, z)), 28, 0.8)
    label(m, "steam", (1230, -56, 214), 7.1, 34)
    label(m, "steam", (1510, -56, 214), 7.1, 34)
    # Спуканият фланец: горната половина е изместена и накривена, уплътнението е изгоряло.
    upper = Frame((LEAK, -66, 137))
    flange(m, upper.at(b=0.5, c=3.6, tilt=-5, spin=8), 6, "PipeBrown")
    m.tube([(LEAK, -66, 150), (LEAK, -66, 139)], 6, "PipeBrown", sides=24)
    m.lathe([(5.4, -1.4), (6.6, -1.2), (6.9, 0), (6.6, 1.3), (5.4, 1.5)], "Burnt", upper, 24, 0)
    flange(m, upper.at(c=-2.4), 6, "PipeBrown")
    m.tube([(LEAK, -66, 136), (LEAK, -66, -34)], 6, "PipeBrown", sides=24)
    for z in (68, 22):
        flange(m, Frame((LEAK, -66, z)), 6, "PipeBrown")
    m.box((LEAK, -74, 45), (18, 10, 4), "DarkSteel", bevel=0.4)
    # Линията с двата вентила: от пробива назад и надолу в трюма.
    m.tube([(LEAK, -69, 104), (1346, -69, 104), (1328, -69, 104), (1328, -69, -34)], 4, "PipeBrown", sides=22, bend=12)
    for x in (1352, 1420, 1500, 1562):
        flange(m, ALONG_X.at(-69, 104, x), 4, "PipeBrown")
    m.lathe([(6, -7), (8, -6), (8.6, 0), (8, 6), (6, 7)], "PipeBrown", Frame((LEAK, -66, 104)), 24, 0.6)
    # Вторият сноп горе
    for y, z, r, mat in ((-71, 193, 4, "PipeGreen"), (-73.5, 182, 2.2, "PipeBlue"), (-73.5, 176, 2.2, "Copper"), (-40, 226, 4.5, "PipeBrown"), (-29, 229, 2.5, "PipeBlue")):
        m.tube([(X0 - 2, y, z), (X1 + 2, y, z)], r, mat, sides=20)
        if r > 3:
            for x in (1105, 1390, 1735, 1900):
                flange(m, ALONG_X.at(y, z, x), r, mat)
    label(m, "condensate", (1880, -40, 226), 4.6, 26)
    for x in (1200, 1545, 1770, 2010):
        for y, z, r in ((-71, 193, 4), (-73.5, 182, 2.2), (-73.5, 176, 2.2)):
            clamp(m, y, z, r, x, -HALF)
    for x in (1140, 1350, 1500, 1770, 1900, 2030):
        m.box((x, -47, 236), (3, 34, 1.2), "DarkSteel", bevel=0.2)
        for y in ((-56, -40, -29) if x < LEAK else (-40, -29)):
            m.box((x, y, 231), (2.4, 0.8, 10), "DarkSteel", bevel=0.1)
    # След пробива: ниски тръби край стената.
    for z, r, mat in ((16, 6, "PipeGreen"), (33, 4, "PipeBrown"), (44, 2.4, "Copper"), (51, 2.4, "Copper")):
        m.tube([(1612, -96, z), (1612, -69, z), (2050, -69, z), (2050, -96, z)], r, mat, sides=18, bend=9)
        for x in (1700, 1870, 2000):
            clamp(m, -69, z, r, x, -HALF)
            if r > 3:
                flange(m, ALONG_X.at(-69, z, x + 34), r, mat)
    return wet(m)


def pipes_right():
    """Плътен сноп по цялата дясна стена."""
    m = Model("SM_Steam_Pipes_Right")
    lines = ((66, 15, 7, "PipeGreen"), (70, 31, 4, "PipeBrown"), (67, 45, 6, "Galvanized"), (72, 57.5, 2.6, "PipeBlue"), (72, 64.5, 2.6, "PipeBlue"), (70, 75, 4, "PipeGreen"),
             (74, 84, 1.6, "Copper"), (74, 88.5, 1.6, "Copper"), (74, 93, 1.6, "Copper"),
             (69, 178, 5, "PipeBrown"), (71, 190, 3.4, "PipeGreen"), (58, 212, 7.5, "PipeGreen"), (42, 225, 5, "Galvanized"), (31, 230, 2.4, "PipeBlue"), (73, 201, 2.4, "Copper"))
    for n, (y, z, r, mat) in enumerate(lines):
        # Едно слягане на тръбите: тънките не са идеално прави. Дебелите са, заради надписите.
        path = [(X0 - 2, y, z)] + [(x, y + RNG.uniform(-0.25, 0.25), z + RNG.uniform(-0.35, 0.2)) for x in range(1150, X1, 150) if r < 5.5] + [(X1 + 2, y, z)]
        m.tube(path, r, mat, sides=24 if r > 5 else 18)
        if r > 3:
            for x in range(1080 + (n * 67) % 190, X1 - 20, 290):
                flange(m, ALONG_X.at(y, z, x), r, mat)
    for x in range(1100, X1, 165):
        for y, z, r, _ in lines:
            if z < 205:
                clamp(m, y, z, r, x, HALF)
        m.box((x, 78.5, 50), (4, 3, 96), "DarkSteel", bevel=0.3)
        m.box((x, 45, 236), (3, 44, 1.2), "DarkSteel", bevel=0.2)
        for y, z, r in ((58, 212, 7.5), (42, 225, 5), (31, 230, 2.4)):
            m.box((x, y, (z + r + 236) / 2), (2.4, 0.8, 236 - z - r), "DarkSteel", bevel=0.1)
    label(m, "water", (1300, 58, 212), 7.6, 34)
    label(m, "water", (1860, 58, 212), 7.6, 34)
    label(m, "condensate", (1400, 67, 45), 6.1, 30)
    # Спирателни кранове по снопа
    for x, y, z, r, mat in ((1240, 66, 15, 7, "PipeGreen"), (1700, 67, 45, 6, "Galvanized"), (1950, 70, 75, 4, "PipeGreen")):
        m.lathe([(r, -8), (r * 1.5, -7), (r * 1.8, 0), (r * 1.5, 7), (r, 8)], mat, ALONG_X.at(y, z, x), 24, 0.6, smooth=60)
        stem = Frame((x, y, z), (1, 0, 0), (0, -1, 0), (0, 0, 1))
        m.lathe([(r * 0.9, r), (r * 0.9, r + 4), (2, r + 5), (1.2, r + 6), (1.2, r + 11), (0, r + 11)], mat, stem, 20, 0.7)
        handwheel(m, stem.at(c=r + 9), 7)
    # Кабели, провиснали между скобите
    for k in range(4):
        for x in range(1100, X1 - 165, 165):
            m.tube(hang((x, 76.5, 116 + k * 2.4), (x + 165, 76.5, 116 + k * 2.4), 2 + k * 0.7 + RNG.uniform(0, 1.5), 8), 0.9, "Rubber", sides=8)
    for x in range(1100, X1, 165):
        m.box((x, 76.5, 119.5), (3, 3, 12), "DarkSteel", bevel=0.3)
    # Отводнител с манометърче: къса тръба надолу
    m.tube([(1520, 72, 178), (1520, 72, 100)], 1.4, "Copper", sides=12)
    return wet(m)


def signs():
    m = Model("SM_Steam_Signs")
    sign(m, "hot", RIGHT_WALL.at(-1230, 143, 3.8), 40)
    sign(m, "radio", Frame((X1 - 0.1, 0, 227.5), (0, 1, 0), (0, 0, 1), (-1, 0, 0)), 54)
    return m


# ------------------------------------------------------------------ Манометърът и вентилите

GAUGE = (34, 24)   # височина и радиус, както в SteamValves.cpp
VALVES = (46, -46)


def station():
    m = Model("SM_Steam_Station")
    z, radius = GAUGE
    # Плоча на стената
    m.plate(rounded(66, 84, 4, (0, 27)), 1.6, "PaintGrey", FACE, bevel=0.4)
    for a in (-29, 29):
        for b in (-11, 65):
            m.bolt(FACE.at(a, b, 1.6), 1.1)
    face = FACE.at(0, z, 0)
    m.lathe([(radius + 2.4, 1), (radius + 3, 1.6), (radius + 3, 8), (radius + 4.2, 8.6), (radius + 4.2, 11.4), (radius + 3.2, 12.4), (radius + 0.3, 12.4), (radius, 11.6), (radius, 9)],
            "DarkSteel", face, 64, 0.7)
    for k in range(12):
        a = 2 * math.pi * k / 12
        m.bolt(face.at(math.cos(a) * (radius + 2.2), math.sin(a) * (radius + 2.2), 12.3), 0.55, "Brass")
    count = 64
    l, t, r, b = spot("dial")
    P = [(0, 0, 9.6)] + [(math.cos(2 * math.pi * k / count) * radius, math.sin(2 * math.pi * k / count) * radius, 9.6) for k in range(count)]
    U = [((l + r) / 2 + p[0] / radius * (r - l) * 0.498, 1 - (t + b) / 2 + p[1] / radius * (b - t) * 0.498) for p in P]
    m.add(P, [(0, 0, 1)] * len(P), [[0, k + 1, (k + 1) % count + 1] for k in range(count)], U, "Steam", 0.0, face)
    sign(m, "plate", FACE.at(0, -5.5, 1.7), 46)
    # Импулсна тръбичка от линията до уреда
    m.tube([(11, 27, -18), (11, 27, -11.5), (3.4, 27, -11.5), (3.4, 27, 12), (3.4, 15, 20)], 0.9, "Copper", bend=3, sides=12)
    m.lathe([(2.2, 0), (2.2, 3), (1.4, 4), (0, 4)], "Brass", Frame((11, 27, -15)), 6, 0.8, smooth=1)
    for y, name in zip(VALVES, ("valve_a", "valve_b")):
        body = Frame((11, y, -18), (1, 0, 0), (0, 0, 1), (0, 1, 0))
        m.lathe([(4, -9), (6.4, -8), (8, -3), (8, 3), (6.4, 8), (4, 9)], "PipeBrown", body, 28, 0.6, smooth=60)
        for c in (-10, 10):
            flange(m, body.at(c=c), 4, "PipeBrown")
        stem = Frame((11, y, -18), (0, -1, 0), (0, 0, 1), (1, 0, 0))
        m.lathe([(5.6, 5), (5.6, 9), (7, 9), (7, 10.4), (3.4, 11), (2.8, 13), (0, 13)], "PipeBrown", stem, 28, 0.7)
        for k in range(6):
            a = 2 * math.pi * k / 6
            m.bolt(stem.at(math.cos(a) * 6, math.sin(a) * 6, 10.4), 0.5)
        sign(m, name, FACE.at(-y, 6, 0.2), 22)
    return wet(m)


def needle():
    """Стрелката сочи нагоре, нулата е оста."""
    m = Model("SM_Steam_Needle")
    m.plate(lambda s: [(-1.0 + s, -6 + s), (1.0 - s, -6 + s), (0.75 - s, 8), (0.16, 19.5 - s), (-0.16, 19.5 - s), (-0.75 + s, 8)], 0.3, "Red", FACE, bevel=0.05, margin=0.1, wear=0)
    m.lathe([(2, 0), (2, 0.6), (1.4, 0.9), (0, 1)], "Brass", FACE, 24, 0.2)
    return m


def wheel():
    m = Model("SM_Steam_Wheel")
    m.lathe([(1.1, -6), (1.1, -0.5), (0, -0.5)], "Steel", FACE, 16, 0.4)
    handwheel(m, FACE, 13)
    m.lathe([(1.8, 2.4), (1.8, 3.8), (1.4, 4.2), (0, 4.2)], "Steel", FACE, 6, 0.9, smooth=1)
    return wet(m)


def gauge_glass():
    m = Model("SM_Steam_Gauge_Glass")
    m.lathe([(24, 0), (18, 0.7), (9, 1.2), (0, 1.35)], "Clear_glass", FACE, 48, 0, smooth=80)
    return m


# ------------------------------------------------------------------ Радиорубката: само входът

def radio():
    x0, x1 = X1 + 14, 2400
    parts = [hull_side("SM_Radio_Left", -1, x0, x1, 150, 60), hull_side("SM_Radio_Right", 1, x0, x1, 150, 60), ceiling("SM_Radio_Ceiling", x0, x1, 90), rib("SM_Radio_Ribs", (2170, 2320), 150, 60)]
    m = Model("SM_Radio_Floor")
    m.box(((X1 + x1) / 2, 0, -9), (x1 - X1, 320, 12), "DarkSteel", bevel=0.1)
    for i in range(3):
        for j in range(3):
            m.box((x0 + 50 + i * 100, -100 + j * 100, -1.5), (99.3, 99.3, 3), "RubberMat", bevel=0.35)
    m.box((X1 + 7, 0, -1.6), (16, 104, 3), "DarkSteel", bevel=0.3)
    # Челна стена
    m.box((x1 + 4, 0, 120), (8, 320, 260), "PaintUpper", bevel=0.1, wear=0)
    m.box((x1 - 0.2, 0, 52), (0.6, 300, 104), "PaintLower", bevel=0.1, wear=0)
    m.box((x1 - 0.3, 0, 105.5), (0.6, 300, 3), "PaintStripe", bevel=0.1, wear=0.3)
    parts.append(m)
    return parts


def build_steam():
    return [wet(hull_side("SM_Steam_Left", -1, X0, X1, HALF, CURVE)), wet(hull_side("SM_Steam_Right", 1, X0, X1, HALF, CURVE)),
            wet(ceiling("SM_Steam_Ceiling", X0, X1, HALF - CURVE)), wet(rib("SM_Steam_Ribs", RIBS, HALF, CURVE)), floor(), bilge(),
            pipes_left(), pipes_right(), signs(), station(), needle(), wheel(), gauge_glass(), *radio()]
