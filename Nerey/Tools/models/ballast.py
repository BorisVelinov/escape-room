"""Баластната палуба (загадка 7) и сцената отвън, с прости форми: етап А. Мерките са в ballast_layout.py.

Стаята е направо в координатите на нивото. Пултът е в осите на BallastConsole.cpp, а корпусът и дъното в тези на OuterSea.cpp.
"""
import math

from mathutils import noise

from ballast_layout import (BRIDGE, BRIDGE_HOLE, BRIDGE_ROOM, DECK, DESK, HULL_AXIS, HULL_RADIUS, LID, LOW, MISSILE, ROOM, SCREEN, SEABED, TOP, TOWER, WALL, WIDTH)
from missile_layout import spot
from passage import aft, deck, forward, panel, port, roof, starboard
from passage_layout import HATCH, SHAFT, SHAFTS, VESTIBULE, WELL
from room import ALONG_X
from shapes import FLOOR, Frame, Model, V

FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))


def room():
    x0, x1, half = ROOM
    hx, hy = HATCH
    walls, floors, shafts, pipes = (Model(f"SM_Ballast_{name}") for name in ("Walls", "Floor", "Shafts", "Pipes"))
    panel(walls, port(-half), x0, hx - WELL, LOW, TOP, 200)
    panel(walls, port(-half), hx + WELL, x1, LOW, TOP, 200)
    panel(walls, starboard(half), x0, x1, LOW, TOP, 200)
    panel(walls, aft(x0), -half, half, LOW, TOP, 200)
    panel(walls, forward(x1), -half, half, LOW, TOP, 200)
    # Люкът идва наполовина над левия борд: под него има ниша с шахтата на стълбата (SM_Missile_Well).
    for a, b, c, d in ((x0, hx - WELL, -half, half), (hx + WELL, x1, -half, half), (hx - WELL, hx + WELL, hy + WELL, half)):
        roof(walls, a, b, c, d, TOP)
        deck(floors, a, b, c if c == -half else -half, d, LOW, "Wet_Floor")
    for x, y in SHAFTS:
        base = FLOOR.at(x, y)
        shafts.lathe([(SHAFT, LOW), (SHAFT, TOP)], "Wet_PaintLower", base, 56, 0.2)
        for z in (LOW + 4, (LOW + TOP) / 2, TOP - 14):
            shafts.lathe([(SHAFT, z), (SHAFT + 7, z), (SHAFT + 7, z + 10), (SHAFT, z + 10)], "PaintDoor", base, 56, 0.6)
    for y, z, r, mat in ((half - 26, TOP - 28, 20, "Wet_PipeGreen"), (half - 24, LOW + 30, 20, "Wet_PipeBlue"), (half - 70, TOP - 20, 13, "Wet_PipeBrown"), (-half + 14, TOP - 18, 9, "Wet_PipeBlue")):
        pipes.tube([(x0, y, z), (x1, y, z)], r, mat, sides=24, wear=0.3)
    return [walls, floors, shafts, pipes]


def console():
    m = Model("SM_Ballast_Console")
    m.box((33, 0, DESK / 2 - 1), (66, WIDTH, DESK - 2), "PaintGrey", bevel=1.0)
    m.box((34, 0, DESK - 1), (68, WIDTH + 3, 2), "DarkSteel", bevel=0.5)
    m.box((WALL / 2, 0, 152), (WALL, WIDTH, 138), "PaintGrey", bevel=1.0)
    w, h, z = SCREEN
    for y, dz, a, b in ((0, h / 2 + 2, w + 8, 4), (0, -h / 2 - 2, w + 8, 4), (w / 2 + 2, 0, 4, h), (-w / 2 - 2, 0, 4, h)):
        m.box((WALL + 1.5, y, z + dz), (5, a, b), "Rubber", bevel=0.6)
    return m


def screen():
    """Картината от камерите. Лицето е по +X, нулата е средата."""
    m = Model("SM_Camera_Screen")
    m.picture(SCREEN[0], SCREEN[1], (0, 0, 1, 1), "CameraFeed", FACE)
    return m


def dial():
    """Уредът за наклона: черен кръг с кръст и пръстен на всеки две деления."""
    m = Model("SM_Ballast_Dial")
    m.lathe([(24, -1), (24, 1.4), (22.6, 1.4), (22.6, 0), (0, 0)], "Rubber", FACE, 56, 0)
    for a, b in ((44, 0.4), (0.4, 44)):
        m.box((0, 0, 0.15), (a, b, 0.2), "Enamel", FACE, bevel=0.05, wear=0)
    for radius in (4.6 * 2, 4.6 * 4):
        m.lathe([(radius - 0.25, 0.1), (radius - 0.25, 0.3), (radius + 0.25, 0.3), (radius + 0.25, 0.1)], "Enamel", FACE, 56, 0)
    return m


def hook():
    """Верига с кука. Нулата е на тавана: виси по отвеса, когато корпусът се наклони."""
    m = Model("SM_Ballast_Hook")
    for k in range(11):
        middle, turned = V((0, 0, -4 - 5.2 * k)), k % 2
        loop = [middle + V((math.sin(t) * 1.6 * (1 - turned), math.sin(t) * 1.6 * turned, math.cos(t) * 3.4)) for t in (2 * math.pi * i / 14 for i in range(14))]
        m.tube(loop, 0.45, "Steel", sides=8, closed=True, wear=0.4)
    m.tube([(0, 0, -59), (0, 0, -66), (0, 5, -72), (0, 0, -78), (0, -5, -73)], 1.1, "Red", sides=10, bend=4, wear=0.5)
    return m


def bridge():
    """Таванът на тамбура с отвор за стълбата и тъмната шахта над него. Самият мостик е загадка 8."""
    x0, x1, side = VESTIBULE
    half, (hx, hy), r = side - 60, BRIDGE, BRIDGE_HOLE
    top, well = Model("SM_Vestibule_Ceiling"), Model("SM_Bridge_Well")
    for a, b, c, d in ((x0, hx - r, -half, half), (hx + r, x1, -half, half), (hx - r, hx + r, -half, hy - r), (hx - r, hx + r, hy + r, half)):
        top.box(((a + b) / 2, (c + d) / 2, 240.5), (b - a, d - c, 1), "PaintUpper", bevel=0.05, wear=0)
        out_c, out_d = (c - 90 if c == -half else c), (d + 90 if d == half else d)
        top.box(((a + b) / 2, (out_c + out_d) / 2, 248), (b - a, out_d - out_c, 14), "DarkSteel", bevel=0.1, wear=0)
    y = half * 0.62
    for a, b in ((x0, x1),):
        top.box(((a + b) / 2, y, 238), (b - a, 1, 4), "PaintUpper", bevel=0.15)
        top.box(((a + b) / 2, y, 235.7), (b - a, 5, 0.8), "PaintUpper", bevel=0.15)
    a0, a1, b0, b1, high = BRIDGE_ROOM
    middle, tall = (255 + high) / 2, high - 255
    for x in (a0 - 3, a1 + 3):
        well.box((x, (b0 + b1) / 2, middle), (6, b1 - b0 + 12, tall), "DarkSteel", bevel=0.2, wear=0)
    for y in (b0 - 3, b1 + 3):
        well.box(((a0 + a1) / 2, y, middle), (a1 - a0, 6, tall), "DarkSteel", bevel=0.2, wear=0)
    well.box(((a0 + a1) / 2, (b0 + b1) / 2, high + 3), (a1 - a0 + 12, b1 - b0 + 12, 6), "DarkSteel", bevel=0.2, wear=0)
    for x in (hx - 18, hx + 18):
        well.tube([(x, hy - 50, 236), (x, hy - 50, 345)], 2, "Red", sides=12, wear=0.4)
    return [top, well]


# ------------------------------------------------------------------ Отвън

def hull():
    m = Model("SM_Outer_Hull")
    body = ALONG_X.at(0, HULL_AXIS, 0)
    r = HULL_RADIUS
    nose = [(r * math.cos(t), 3100 + 600 * math.sin(t)) for t in (math.pi / 2 * k / 12 for k in range(13))]
    stern = [(0, -4700), (90, -4690), (230, -4500), (400, -4230), (540, -4000)]
    m.lathe([*stern, *[(r, x) for x in range(-3800, 3101, 300)], *nose[1:]], "HullTile", body, 72, 0.1, smooth=60)
    # Надстройката над шахтите и кулата.
    m.box((-560, 0, DECK - 60), (2360, 640, 120), "HullTile", bevel=14, inset=20, wear=0.5)
    x0, x1, half, high = TOWER
    m.box(((x0 + x1) / 2, 0, (high + 560) / 2), (x1 - x0, 2 * half, high - 560), "HullTile", bevel=30, inset=20, wear=0.4)
    for x, y in SHAFTS:
        top = FLOOR.at(x, y, DECK)
        m.lathe([(118, -1), (118, 3), (108, 3), (108, 0.4)], "PaintStripe", top, 56, 0.6)
        m.lathe([(108, 0.4), (0, 0.4)], "Rubber", top, 56, 0)
    # Номерата се четат от камерата, която гледа към кърмата: тя вижда левия борд отдясно.
    for number, (x, y) in enumerate(SHAFTS):
        m.picture(104, 104, spot(f"num_{number + 1}"), "Missile", Frame((x + 186, y, DECK + 0.5), (0, -1, 0), (-1, 0, 0), (0, 0, 1)))
    for y in (-300, 300):
        for k in range(9):
            x = -1640 + 260 * k
            m.tube([(x, y, DECK), (x, y, DECK + 52)], 2.4, "PaintGrey", sides=8, wear=0.4)
        m.tube([(-1640, y, DECK + 52), (440, y, DECK + 52)], 2.0, "PaintGrey", sides=8, wear=0.4)
    return m


def lid():
    """Капакът на шахта за десния борд. Нулата е пантата, средата е на +Y."""
    m = Model("SM_Outer_Lid")
    at = FLOOR.at(0, LID, 0)
    m.lathe([(0, -9), (100, -9), (104, 1), (116, 1), (116, 14), (106, 22), (0, 26)], "PaintGrey", at, 56, 0.6)
    for k in range(6):
        a = math.pi * k / 3
        m.box((0, 58, 25), (9, 86, 6), "DarkSteel", at.at(spin=math.degrees(a)), bevel=1.0)
    for x in (-40, 40):
        m.box((x, 8, 8), (16, 34, 18), "Steel", bevel=1.5)
    return m


def missile():
    """Измислена и проста форма: цилиндър с кръгъл връх. Нулата е средата, върхът е нагоре."""
    m = Model("SM_Outer_Missile")
    length, r = MISSILE
    h = length / 2
    dome = [(r * math.cos(t), h - 130 + 130 * math.sin(t)) for t in (math.pi / 2 * k / 10 for k in range(11))]
    m.lathe([(0, -h), (r - 14, -h), (r - 4, -h + 16), (r, -h + 40)], "DarkSteel", FLOOR, 48, 0.4)
    m.lathe([(r, -h + 40), (r, -40)], "CableGrey", FLOOR, 48, 0.2)
    m.lathe([(r + 0.6, -40), (r + 0.6, -8)], "Red", FLOOR, 48, 0.2)
    m.lathe([(r, -8), *dome], "CableGrey", FLOOR, 48, 0.2, smooth=60)
    return m


def seabed():
    """Плато от тиня с камъни. Нулата е на равнището му."""
    m = Model("SM_Outer_Seabed")
    count = 120
    step = 2 * SEABED / count

    def height(x, y):
        p = V((x / 900, y / 900, 3.1))
        return 26 * noise.noise(p) + 9 * noise.noise(p * 4.3)

    P, N, U, F = [], [], [], []
    for i in range(count + 1):
        for k in range(count + 1):
            x, y = -SEABED + step * i, -SEABED + step * k
            P.append((x, y, height(x, y)))
            N.append(V((height(x - 40, y) - height(x + 40, y), height(x, y - 40) - height(x, y + 40), 80)).normalized())
            U.append((x / 300, y / 300))
    for i in range(count):
        for k in range(count):
            a = i * (count + 1) + k
            F.append([a, a + 1, a + count + 2, a + count + 1])
    m.add(P, N, F, U, "Seabed", 0.0)
    for k in range(260):
        spot = V((noise.random() * 2 - 1, noise.random() * 2 - 1, 0)) * 4200 + V((-900, 0, 0))
        r = 14 + 90 * noise.random() ** 5
        flat = 0.45 + 0.4 * noise.random()
        profile = [(r * math.cos(t) * (0.85 + 0.3 * noise.random()), r * flat * math.sin(t)) for t in (math.pi / 2 * i / 4 for i in range(4))] + [(0, r * flat)]
        m.lathe(profile, "Seabed", FLOOR.at(spot.x, spot.y, height(spot.x, spot.y) - 3, spin=360 * noise.random(), tilt=20 * noise.random() - 10), 9, 0, smooth=30, squash=0.6 + 0.4 * noise.random())
    return m


def build_ballast():
    noise.seed_set(7)
    return [*room(), console(), screen(), dial(), hook(), *bridge(), hull(), lid(), missile(), seabed()]
