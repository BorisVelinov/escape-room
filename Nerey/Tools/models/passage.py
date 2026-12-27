"""Стълбището, тамбурът, обходният проход и ракетният отсек. Стълбището и ракетният отсек са с прости форми. Мерките са от docs/LAYOUT.md.

Всичко е направо в координатите на нивото. Местната ос a на всяка стена е координатата ѝ в нивото (X или Y), b е височината,
а c сочи към помещението. Вратата в решетката и табелите са с местна нула.
"""
import math

from passage_layout import (DOORWAY, GRILLE, GRILLE_DOOR, HATCH, HATCH_RADIUS, LAYOUT, MISSILE, SHAFT, SHAFTS, SIDE, SIDE_X, STAIR, THICK, TOP, VESTIBULE, WELL, spot)
from cabin_layout import spot as cabin_spot
from cabinets import MISSILE_LOCKERS
from fittings import clips, extinguisher, hose, junction, louvers, rail, tray, valve
from story import hatch
from room import ALONG_X, DOOR_WALL_HOLE, ceiling, flange, handwheel, hull_side, rib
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
        door_face(m, face, a0 - at, a1 - at, thin=swing and face is local)


def door_face(m, face, a0, a1, thin=False, hole=DOOR_WALL_HOLE):
    """Боята и рамката около вратата от едната страна на преграда. Нулата по a е средата на вратата."""
    for low, high in ((a0, -61), (61, a1)):
        if high - low > 2:
            m.box(((low + high) / 2, 52, 0.2), (high - low, 104, 0.4), "PaintLower", face, bevel=0.05, wear=0)
            m.box(((low + high) / 2, 105.5, 0.25), (high - low, 3, 0.5), "PaintStripe", face, bevel=0.05, wear=0.3)
    m.plate(DOOR_FRAME, 1.5 if thin else 2.5, "PaintDoor", face, hole, bevel=0.4 if thin else 0.6, margin=1.2)
    if thin:
        return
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
    # Стълбата към мостика. Люкът ѝ е отделен модел (SM_Hatch).
    for x in (2672, 2708):
        end.tube([(x, -82, 0), (x, -82, 236)], 2, "Red", sides=12, wear=0.4)
    for k in range(9):
        end.tube([(2672, -82, 24 + k * 25), (2708, -82, 24 + k * 25)], 1.4, "Steel", sides=10, wear=0.4)
    return [hull_side("SM_Vestibule_Left", -1, x0, x1, half, 60), ceiling("SM_Vestibule_Ceiling", x0, x1, half - 60), floor("SM_Vestibule_Floor", x0, x1, half), side, end, *vestibule_services()]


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
        for x in range(int(x0) + 160, int(end) - (90 if y < 400 else 0), 460):
            flange(pipes, ALONG_X.at(y, z, x), r, mat)
    return [walls, floors, pipes, bypass_services()]


def bypass_services():
    """Кабелите, вентилите, кутиите и противопожарните неща в прохода. Само за гледане: играчът ходи между невидими стени."""
    m = Model("SM_Bypass_Services")
    y0, y1, top = SIDE
    x0, x1 = SIDE_X
    left = DOORWAY - 70
    near, far = port(y0), starboard(y1)     # левият и десният борд
    # Скарата с кабелите прекъсва при преградите: там кабелите минават през тръбни муфи.
    for a, b in ((x0 + 4, 1016), (1052, 2067), (2103, left - 6)):
        tray(m, a, b, y0 + 16, 190, 22, top, 7)
    # При завоя кабелите влизат в кутия и продължават през тавана.
    m.box((left - 12, y0 + 16, 204), (20, 26, 42), "PaintGrey", bevel=1)
    for x in (1019, 2070):
        for side in (-1, 1):
            at = x if side < 0 else x + THICK
            for k in range(7):
                m.lathe([(2.1, 0), (2.1, 2.5), (1.4, 3.2)], "Brass", Frame((at, y0 + 7.5 + 17 * k / 6, 191.4), (0, 1, 0), (0, 0, 1), (side, 0, 0)), 10, 0.5)
    # Тънки линии ниско по десния борд и перило над тях.
    for z, r, mat in ((34, 3.2, "Red"), (24, 2.2, "Copper"), (17, 1.6, "Galvanized")):
        m.tube([(x0, y1 - 6, z), (x1, y1 - 6, z)], r, mat, sides=16)
        for x in range(int(x0) + 120, int(x1), 380):
            m.box((x, y1 - 4, z), (3, 8, r * 2 + 1.6), "Steel", bevel=0.3, wear=0.6)
    for a, b in ((x0 + 60, 990), (1080, 2040), (2130, 2470)):
        rail(m, far, a, b, 98, 8)
    # Вентили по голямата зелена линия и по пожарната.
    for x in (2290, 1690, 1180, 520, -120):
        valve(m, (x, 487, 204), 6, "PipeGreen", (0, -0.55, -0.83))
    for x in (1880, 820, 120):
        m.tube([(x, y1 - 6, 34), (x, y1 - 6, 128), (x, y1 - 12, 140)], 2.6, "Red", sides=14, bend=6)
        valve(m, (x, y1 - 7, 34), 3.2, "Red", (0, -1, 0.15))
        m.lathe([(3.8, 0), (3.8, 4), (4.6, 4.4), (4.6, 7), (0, 7)], "Brass", Frame((x, y1 - 11, 138), (1, 0, 0), (0, 0.5, 0.86), (0, -0.86, 0.5)), 20, 0.7)
    for x in (1840, 60):
        hose(m, far.at(x, 142))
    for x in (2170, 960, -330):
        extinguisher(m, near.at(x, 88, 0.4))
    # Кутии с тръби нагоре към скарата.
    for k, x in enumerate((2380, 1960, 1520, 1230, 700, 240, -80)):
        wide = 26 + 8 * (k % 3)
        junction(m, near.at(x, 128, 0.2), wide, 34 + 6 * (k % 2), 9, 46)
        if k % 2:
            m.tube([(x + wide / 2 + 4, y0 + 2, 128), (x + wide / 2 + 40, y0 + 2, 128), (x + wide / 2 + 40, y0 + 2, 60), (x + wide / 2 + 40, y0 + 2, 0)], 1.1, "Galvanized", sides=10, bend=6, wear=0.2)
            clips(m, near, [(x + wide / 2 + 40, b) for b in (24, 92)], 1.1)
    # Въздуховодът на вентилацията с решетки надолу.
    for a, b in ((x0 + 10, 440), (1120, 2010)):
        m.box(((a + b) / 2, y0 + 48, top - 10), (b - a, 30, 16), "Galvanized", bevel=0.8, wear=0.4)
        for x in range(int(a) + 60, int(b), 120):
            m.box((x, y0 + 48, top - 10), (3, 32, 18), "Galvanized", bevel=0.4, wear=0.7)
        for x in range(int(a) + 120, int(b) - 40, 360):
            louvers(m, Frame((x, y0 + 48, top - 18.6), (1, 0, 0), (0, 1, 0), (0, 0, -1)), 46, 20)
    # Канавките покрай стените.
    for y in (y0 + 5, y1 - 5):
        m.box(((x0 + x1) / 2, y, 0.8), (x1 - x0, 9, 1.8), "DarkSteel", bevel=0.4)
    for x in (2230, 1400, 610, -240):
        m.box((x, (y0 + y1) / 2, 0.25), (52, 52, 0.7), "DarkSteel", bevel=0.2, wear=0.8)
        for k in range(9):
            m.box((x - 20 + k * 5, (y0 + y1) / 2, 0.7), (2, 42, 0.6), "Steel", bevel=0.15, wear=0.7)
    return m


def vestibule_services():
    """Ребрата, тръбите и нещата по стените на тамбура."""
    m = Model("SM_Vestibule_Services")
    x0, x1, half = VESTIBULE
    left = port(-half)
    for y, z, r, mat in ((-112, 222, 7, "PipeGreen"), (-126, 206, 4.5, "PipeBlue"), (94, 226, 5, "PipeBrown")):
        m.tube([(x0 - 1, y, z), (x1 + 1, y, z)], r, mat, sides=24)
        for x in (x0 + 70, x1 - 60):
            flange(m, ALONG_X.at(y, z, x), r, mat)
    valve(m, (x0 + 150, -112, 222), 7, "PipeGreen", (0, 0.45, -0.9))
    tray(m, x0 + 2, x1 - 4, 62, 222, 24, 239, 7)
    junction(m, left.at(x0 + 32, 132, 0.3), 34, 44, 11, 62)
    rail(m, starboard(half), x0 + 14, DOORWAY - 66, 98, 8)
    # Закачалка: на нея висят жилетките и маските (Poly Haven, слага ги build_vestibule).
    m.box((x0 + 128, -half + 1.4, 176), (76, 2.6, 7), "PaintDoor", bevel=0.4)
    for k in range(4):
        x = x0 + 101 + k * 18
        m.tube([(x, -half + 2, 178), (x, -half + 9, 175), (x, -half + 11, 179)], 0.7, "Steel", sides=8, bend=2, wear=0.6)
    # Пейка под закачалката.
    m.box((x0 + 128, -half + 19, 45), (84, 32, 3), "PaintGrey", bevel=0.8)
    for x in (x0 + 94, x0 + 162):
        m.box((x, -half + 19, 22), (4, 28, 44), "PaintGrey", bevel=0.5)
    return [m, rib("SM_Vestibule_Ribs", (x0 + 6, x0 + 58), half, 60)]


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
    # Подът е от четири части около отвора на люка към баласта.
    hx, hy = HATCH
    for a, b, c, d in ((x0, hx - WELL, -half, half), (hx + WELL, x1, -half, half), (hx - WELL, hx + WELL, -half, hy - WELL), (hx - WELL, hx + WELL, hy + WELL, half)):
        deck(floors, a, b, c, d)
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


def ballast_well():
    """Шахтата под люка с прости форми. Баластната палуба (загадка 7) още я няма, затова долу е тъмно и затворено."""
    m = Model("SM_Missile_Well")
    hx, hy = HATCH
    low, high = -300, -3
    middle, tall = (low + high) / 2, high - low
    for side in (-1, 1):
        m.box((hx + side * (WELL + 2), hy, middle), (4, 2 * WELL + 8, tall), "DarkSteel", bevel=0.2, wear=0)
        m.box((hx, hy + side * (WELL + 2), middle), (2 * WELL, 4, tall), "DarkSteel", bevel=0.2, wear=0)
    m.box((hx, hy, low - 3), (2 * WELL + 8, 2 * WELL + 8, 6), "DarkSteel", bevel=0.2, wear=0)
    # Стълбата е плитка, за да мине играчът покрай нея.
    for k in range(11):
        m.tube([(hx - 17, hy - WELL + 2.5, low + 24 + k * 25), (hx + 17, hy - WELL + 2.5, low + 24 + k * 25)], 1.2, "Steel", sides=10, wear=0.4)
    return m


def lockers():
    """Корпусът на шестте шкафа. Вратичките им са в cabinets.py."""
    m = Model("SM_Missile_Lockers")
    front, first, step, count = (MISSILE_LOCKERS[k] for k in ("front", "first", "step", "count"))
    back, y0, y1 = MISSILE[1] - 6, first - step / 2, first + step * (count - 0.5)
    depth = back - front
    x, y = (front + back) / 2 + 0.3, (y0 + y1) / 2
    m.box((back - 0.5, y, 95), (1, y1 - y0, 190), "PaintGrey", bevel=0.2, wear=0)
    for z, h in ((4, 8), (184, 12)):
        m.box((x, y, z), (depth, y1 - y0, h), "PaintGrey", bevel=0.4, wear=0.4)
    for k in range(count + 1):
        m.box((x, y0 + step * k, 95), (depth, 1.5, 178), "PaintGrey", bevel=0.2, wear=0.3)
    return m


def duty_bunk():
    """Дежурната койка: рамка с пружини, на които лежи навит дюшек. Едната пружина е изскочила (отделен предмет)."""
    m = Model("SM_Duty_Bunk")
    x0, x1, y0, y1 = -842, -652, -494, -424
    for x in (x0, x1):
        for y in (y0, y1):
            m.box((x, y, 27), (4, 4, 54), "PaintGrey", bevel=0.4)
        m.box((x, (y0 + y1) / 2, 40), (4, y1 - y0, 6), "PaintGrey", bevel=0.4)
    for y in (y0, y1):
        m.box(((x0 + x1) / 2, y, 40), (x1 - x0, 4, 6), "PaintGrey", bevel=0.4)
    for k in range(9):
        y = y0 + 7 + k * 7
        m.tube([(x0 + 2, y, 40), (x1 - 2, y, 40)], 0.5, "Galvanized", sides=6)
    for k in range(17):
        m.tube([(x0 + 14 + k * 10, y0 + 2, 40.6), (x0 + 14 + k * 10, y1 - 2, 40.6)], 0.4, "Galvanized", sides=6)
    m.lathe([(0, 0), (13, 0), (14, 1), (14, 57), (13, 58), (0, 58)], "Sheet", Frame((x0 + 22, y0 + 6, 55), (1, 0, 0), (0, 0, -1), (0, 1, 0)), 24, 0)
    return m


def crate():
    """Сандъкът с инструменти в другия край на отсека."""
    m = Model("SM_Missile_Crate")
    m.box((-1560, 462, 22), (90, 50, 44), "PaintLower", bevel=1)
    for x in (-1590, -1530):
        m.box((x, 462, 21), (5, 51, 42), "Steel", bevel=0.4)
    return m


def missile_items():
    """Предметите на загадка 6 с прости форми. Лицето е по +X, както при другите."""
    tag, strap, spring = Model("SM_Locker_Tag"), Model("SM_Strap"), Model("SM_Bunk_Spring")
    face = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
    tag.plate(rounded(8.6, 3.0, 0.5), 0.3, "Red", face, bevel=0.08, wear=0)
    tag.picture(8.0, 2.0, cabin_spot("locker_tag"), "Cabin", face.at(c=0.42))
    tag.tube([(0.2, 4.0, 0), (0.2, 6.2, 0)], 0.15, "Steel", sides=6)
    tag.tube([(0.2, 7.4 + 1.2 * math.cos(math.pi * k / 7), 1.2 * math.sin(math.pi * k / 7)) for k in range(14)], 0.28, "Steel", sides=10, closed=True)
    tag.tube([(0.2, 8.6, 0), (0.2, 12.4, 0)], 0.32, "Steel", sides=10)
    tag.box((0.2, 11.8, -0.8), (0.3, 0.8, 1.4), "Steel", bevel=0.06)
    # Навит на пръстен каиш с катарама.
    strap.tube([(7 * math.cos(math.pi * k / 20), 7 * math.sin(math.pi * k / 20), 0.9) for k in range(40)], 0.9, "Leather", sides=8, closed=True, wear=0)
    strap.tube([(6.8, 0, 0.9), (13, 3, 0.7), (19, 1, 0.7)], 0.7, "Leather", sides=8, bend=3, wear=0)
    strap.box((19, 1, 0.8), (3.4, 4, 0.9), "Steel", bevel=0.15)
    # Опъната пружина с кука на всеки край.
    turns, half = 13, 7.0
    coil = [(1.5 * math.cos(2 * math.pi * k / 12), -half + 2 * half * k / (12 * turns), 1.5 * math.sin(2 * math.pi * k / 12)) for k in range(12 * turns + 1)]
    spring.tube(coil, 0.28, "Steel", sides=6)
    for side in (-1, 1):
        spring.tube([(1.5, side * half, 0), (0, side * (half + 1), 0), (0, side * (half + 3), 0), (0, side * (half + 3.6), 1.4), (0, side * (half + 2.4), 2.2)], 0.28, "Steel", sides=6)
    note = Model("SM_Officer_Note")
    note.box((0, 0, 0.05), (12, 8, 0.1), "Paper", face, bevel=0.02, wear=0)
    note.picture(11, 2.75, cabin_spot("officer_note"), "Cabin", face.at(c=0.22))
    return [tag, strap, spring, note]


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
    """Пултът с двете ключалки, още без ток. Прости форми: загадка 6 още не е направена."""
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
    return m


# ------------------------------------------------------------------ Табелите

def plates():
    """По един модел за табела: гърбът е на нулата, лицето гледа по +X."""
    face = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
    result = []
    for name, (_, _, w, h) in LAYOUT.items():
        if name.startswith("shaft") or name == "danev":
            continue
        width = {"map": 70, "bow": 30, "stern": 30}.get(name, 48)
        height = width * h / w
        m = Model(f"SM_Sign_{name.title()}")
        m.box((0, 0, 0.3), (width, height, 0.6), "Steel", face, bevel=0.1, wear=0.4)
        m.picture(width - 0.3, height - 0.3, spot(name), "Passage", face.at(c=0.72))
        result.append(m)
    return result


def build_passage():
    return [*stairwell(), bulkhead_collar(), *vestibule(), *bypass(), *missile_room(), *grille(), console(), ballast_well(), hatch("SM_Missile_Hatch", HATCH_RADIUS), lockers(), duty_bunk(), crate(), *missile_items(), *plates()]
