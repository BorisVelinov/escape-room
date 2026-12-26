"""Стълбището, тамбурът, обходният проход и ракетният отсек с прости форми. Мерките са от docs/LAYOUT.md.

Всичко е направо в координатите на нивото. Местната ос a на всяка стена е координатата ѝ в нивото (X или Y), b е височината,
а c сочи към помещението. Вратата в решетката и табелите са с местна нула.
"""
import math

from passage_layout import (DOORWAY, GRILLE, GRILLE_DOOR, LAYOUT, MISSILE, SHAFT, SHAFTS, SIDE, SIDE_X, STAIR, THICK, TOP, VESTIBULE, spot)
from room import ALONG_X, DOOR_WALL_HOLE, ceiling, flange, handwheel, hull_side
from shapes import FLOOR, Frame, Model, rounded

DOOR_FRAME = rounded(122, 226, 27, (0, 102.2))


def forward(x):
    """Стена, която се гледа към носа."""
    return Frame((x, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0))


def aft(x):
    return Frame((x, 0, 0), (0, 1, 0), (0, 0, 1), (1, 0, 0))


def port(y):
    return Frame((0, y, 0), (1, 0, 0), (0, 0, 1), (0, 1, 0))


def starboard(y):
    return Frame((0, y, 0), (1, 0, 0), (0, 0, 1), (0, -1, 0))


def panel(m, frame, a0, a1, b0, b1, ribs=0, floor=None):
    """Стена с боята на подводницата. ribs: през колко сантиметра има ребро."""
    floor = b0 if floor is None else floor
    middle, width = (a0 + a1) / 2, a1 - a0
    for low, high, mat in ((b0, floor + 104, "PaintLower"), (floor + 104, floor + 107, "PaintStripe"), (floor + 107, b1, "PaintUpper")):
        low = max(low, b0)
        if high > low:
            m.box((middle, (low + high) / 2, -4), (width, high - low, 8), mat, frame, bevel=0.05, wear=0)
    if ribs:
        count = max(1, round(width / ribs))
        for k in range(count):
            a = a0 + width * (k + 0.5) / count
            m.box((a, (b0 + b1) / 2, 2.5), (1.2, b1 - b0, 5), "PaintUpper", frame, bevel=0.2)
            m.box((a, (b0 + b1) / 2, 5.4), (8, b1 - b0, 1.2), "PaintUpper", frame, bevel=0.2)


def door_wall(m, frame, a0, a1, top, at, thick=THICK, back=True, swing=False):
    """Преграда с отвор за херметична врата. Лицето е на c = 0, дебелината е навътре.

    swing: откъм лицето се отваря врата, затова рамката там е тънка и без болтове."""
    local = frame.at(a=at)
    m.plate(lambda s: [(a0 - at, -8), (a1 - at, -8), (a1 - at, top + 8), (a0 - at, top + 8)], thick, "PaintUpper", local.at(c=-thick), DOOR_WALL_HOLE, bevel=0.2, wear=0)
    faces = [local]
    if back:
        faces.append(Frame(local.point((0, 0, -thick)), local.a, local.b, -local.c))
    for face in faces:
        for low, high in ((a0 - at, -61), (61, a1 - at)):
            if high - low > 2:
                m.box(((low + high) / 2, 52, 0.2), (high - low, 104, 0.4), "PaintLower", face, bevel=0.05, wear=0)
                m.box(((low + high) / 2, 105.5, 0.25), (high - low, 3, 0.5), "PaintStripe", face, bevel=0.05, wear=0.3)
        thin = swing and face is local
        m.plate(DOOR_FRAME, 1.5 if thin else 2.5, "PaintDoor", face, DOOR_WALL_HOLE, bevel=0.4 if thin else 0.6, margin=1.2)
        if thin:
            continue
        for a in (-56, 56):
            for b in (30, 105, 180):
                m.bolt(face.at(a, b, 2.5), 1.2)


def deck(m, x0, x1, y0, y1, z=0.0, mat="Floor"):
    m.box(((x0 + x1) / 2, (y0 + y1) / 2, z - 9), (x1 - x0, y1 - y0, 12), "DarkSteel", bevel=0.1, wear=0)
    rows, columns = max(1, round((x1 - x0) / 100)), max(1, round((y1 - y0) / 100))
    long, wide = (x1 - x0) / rows, (y1 - y0) / columns
    for i in range(rows):
        for j in range(columns):
            m.box((x0 + long * (i + 0.5), y0 + wide * (j + 0.5), z - 1.5), (long - 0.7, wide - 0.7, 3), mat, bevel=0.35)


def roof(m, x0, x1, y0, y1, z, beams=200):
    m.box(((x0 + x1) / 2, (y0 + y1) / 2, z + 4), (x1 - x0, y1 - y0, 8), "PaintUpper", bevel=0.05, wear=0)
    count = max(1, round((x1 - x0) / beams))
    for k in range(count):
        x = x0 + (x1 - x0) * (k + 0.5) / count
        m.box((x, (y0 + y1) / 2, z - 3), (1.2, y1 - y0, 6), "PaintUpper", bevel=0.2)
        m.box((x, (y0 + y1) / 2, z - 6.4), (8, y1 - y0, 1.2), "PaintUpper", bevel=0.2)


# ------------------------------------------------------------------ Стълбището

def stairwell():
    x0, x1 = STAIR["x"]
    half, low = STAIR["half"], STAIR["low"]
    walls, floors, stair = Model("SM_Stair_Walls"), Model("SM_Stair_Floor"), Model("SM_Stair_Steps")
    for frame in (port(-half), starboard(half)):
        panel(walls, frame, x0, x1 + 8, low, -12, 210)
        panel(walls, frame, x0, x1 + 8, -12, 240, 210, floor=0)
    # Над вратата на електроотсека и под горната площадка.
    panel(walls, aft(300), -half, half, -54, 240, floor=0)
    panel(walls, forward(TOP + 14), -half, half, low, -14)
    roof(walls, x0, x1 + 8, -half, half, 240)
    deck(floors, x0, TOP + 14, -half, half, low)
    floors.box((287, 0, low - 1.6), (16, 104, 3), "DarkSteel", bevel=0.3)
    deck(floors, TOP, x1 + 8, -half, half)
    floors.box((TOP + 1, 0, -7), (2, 2 * half, 14), "PaintStripe", bevel=0.3)
    # Стъпалата са само за гледане: играчът ходи по невидима рампа.
    for k in range(STAIR["count"] - 1):
        stair.box((STAIR["first"] + STAIR["tread"] * (k + 0.5) + 1, 0, low + STAIR["rise"] * (k + 1) - 1.5), (STAIR["tread"] + 2, 104, 3), "Floor", bevel=0.3)
    foot = STAIR["first"] - STAIR["tread"]
    rise, run = -low, TOP - foot
    length = math.hypot(rise, run)
    cos, sin = run / length, rise / length
    for side in (-1, 1):
        along = Frame(((foot + TOP) / 2, side * 54, low / 2), (cos, 0, sin), (0, 1, 0), (-sin, 0, cos))
        stair.box((0, 0, -9), (length, 3, 24), "PaintLower", along, bevel=0.4)
        rail = [(foot + 14, side * 54, low + 6), (foot + 14, side * 54, low + 108), (TOP + 3, side * 54, 90), (TOP + 3, side * 96, 90)]
        stair.tube(rail, 2, "Red", sides=14, bend=10, wear=0.4)
        for k in range(1, 4):
            x, z = foot + run * k / 4, low + rise * k / 4
            stair.tube([(x, side * 54, z), (x, side * 54, z + 88)], 1.5, "Red", sides=10, wear=0.4)
        for y in (54, 94):
            stair.tube([(TOP + 3, side * y, 0), (TOP + 3, side * y, 90)], 1.5, "Red", sides=10, wear=0.4)
        stair.tube([(TOP + 3, side * 54, 46), (TOP + 3, side * 96, 46)], 1.2, "Red", sides=10, wear=0.4)
    return [walls, floors, stair]


def bulkhead_collar():
    """Удебелява преградата на готова врата до 30 см откъм далечната ѝ страна. Мястото е като на SM_Wall_Door."""
    m = Model("SM_Bulkhead_Collar")
    back = aft(736)
    m.plate(lambda s: [(-112, -8), (112, -8), (112, 250), (-112, 250)], 16, "PaintUpper", back.at(c=-16), DOOR_WALL_HOLE, bevel=0.2, wear=0)
    m.plate(DOOR_FRAME, 1.5, "PaintDoor", back, DOOR_WALL_HOLE, bevel=0.4, margin=1)
    return m


# ------------------------------------------------------------------ Тамбурът и проходът

def vestibule():
    from radio import floor
    x0, x1, half = VESTIBULE
    side, end = Model("SM_Vestibule_Right"), Model("SM_Vestibule_End")
    door_wall(side, starboard(half), x0, x1 + 4, 240, DOORWAY, 14)
    side.box(((x0 + x1) / 2, 120, 243), (x1 - x0, 62, 6), "PaintUpper", bevel=0.05, wear=0)
    door_wall(end, forward(x1), -164, 164, 240, 0, back=False)
    # Стълбата към мостика и затвореният ѝ люк.
    for x in (2672, 2708):
        end.tube([(x, -82, 0), (x, -82, 236)], 2, "Red", sides=12, wear=0.4)
    for k in range(9):
        end.tube([(2672, -82, 24 + k * 25), (2708, -82, 24 + k * 25)], 1.4, "Steel", sides=10, wear=0.4)
    hatch = Frame((2690, -46, 240), (1, 0, 0), (0, 1, 0), (0, 0, -1))
    end.lathe([(40, 0), (40, 3), (34, 4), (34, 6), (20, 8), (0, 8.5)], "PaintDoor", hatch, 40, 0.7)
    handwheel(end, hatch.at(c=11), 13)
    return [hull_side("SM_Vestibule_Left", -1, x0, x1, half, 60), ceiling("SM_Vestibule_Ceiling", x0, x1, half - 60), floor("SM_Vestibule_Floor", x0, x1, half), side, end]


def bypass():
    y0, y1, top = SIDE
    x0, x1 = SIDE_X
    left, right = DOORWAY - 70, DOORWAY + 70
    walls, floors, pipes = Model("SM_Bypass_Walls"), Model("SM_Bypass_Floor"), Model("SM_Bypass_Pipes")
    panel(walls, port(y0), x0, left, 0, top, 200)
    panel(walls, starboard(y1), x0, x1, 0, top, 200)
    panel(walls, forward(x1), 164, y1, 0, top)
    panel(walls, aft(left), 164, y0, 0, top)
    roof(walls, x0, x1, y0, y1, top)
    roof(walls, left, right, 150, y0, top)
    deck(floors, x0, x1, y0, y1)
    deck(floors, left, right, 150, y0)
    # Рамките на преградите между отсеците, през които минава проходът.
    for x in (1019, 2070):
        door_wall(walls, forward(x), y0, y1, top, (y0 + y1) / 2)
    for y, z, r, mat in ((487, 204, 6, "PipeGreen"), (488, 186, 4, "PipeBlue"), (372, 206, 5, "PipeBrown")):
        end = left if y < 400 else x1
        # Преди завоя тръбата влиза в тавана.
        path = [(x0, y, z), (end, y, z)] if y > 400 else [(x0, y, z), (end - 24, y, z), (end - 24, y, top + 6)]
        pipes.tube(path, r, mat, sides=20, bend=10)
        for x in range(int(x0) + 160, int(end), 460):
            flange(pipes, ALONG_X.at(y, z, x), r, mat)
    return [walls, floors, pipes]


# ------------------------------------------------------------------ Ракетният отсек

def missile_room():
    x0, x1, half = MISSILE
    walls, floors, shafts = Model("SM_Missile_Walls"), Model("SM_Missile_Floor"), Model("SM_Missile_Shafts")
    # Преградата към прохода: дебелината ѝ е към носа, от другата страна е проходът.
    door_wall(walls, forward(x1), -half, half, 240, (SIDE[0] + SIDE[1]) / 2, swing=True)
    door_wall(walls, aft(x0), -half, half, 240, 0, back=False)
    panel(walls, port(-half), x0, x1, 0, 240, 200)
    panel(walls, starboard(half), x0, x1, 0, 240, 200)
    roof(walls, x0, x1, -half, half, 240)
    deck(floors, x0, x1, -half, half)
    for number, (x, y) in enumerate(SHAFTS):
        base = FLOOR.at(x, y)
        shafts.lathe([(SHAFT, 0), (SHAFT, 104)], "PaintLower", base, 64, 0)
        shafts.lathe([(SHAFT, 104), (SHAFT, 107)], "PaintStripe", base, 64, 0.2)
        shafts.lathe([(SHAFT, 107), (SHAFT, 240)], "PaintUpper", base, 64, 0)
        for z in (0, 226):
            shafts.lathe([(SHAFT, z), (SHAFT + 8, z), (SHAFT + 8, z + 14), (SHAFT, z + 14)], "PaintDoor", base, 64, 0.7)
        for k in range(24):
            a = 2 * math.pi * k / 24
            shafts.bolt(FLOOR.at(x + math.cos(a) * (SHAFT + 4), y + math.sin(a) * (SHAFT + 4), 14), 1.3)
        # Капак за проверка, обърнат към десния борд.
        face = Frame((x, y + SHAFT - 5, 92), (1, 0, 0), (0, 0, 1), (0, 1, 0))
        shafts.plate(rounded(66, 100, 12), 9, "PaintDoor", face, bevel=0.8)
        handwheel(shafts, face.at(c=12), 14)
        for a in (-27, 27):
            for b in (-42, 0, 42):
                shafts.bolt(face.at(a, b, 9), 1.2)
        shafts.box((0, 82, 5), (30, 30, 3), "Steel", face, bevel=0.2)
        shafts.picture(29, 29, spot(f"shaft_{number + 1}"), "Passage", face.at(b=82, c=6.7))
    return [walls, floors, shafts]


def bars(m, points, z0, z1):
    for x, y in points:
        m.tube([(x, y, z0), (x, y, z1)], 0.9, "Steel", sides=8, wear=0.3)


def grille():
    """Решетката около ракетния пулт и вратата ѝ."""
    x0, x1, y = GRILLE
    wall = -MISSILE[2]
    m = Model("SM_Grille")
    for z in (3, 120, 234):
        for a, b in ((x0, GRILLE_DOOR[0]), (GRILLE_DOOR[1], x1)):
            m.box(((a + b) / 2, y, z), (b - a, 5, 5), "PaintDoor", bevel=0.4)
        for x in (x0, x1):
            m.box((x, (y + wall) / 2, z), (5, y - wall, 5), "PaintDoor", bevel=0.4)
    for x in (x0, GRILLE_DOOR[0] - 2.5, GRILLE_DOOR[1] + 2.5, x1):
        m.box((x, y, 118), (6, 6, 236), "PaintDoor", bevel=0.4)
    m.box((sum(GRILLE_DOOR) / 2, y, 222), (90, 5, 29), "PaintDoor", bevel=0.4)
    bars(m, [(x, y) for a, b in ((x0, GRILLE_DOOR[0]), (GRILLE_DOOR[1], x1)) for x in range(a + 10, b - 4, 10)], 0, 236)
    bars(m, [(x, k) for x in (x0, x1) for k in range(wall + 10, y - 4, 10)], 0, 236)

    leaf = Model("SM_Grille_Door")
    for a, b, size in ((44.5, 3, (5, 86, 5)), (44.5, 203, (5, 86, 5)), (44.5, 104, (5, 86, 5)), (4, 103, (5, 5, 205)), (85, 103, (5, 5, 205))):
        leaf.box((0, a, b), size, "PaintDoor", bevel=0.4)
    bars(leaf, [(0, k) for k in range(12, 82, 10)], 3, 203)
    leaf.box((0, 76, 104), (9, 18, 26), "PaintGrey", bevel=0.6)
    for side in (-1, 1):
        leaf.lathe([(2.4, 4.5), (2.4, 6), (0, 6.2)], "Brass", Frame((0, 76, 104), (0, 1, 0), (0, 0, 1), (side, 0, 0)), 16, 0.3)
    return [m, leaf]


def console():
    """Пултът с двете ключалки, още без ток, и люкът към баласта. Прости форми: загадка 6 още не е направена."""
    m = Model("SM_Missile_Console")
    m.box((-1000, -468, 40), (240, 60, 80), "PaintGrey", bevel=1)
    top = Frame((-1000, -462, 84), (-1, 0, 0), (0, -0.92, 0.39), (0, 0.39, 0.92))
    m.box((0, 0, 0), (240, 62, 8), "PaintGrey", top, bevel=1)
    m.box((-1000, -492, 135), (240, 14, 78), "PaintGrey", bevel=1)
    m.box((-1000, -484.6, 138), (76, 1.2, 46), "Rubber", bevel=0.3, wear=0)
    for a in (-95, 95):
        key = top.at(a=a, c=4)
        m.lathe([(7, 0), (7, 1.6), (6, 2), (0, 2)], "Red", key, 28, 0.5)
        m.lathe([(3, 2), (3, 3.4), (0, 3.5)], "Brass", key, 20, 0.3)
        m.box((0, 0, 3.6), (0.7, 3.4, 0.3), "Rubber", key, bevel=0.02, wear=0)
    for i in range(4):
        for j in range(3):
            m.lathe([(2, 0), (2, 2), (0, 2.1)], "Bakelite", top.at(-36 + i * 24, -14 + j * 14, 4), 16, 0.1)
    hatch = FLOOR.at(-1370, -400)
    m.lathe([(48, 0), (48, 4), (42, 5), (42, 7), (24, 9), (0, 9.5)], "PaintDoor", hatch, 40, 0.7)
    handwheel(m, hatch.at(c=12), 15)
    return m


# ------------------------------------------------------------------ Табелите

def plates():
    """По един модел за табела: гърбът е на нулата, лицето гледа по +X."""
    face = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
    result = []
    for name, (_, _, w, h) in LAYOUT.items():
        if name.startswith("shaft"):
            continue
        width = {"map": 70, "bow": 30, "stern": 30}.get(name, 48)
        height = width * h / w
        m = Model(f"SM_Sign_{name.title()}")
        m.box((0, 0, 0.3), (width, height, 0.6), "Steel", face, bevel=0.1, wear=0.4)
        m.picture(width - 0.3, height - 0.3, spot(name), "Passage", face.at(c=0.72))
        result.append(m)
    return result


def build_passage():
    return [*stairwell(), bulkhead_collar(), *vestibule(), *bypass(), *missile_room(), *grille(), console(), *plates()]
