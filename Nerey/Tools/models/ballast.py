"""Баластната палуба (загадка 7) и сцената отвън. Мерките са в ballast_layout.py, картинките в ballast_signs.py.

Стаята е направо в координатите на нивото. Пултът е в осите на BallastConsole.cpp, а корпусът и дъното в тези на OuterSea.cpp.
"""
import math
import random

from mathutils import noise

import ballast_layout
from ballast_layout import (BRIDGE, BRIDGE_HOLE, BRIDGE_ROOM, DECK, DESK, HULL_AXIS, HULL_RADIUS, LID, LOW, MISSILE, ROOM, SCREEN, SEABED, TOP, TOWER, WALL, WIDTH)
from fittings import CABLES, clips, dial, junction, louvers, pilot, tray, valve
from missile_layout import spot as missile_spot
from passage import aft, deck, forward, panel, port, roof, starboard
from passage_layout import HATCH, SHAFT, SHAFTS, VESTIBULE, WELL
from room import ALONG_X, flange, handwheel
from shapes import FLOOR, Frame, Model, V, rounded

FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
WET = ("PaintUpper", "PaintLower", "PaintStripe", "PaintGrey", "DarkSteel", "Floor", "Galvanized", "Steel", "PipeGreen", "PipeBrown", "PipeBlue", "Copper", "Brass", "Red")
MAT = random.Random(9)


def wet(m):
    """Всичко долу е мокро: същите бои и метали с капки и потеци."""
    m.materials = [f"Wet_{name}" if name in WET else name for name in m.materials]
    return m


def plaque(m, name, frame, width, thick=0.5, bolts=True):
    """Табелка от T_Ballast на винтчета."""
    if frame.a.cross(frame.b).dot(frame.c) > 0:
        frame = Frame(frame.o, -frame.a, frame.b, frame.c)
    w, h = ballast_layout.LAYOUT[name][2:]
    height = width * h / w
    m.box((0, 0, thick / 2), (width + 1, height + 1, thick), "Steel", frame, bevel=0.12, wear=0.4)
    m.picture(width, height, ballast_layout.spot(name), "Ballast", frame.at(c=thick + 0.12))
    if bolts and width > 14:
        for a in (-1, 1):
            for b in (-1, 1):
                m.bolt(frame.at(a * (width / 2 - 1.2), b * (height / 2 - 1.2), thick + 0.1), 0.42)


def gauge(m, frame, radius, name, needle):
    dial(m, frame.at(c=1.2), radius, ballast_layout.spot(name), "Ballast", needle)


# ------------------------------------------------------------------ Стаята

def room():
    x0, x1, half = ROOM
    hx, hy = HATCH
    walls, floors, shafts = (Model(f"SM_Ballast_{name}") for name in ("Walls", "Floor", "Shafts"))
    panel(walls, port(-half), x0, hx - WELL, LOW, TOP, 100)
    panel(walls, port(-half), hx + WELL, x1, LOW, TOP, 100)
    panel(walls, starboard(half), x0, x1, LOW, TOP, 100)
    panel(walls, aft(x0), -half, half, LOW, TOP, 130)
    panel(walls, forward(x1), -half, half, LOW, TOP, 130)
    # Люкът идва наполовина над левия борд: под него има ниша с шахтата на стълбата (SM_Missile_Well).
    for a, b, c, d in ((x0, hx - WELL, -half, half), (hx + WELL, x1, -half, half), (hx - WELL, hx + WELL, hy + WELL, half)):
        roof(walls, a, b, c, d, TOP, 90)
        deck(floors, a, b, -half, d, LOW)
    # Гумена пътека пред пулта.
    floors.box((x1 - 118, 0, LOW + 0.5), (84, 300, 1.0), "RubberMat", bevel=0.4, wear=0)
    for k in range(33):
        floors.box((x1 - 118, -141 + k * 8.8, LOW + 1.1), (78, 2.6, 0.5), "RubberMat", bevel=0.2, wear=0)
    for x, y in SHAFTS:
        base = FLOOR.at(x, y)
        for z0, z1, mat in ((LOW, LOW + 104, "PaintLower"), (LOW + 104, LOW + 107, "PaintStripe"), (LOW + 107, TOP, "PaintUpper")):
            shafts.lathe([(SHAFT, z0), (SHAFT, z1)], mat, base, 72, 0.1)
        for z, tall in ((LOW, 14), (LOW + 128, 11), (TOP - 16, 16)):
            shafts.lathe([(SHAFT, z), (SHAFT + 8, z), (SHAFT + 8, z + tall), (SHAFT, z + tall)], "PaintDoor", base, 72, 0.7)
            if z < TOP - 20:
                for k in range(28):
                    t = 2 * math.pi * (k + 0.5) / 28
                    shafts.bolt(FLOOR.at(x + math.cos(t) * (SHAFT + 4), y + math.sin(t) * (SHAFT + 4), z + tall), 1.3)
        for z in (LOW + 60, LOW + 176):
            shafts.lathe([(SHAFT, z - 0.9), (SHAFT + 0.7, z), (SHAFT, z + 0.9)], "Steel", base, 72, 0.5)
    return [wet(walls), wet(floors), wet(shafts)]


def puddles():
    """Тънък слой вода по пода: неравни локви и мокра ивица до левия борд."""
    m = Model("SM_Ballast_Puddles")
    for x, y, r in ((-1420, -330, 46), (-1010, -20, 70), (-1240, 20, 38), (-720, -346, 40), (-930, 330, 54), (-660, 60, 34), (-1540, 60, 66), (-1000, -348, 30)):
        outline = [(math.cos(t) * r * (0.75 + 0.35 * noise.noise(V((math.cos(t) * 1.3 + x, math.sin(t) * 1.3, y)))), math.sin(t) * r * 0.62 * (0.8 + 0.4 * noise.noise(V((math.sin(t) * 1.7, x, math.cos(t)))))) for t in (2 * math.pi * k / 40 for k in range(40))]
        points = [(0, 0, 0)] + [(a, b, 0) for a, b in outline]
        m.add(points, [(0, 0, 1)] * len(points), [[0, k + 1, (k + 1) % 40 + 1] for k in range(40)], [(p[0] / 100, p[1] / 100) for p in points], "Puddle_glass", 0.0, FLOOR.at(x, y, LOW + 0.45))
    return m


def pump(m, x, y, z, number):
    """Хоризонтална помпа: мотор с ребра, съединител и охлюв с две дебели тръби. Оста е по Y, моторът е към +Y."""
    axis = Frame((x, y, z), (0, 0, 1), (1, 0, 0), (0, 1, 0))
    m.box((x, y, LOW + 6), (74, 172, 12), "DarkSteel", bevel=0.8)
    for dy in (-66, -20, 34, 66):
        m.box((x, y + dy, (LOW + 12 + z - 16) / 2), (46, 10, z - 16 - LOW - 12), "DarkSteel", bevel=0.6)
        for side in (-1, 1):
            m.bolt(FLOOR.at(x + side * 30, y + dy, LOW + 12), 1.4)
    m.lathe([(0, 4), (22, 4), (24, 8), (24, 72), (21, 76), (0, 76)], "PipeGreen", axis, 44, 0.5)
    for k in range(18):
        t = 2 * math.pi * k / 18
        m.box((25.4, 0, 40), (4.4, 1.2, 58), "PipeGreen", axis.at(spin=math.degrees(t)), bevel=0.3, wear=0.5)
    m.lathe([(23, 76), (25, 77), (25, 88), (14, 91), (0, 91)], "DarkSteel", axis, 36, 0.5)
    m.lathe([(5, -14), (5, 4)], "Steel", axis, 20, 0.5)
    m.lathe([(12, -10), (12, -2)], "Red", axis, 28, 0.6)
    m.lathe([(0, -62), (17, -62), (20, -58), (32, -52), (34, -44), (34, -28), (32, -20), (18, -16), (0, -15)], "PipeBlue", axis, 44, 0.5, smooth=40)
    for k in range(12):
        t = 2 * math.pi * k / 12
        m.bolt(axis.at(math.cos(t) * 26, math.sin(t) * 26, -19), 1.2)
    # Нагнетателната тръба е нагоре към тавана, смукателната встрани към борда.
    m.tube([(x + 22, y - 36, z), (x + 22, y - 36, TOP - 8)], 10, "PipeBlue", sides=24, wear=0.3)
    for b in (z + 34, TOP - 40):
        flange(m, FLOOR.at(x + 22, y - 36, b), 10, "PipeBlue")
    m.tube([(x, y - 62, z), (x, y - 92, z), (x, y - 92, LOW + 2)], 12, "PipeBlue", sides=24, bend=18, wear=0.3)
    junction(m, Frame((x, y + 40, z + 24), (0, 1, 0), (-1, 0, 0), (0, 0, 1)), 24, 26, 10, 20)
    plaque(m, f"motor_{number}", Frame((x + 26.6, y + 40, z - 2), (0, 1, 0), (0, 0, 1), (1, 0, 0)), 34)


def machines():
    """Двете помпи до преградата към кърмата и колекторът с вентили. Играчът ги заобикаля."""
    m = Model("SM_Ballast_Machines")
    x0, x1, half = ROOM
    pump(m, x0 + 62, 218, LOW + 52, 1)
    pump(m, x0 + 62, -80, LOW + 52, 2)
    # Колектор по десния борд: дебела тръба ниско и четири отклонения нагоре с големи вентили.
    m.tube([(x0, half - 27, LOW + 34), (x1, half - 27, LOW + 34)], 21, "PipeBlue", sides=36, wear=0.3)
    for x in (-1420, -1000, -620):
        flange(m, ALONG_X.at(half - 27, LOW + 34, x), 21, "PipeBlue")
    for x in range(-1560, -480, 210):
        m.box((x, half - 27, LOW + 7), (14, 40, 14), "DarkSteel", bevel=0.6)
    for k, (x, name) in enumerate(((-1290, "tank_stern"), (-1090, "tank_starboard"), (-890, "tank_port"), (-690, "tank_bow"))):
        m.tube([(x, half - 27, LOW + 50), (x, half - 27, TOP - 4)], 9.5, "PipeBlue", sides=24, wear=0.3)
        for b in (LOW + 74, LOW + 126, TOP - 52):
            flange(m, FLOOR.at(x, half - 27, b), 9.5, "PipeBlue")
        body = FLOOR.at(x, half - 27, LOW + 100)
        m.lathe([(9.5, -17), (15, -13), (17, -5), (17, 5), (15, 13), (9.5, 17)], "PipeGreen", body, 28, 0.6, smooth=60)
        out = Frame((x, half - 27, LOW + 100), (-1, 0, 0), (0, 0, 1), (0, -1, 0))
        m.lathe([(10, 12), (10, 21), (4, 23), (3.4, 32), (0, 32)], "PipeGreen", out, 22, 0.6)
        handwheel(m, out.at(c=32), 19)
        gauge(m, starboard(half).at(x + 42, LOW + 152), 8, ("level", "pressure")[k % 2], -80 + 45 * k)
        plaque(m, name, starboard(half).at(x + 42, LOW + 132, 0.2), 38)
    return wet(m)


def pipes():
    """Тръбите под тавана и по стените, скарите с кабели, уредите и табелите. Само за гледане."""
    m = Model("SM_Ballast_Pipes")
    x0, x1, half = ROOM
    left, right, back, front = port(-half), starboard(half), aft(x0), forward(x1)
    # Две големи линии под тавана покрай шахтите и по-тънки по борда.
    for y, z, r, mat, joints in ((-half + 13, TOP - 20, 9, "PipeBlue", (-1250, -900, -640)), (-half + 9, TOP - 42, 5, "PipeGreen", (-1180, -760)), (-half + 7, LOW + 30, 4, "Red", (-1120, -700)),
                                 (half - 60, TOP - 24, 15, "PipeGreen", (-1380, -980, -620)), (half - 88, TOP - 16, 8, "PipeBrown", (-1240, -820)), (18, TOP - 13, 6, "PipeBrown", (-1000,)), (-20, TOP - 12, 4, "Copper", ())):
        m.tube([(x0, y, z), (x1, y, z)], r, mat, sides=24, wear=0.3)
        for x in joints:
            flange(m, ALONG_X.at(y, z, x), r, mat)
    valve(m, (-1100, -half + 13, TOP - 20), 9, "PipeBlue", (0, 0.8, -0.6))
    valve(m, (-840, -half + 9, TOP - 42), 5, "PipeGreen", (0, 1, -0.2))
    valve(m, (-960, -half + 7, LOW + 30), 4, "Red", (0, 1, 0.25))
    for x in (-1540, -1180, -1010, -850, -560):
        clips(m, left, ((x, TOP - 42), (x, LOW + 30)), 3)
    tray(m, x0 + 4, x1 - 26, -44, TOP - 16, 22, TOP - 1, 7)
    tray(m, x0 + 4, x1 - 26, 58, TOP - 15, 18, TOP - 1, 5)
    # Кабелите слизат към пулта.
    for k in range(6):
        m.tube([(x1 - 40, -52 + k * 3.4, TOP - 14), (x1 - 14, -52 + k * 3.4, TOP - 14), (x1 - 14, -52 + k * 3.4, TOP - 24)], 1.1, CABLES[k], sides=9, bend=6, wear=0)
    # Около всяка шахта: дренажна линия и сноп кабели.
    for x, y in SHAFTS:
        out = 1 if y > 0 else -1
        middle = math.atan2(out * 0.9, 1 if x > -1000 else -1)
        for k in range(5):
            a = middle + (k - 2) * 0.034
            m.tube([(x + math.cos(a) * (SHAFT + 9.6), y + math.sin(a) * (SHAFT + 9.6), LOW + 16), (x + math.cos(a) * (SHAFT + 9.6), y + math.sin(a) * (SHAFT + 9.6), TOP - 16)], 1.4, CABLES[k], sides=9, wear=0)
        a = middle + 0.25
        px, py = x + math.cos(a) * (SHAFT + 11), y + math.sin(a) * (SHAFT + 11)
        m.tube([(px, py, LOW), (px, py, TOP - 16)], 3.2, "Galvanized", sides=14, wear=0.4)
    # Левият борд: уреди, кутии, табели.
    for x, name, needle in ((-1220, "pressure", 20), (-1196, "level", -50), (-930, "flow", 70), (-906, "pressure", -20)):
        gauge(m, left.at(x, LOW + 150), 8.5, name, needle)
        m.tube([(x, LOW + 140, 1.2), (x, LOW + 112, 1.2), (x + 6, LOW + 60, 1.2), (x + 6, LOW + 34, 1.2)], 0.7, "Copper", left, 9, bend=6, wear=0.3)
    plaque(m, "air", left.at(-1208, LOW + 128, 0.2), 40)
    plaque(m, "sea", left.at(-918, LOW + 128, 0.2), 40)
    plaque(m, "slippery", left.at(-1300, LOW + 150, 0.2), 24)
    plaque(m, "valve_warn", left.at(-1064, LOW + 150, 0.2), 24)
    junction(m, left.at(-780, LOW + 140, 0.2), 32, 44, 10, 46)
    junction(m, left.at(-600, LOW + 140, 0.2), 26, 34, 9, 50)
    junction(m, back.at(-300, LOW + 140, 0.2), 34, 46, 11, 50)
    junction(m, front.at(-262, LOW + 142, 0.2), 32, 44, 10, 50)
    plaque(m, "drain", back.at(60, LOW + 30, 0.2), 34)
    for y in (232, 262):
        gauge(m, front.at(y, LOW + 156), 9, "pressure" if y < 250 else "level", 40 - y % 60)
    plaque(m, "slippery", front.at(302, LOW + 152, 0.2), 24)
    # Решетки на канала в средата и отводнителният канал.
    for x in range(int(x0) + 60, int(x1) - 170, 86):
        m.box((x, 0, LOW + 0.5), (70, 40, 0.8), "DarkSteel", bevel=0.2, wear=0.8)
        for k in range(12):
            m.box((x - 31 + k * 5.6, 0, LOW + 1.0), (2, 34, 0.7), "Steel", bevel=0.15, wear=0.7)
    return wet(m)


# ------------------------------------------------------------------ Пултът

def console():
    """Стоманен пулт в стила на ракетния: плот, шкаф с екрана, схемата на шахтите, уредът за наклона, процепите на лостовете."""
    m = Model("SM_Ballast_Console")
    half = WIDTH / 2
    front, sheet, top = FACE.at(c=66), FACE.at(c=WALL), Frame((0, 0, DESK), (0, -1, 0), (-1, 0, 0), (0, 0, 1))
    m.box((33, 0, 40), (64, WIDTH - 4, 80), "PaintGrey", bevel=1.4)
    m.box((34, 0, 4), (62, WIDTH - 8, 9), "DarkSteel", bevel=0.4)
    m.box((34, 0, DESK - 2.4), (68, WIDTH + 2, 2.6), "Steel", bevel=0.6, wear=0.8)
    m.box((34, 0, DESK - 0.7), (64, WIDTH - 4, 1.2), "Rubber", bevel=0.3, wear=0)
    for k in range(5):
        cell = front.at((k - 2) * 64, 32, -1)
        m.plate(rounded(60, 44, 2), 1.6, "PaintGrey", cell, bevel=0.5)
        if k in (1, 3):
            louvers(m, cell.at(c=1.8), 44, 28)
        else:
            m.tube([(22, 12, 1.6), (22, 12, 5), (22, -2, 5), (22, -2, 1.6)], 0.7, "Steel", cell, 10, bend=1.6, wear=0.4)
        for a in (-27, 27):
            for b in (-19, 19):
                m.bolt(cell.at(a, b, 1.6), 0.8)
    # Перило по ръба на плота: да има за какво да се хване човек.
    m.tube([(66, half - 6, 60), (76, half - 6, 60), (76, -half + 6, 60), (66, -half + 6, 60)], 1.7, "Steel", sides=14, bend=6, wear=0.5)

    m.box((WALL / 2 - 0.6, 0, 153), (WALL - 1.2, WIDTH - 2, 138), "PaintGrey", bevel=1.4)
    for a in (-half + 5, -74, 74, half - 5):
        for b in (92, 122, 153, 184, 215):
            m.bolt(sheet.at(a, b, -1.1), 0.9)
    # Екранът: дебела рамка с козирка, под нея вентилация.
    w, h, z = SCREEN
    frame = sheet.at(0, z, -1.2)
    m.plate(rounded(w + 15, h + 13, 6), 7.4, "DarkSteel", frame, rounded(w - 1, h - 1, 2.5), bevel=1.0, margin=1.2)
    m.box((0, 0, 1.2), (w + 1, h + 1, 2), "Rubber", frame, bevel=0.1, wear=0)
    for a in (-w / 2 - 4.4, 0, w / 2 + 4.4):
        for b in (-h / 2 - 3.6, h / 2 + 3.6):
            m.bolt(frame.at(a, b, 7.4), 0.8)
    m.box((WALL + 9, 0, z + h / 2 + 5.4), (20, w + 14, 1.2), "DarkSteel", bevel=0.4)
    # Лентата със състоянието над екрана.
    m.plate(rounded(135, 21, 2), 2.0, "DarkSteel", sheet.at(0, 212.5, -1.2), rounded(128.4, 17.2, 1), bevel=0.5, margin=0.8)
    plaque(m, "rule", sheet.at(0, 113.5, -1.1), 116, 0.6)
    plaque(m, "outside", sheet.at(0, 101.5, -1.1), 34, 0.4)

    # Схемата на шахтите: бутоните и лампичките са отделни части.
    m.plate(rounded(54, 60, 3), 1.4, "DarkSteel", sheet.at(-112, 160, -1.2), bevel=0.5)
    m.picture(46, 52, ballast_layout.spot("map"), "Ballast", sheet.at(-112, 160, 0.4))
    plaque(m, "choose", sheet.at(-112, 196.5, -1.1), 46, 0.5)
    for a in (-1, 1):
        for b in (-1, 1):
            m.lathe([(5.9, 0.3), (5.9, 1.5), (5.2, 1.9), (4.9, 1.9)], "Steel", sheet.at(-112 + 13 * a, 160 + 14 * b), 36, 0.3)
            m.lathe([(2.0, 0.3), (2.0, 0.9), (1.5, 1.2)], "Chrome", sheet.at(-112 + 13 * a, 160 + 14 * b + 7.4), 20, 0)
    plaque(m, "tilt", sheet.at(112, 196.5, -1.1), 46, 0.5)
    m.plate(rounded(66, 13, 1.5), 1.6, "DarkSteel", sheet.at(112, 127, -1.2), rounded(62.4, 9.2, 1), bevel=0.4, margin=0.6)

    # Лостовете: процепи с гумени ръкави, скоба и табела на предния ръб.
    def slot(y, along, name, mat):
        place = top.at(-y, -44)
        m.plate(rounded(*(16, 44) if along else (44, 16), 3), 1.0, mat, place, bevel=0.4)
        m.plate(rounded(*(5.4, 34) if along else (34, 5.4), 2.4), 1.8, "Rubber", place, bevel=0.5, wear=0)
        for a in (-1, 1):
            for b in (-1, 1):
                m.bolt(place.at(a * (6 if along else 20), b * (20 if along else 6), 1.0), 0.6)
        plaque(m, name, front.at(-y, DESK - 7.6, 2.2), 34 if name == "release" else 46, 0.5)
    slot(112, True, "release", "Red")
    slot(-84, True, "pump_x", "PaintDoor")
    slot(-138, False, "pump_y", "PaintDoor")
    m.plate(rounded(15, 15, 2), 1.0, "Steel", top.at(0, -40), bevel=0.4)
    plaque(m, "camera", top.at(0, -54), 24, 0.4)
    # Два реда малки уреди без функция, само лампички и ключове по плота.
    for k in range(5):
        pilot(m, top.at(-52 + k * 6, -32), ("Red", "Brass", "PipeGreen", "Brass", "Red")[k], 1.0)
        pilot(m, top.at(30 + k * 6, -32), ("PipeGreen", "Brass", "Red", "Brass", "PipeGreen")[k], 1.0)
    return m


def console_parts():
    """Лостът „ОСВОБОДИ“, лостът на помпата и бутонът. Дръжката е по Y на 23 см от оста, както я хваща ръката."""
    parts = []
    for name, mat, guard in (("Release", "Red", True), ("Pump", "Bakelite", False)):
        m = Model(f"SM_Ballast_{name}")
        for y in (-7.4, 7.4):
            m.box((0, y, 11), (3.4, 1.2, 25), "Steel", bevel=0.4, wear=0.9)
            m.lathe([(2.7, -0.9), (2.7, 0.9), (0, 1)], "Steel", Frame((0, y, 23), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 24, 0.8)
        m.box((0, 0, 1), (4, 15, 3), "DarkSteel", bevel=0.6)
        grip = Frame((0, -6.8, 23), (1, 0, 0), (0, 0, 1), (0, 1, 0))
        m.lathe([(1.7 - (0.1 if k % 2 else 0), 13.6 * k / 26) for k in range(27)], mat, grip, 28, 0.2, smooth=20)
        if guard:
            m.box((0, 0, 13), (1.0, 14, 5), "Red", bevel=0.4, wear=0.7)
        parts.append(m)
    button = Model("SM_Ballast_Button")
    button.lathe([(4.6, -1.4), (4.6, 0.9), (4.0, 1.5), (0, 1.6)], "Bakelite", FACE, 36, 0)
    parts.append(button)
    flat = Model("SM_Ballast_Camera_Button")
    flat.box((0, 0, 0), (9, 9, 3), "Bakelite", bevel=0.9, wear=0)
    flat.lathe([(2.6, 1.4), (2.6, 1.9), (1.9, 1.9), (1.9, 1.6)], "Chrome", FLOOR, 28, 0)
    parts.append(flat)
    return parts


def screen():
    """Картината от камерите. Лицето е по +X, нулата е средата."""
    m = Model("SM_Camera_Screen")
    m.picture(SCREEN[0], SCREEN[1], (0, 0, 1, 1), "CameraFeed", FACE)
    return m


def tilt_dial():
    """Уредът за наклона. Точката е отделна част и се движи пред лицето му."""
    m = Model("SM_Ballast_Dial")
    m.lathe([(26.5, -2), (26.5, 3.4), (25.4, 4.6), (23.4, 4.8), (22.6, 4.2), (22.4, 0.2)], "DarkSteel", FACE, 72, 0.6)
    dial(m, FACE.at(c=-0.2), 22.6, ballast_layout.spot("dial"), "Ballast", None)
    for k in range(8):
        t = 2 * math.pi * (k + 0.5) / 8
        m.bolt(FACE.at(math.cos(t) * 24.6, math.sin(t) * 24.6, 4.6), 0.7)
    return m


def shaft_fill():
    """Боята на ракетата зад прозорчето на шахтата. Без нея вътре е празно и тъмно. Нулата е в средата на стъклото, лицето е по +X."""
    m = Model("SM_Shaft_Fill")
    m.lathe([(12.4, 0.15), (0, 0.15)], "CableGrey", FACE, 40, 0)
    m.box((0, -2, 0.25), (24.4, 5, 0.1), "Red", FACE, bevel=0.02, wear=0)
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
    m.lathe([*stern, *[(r, x) for x in range(-3800, 3101, 300)], *nose[1:]], "HullTile", body, 96, 0.1, smooth=60)
    # Надстройката над шахтите: скосени бордове, шевове на секциите, отводнителни отвори.
    x0, x1 = -1740, 620
    slope = [(-352, 520), (-330, DECK - 22), (-306, DECK - 4), (-286, DECK), (286, DECK), (306, DECK - 4), (330, DECK - 22), (352, 520)]
    sections = 8
    for s in range(sections):
        a, b = x0 + (x1 - x0) * s / sections + 1.2, x0 + (x1 - x0) * (s + 1) / sections - 1.2
        for (y0, z0), (y1, z1) in zip(slope, slope[1:]):
            n = V((0, z0 - z1, y1 - y0)).normalized()
            long = math.hypot(y1 - y0, z1 - z0)
            count = max(1, round(long / 90))
            for k in range(count):
                p, q = k / count, (k + 1) / count
                P = [(a, y0 + (y1 - y0) * p, z0 + (z1 - z0) * p), (b, y0 + (y1 - y0) * p, z0 + (z1 - z0) * p), (b, y0 + (y1 - y0) * q, z0 + (z1 - z0) * q), (a, y0 + (y1 - y0) * q, z0 + (z1 - z0) * q)]
                walk = (y0 if abs(y1 - y0) > 60 else 0) + long * p
                m.add(P, [n] * 4, [[0, 1, 2, 3]], [(a / 100, walk / 100), (b / 100, walk / 100), (b / 100, (walk + long / count) / 100), (a / 100, (walk + long / count) / 100)], "HullTile", 0.0)
        m.box((b + 1.2, 0, DECK - 4), (2.4, 570, 4), "Rubber", bevel=0.1, wear=0)
        for k in range(5):
            x = a + 30 + (b - a - 60) * k / 4
            for side in (-1, 1):
                m.box((x, side * 343, 562), (34, 8, 15), "Rubber", bevel=2, wear=0)
    # Кулата със заоблен нос, рулове и мачти.
    x0, x1, half, high = TOWER
    ring = [(x1 - 90 + 90 * math.cos(t), half * math.sin(t)) for t in (math.pi * (k / 14 - 0.5) for k in range(15))] + [(x0 + 60, half * 0.86), (x0, half * 0.18), (x0, -half * 0.18), (x0 + 60, -half * 0.86)]
    P, N, U, F, walk = [], [], [], [], 0
    for k in range(len(ring) + 1):
        a, b, c = V(ring[k % len(ring)]), V(ring[(k + 1) % len(ring)]), V(ring[k % len(ring) - 1])
        n = V(((b - c).y, -(b - c).x)).normalized()
        walk += (a - c).length if k else 0
        for z in (560, high):
            P.append((a.x, a.y, z)); N.append((n.x, n.y, 0)); U.append((walk / 100, z / 100))
    F = [[2 * k, 2 * k + 2, 2 * k + 3, 2 * k + 1] for k in range(len(ring))]
    m.add(P, N, F, U, "HullTile", 0.0)
    cap = [(p[0], p[1], high) for p in ring]
    m.add(cap, [(0, 0, 1)] * len(cap), [list(range(len(cap)))], [(p[0] / 100, p[1] / 100) for p in cap], "HullTile", 0.0)
    for side in (-1, 1):
        m.box((2520, side * 260, 820), (190, 300, 16), "HullTile", bevel=7)
    for x, tall, radius in ((2640, 210, 12), (2560, 150, 17), (2470, 260, 7)):
        m.lathe([(radius, high), (radius, high + tall), (radius * 1.3, high + tall + 4), (radius * 1.3, high + tall + 26), (0, high + tall + 34)], "DarkSteel", FLOOR.at(x, 0), 24, 0.4)

    # Гнездата на шахтите: дебел пръстен с болтове, тъмен отвор и номер, който се чете от камерата към кърмата.
    for number, (x, y) in enumerate(SHAFTS):
        top = FLOOR.at(x, y, DECK)
        m.lathe([(127, -1), (127, 4), (121, 7), (110, 7), (108, 0.4)], "PaintGrey", top, 72, 0.7)
        m.lathe([(119.5, 7.1), (112, 7.1)], "PaintStripe", top, 72, 0.6)
        m.lathe([(108, 0.4), (0, 0.4)], "Rubber", top, 56, 0)
        for k in range(24):
            t = 2 * math.pi * (k + 0.5) / 24
            m.bolt(top.at(math.cos(t) * 124, math.sin(t) * 124, 5.4), 1.7)
        m.picture(104, 104, missile_spot(f"num_{number + 1}"), "Missile", Frame((x + 192, y, DECK + 0.6), (0, -1, 0), (-1, 0, 0), (0, 0, 1)))
    # Парапет от въже, кнехтове и редки кичури водорасли.
    for y in (-280, 280):
        posts = [-1700 + 250 * k for k in range(10)]
        for x in posts:
            m.lathe([(5, 0), (5, 1.6), (2.2, 3), (2.0, 60), (2.6, 62), (0, 64)], "PaintGrey", FLOOR.at(x, y, DECK), 14, 0.5)
        for x, z in zip(posts, posts[1:]):
            m.tube([(x + (z - x) * k / 8, y, DECK + 59 - 9 * 4 * (k / 8) * (1 - k / 8)) for k in range(9)], 1.9, "Steel", sides=8, wear=0.2)
    for x in (-420, 180):
        for y in (-215, 215):
            for dx in (-16, 16):
                m.lathe([(9, 0), (8, 3), (7, 5), (7, 20), (10, 22), (10, 26), (0, 28)], "DarkSteel", FLOOR.at(x + dx, y, DECK), 20, 0.6)
    for _ in range(260):
        x, side = MAT.uniform(-1700, 600), MAT.choice((-1, 1))
        y, z = side * MAT.uniform(286, 334), DECK
        z -= max(0, (abs(y) - 300) * 0.7)
        for _ in range(MAT.randint(3, 7)):
            bend, long = V((MAT.uniform(-1, 1), side * MAT.uniform(0, 0.8), 0)), MAT.uniform(14, 46)
            foot = V((x + MAT.uniform(-7, 7), y + MAT.uniform(-3, 3), z))
            P = [foot + V((-1.6, 0, 0)), foot + V((1.6, 0, 0)), foot + bend * long * 0.35 + V((1.3, 0, long * 0.7)), foot + bend * long * 0.35 + V((-1.3, 0, long * 0.7)), foot + bend * long * 0.9 + V((0, 0, long))]
            for way in (1, -1):
                m.add(P, [(0, way, 0.2)] * 5, [[0, 1, 2, 3], [3, 2, 4]], [(0, 0), (0.02, 0), (0.02, 0.1), (0, 0.1), (0.01, 0.2)], "Algae", 0.0)
    return m


def lid():
    """Капакът на шахта за десния борд. Нулата е пантата, средата е на +Y. Дебел е почти половин метър."""
    m = Model("SM_Outer_Lid")
    at = FLOOR.at(0, LID, 0)
    m.lathe([(0, -20), (84, -20), (90, -17), (96, -6), (102, 4), (106, 8)], "PaintGrey", at, 72, 0.6)
    m.lathe([(97, -5), (99.5, -3), (99.5, 0), (101, 2)], "Rubber", at, 72, 0)
    m.lathe([(106, 8), (109, 10), (109, 20), (104, 24), (60, 29), (0, 31)], "HullTile", at, 72, 0.6, smooth=30)
    for k in range(16):
        lug = at.at(spin=360 * (k + 0.5) / 16)
        m.box((104, 0, 14), (14, 12, 11), "Steel", lug, bevel=1.2)
    for k in range(8):
        # Отдолу ребрата се виждат, когато капакът е отворен.
        m.box((44, 0, -23), (74, 6, 8), "PaintGrey", at.at(spin=45 * k), bevel=1.0)
    m.lathe([(0, -30), (13, -30), (15, -26), (15, -20)], "DarkSteel", at, 28, 0.5)
    for x in (-44, 44):
        m.box((x, 10, 11), (20, 40, 20), "Steel", bevel=2.5)
        m.tube([(x - 14, 0, 8), (x + 14, 0, 8)], 6, "DarkSteel", sides=18, wear=0.5)
    return m


def missile():
    """Измислена и проста форма: цилиндър с кръгъл връх, шевове и ленти. Нулата е средата, върхът е нагоре."""
    m = Model("SM_Outer_Missile")
    length, r = MISSILE
    h = length / 2
    dome = [(r * math.cos(t), h - 130 + 130 * math.sin(t)) for t in (math.pi / 2 * k / 14 for k in range(15))]
    m.lathe([(0, -h + 26), (30, -h + 24), (44, -h), (52, -h), (56, -h + 20), (r - 10, -h + 22), (r - 4, -h + 26), (r, -h + 46)], "DarkSteel", FLOOR, 64, 0.5)
    joints = (-h + 46, -150, -40, 60, h - 130)
    for a, b in zip(joints, joints[1:]):
        m.lathe([(r - 1.2, a), (r, a + 1.4), (r, b - 1.4), (r - 1.2, b)], "CableGrey", FLOOR, 64, 0.2)
    m.lathe(dome, "CableGrey", FLOOR, 64, 0.2, smooth=60)
    for z0, z1, mat in ((-34, -6, "Red"), (h - 158, h - 146, "PaintStripe"), (-196, -186, "Rubber")):
        m.lathe([(r + 0.5, z0), (r + 0.5, z1)], mat, FLOOR, 64, 0.2)
    for k in range(20):
        t = 2 * math.pi * k / 20
        for z in (-146, 64):
            m.bolt(Frame((math.cos(t) * r, math.sin(t) * r, z), (-math.sin(t), math.cos(t), 0), (0, 0, 1), (math.cos(t), math.sin(t), 0)), 1.6)
    for k in range(3):
        # Капаци за обслужване
        t = 2 * math.pi * k / 3 + 0.4
        m.plate(rounded(34, 48, 6), 1.4, "PaintGrey", Frame((math.cos(t) * (r - 1.2), math.sin(t) * (r - 1.2), 8), (-math.sin(t), math.cos(t), 0), (0, 0, 1), (math.cos(t), math.sin(t), 0)), bevel=0.4)
    return m


def seabed():
    """Плато от тиня с камъни. Нулата е на равнището му. Там, където падат ракетите, мрежата е по-гъста."""
    m = Model("SM_Outer_Seabed")

    def axis(low, high, fine, middle):
        line = [low + fine * k for k in range(round((high - low) / fine) + 1)]
        reach, step = [], fine
        while (reach[-1] if reach else 0) < SEABED:
            step *= 1.16
            reach.append((reach[-1] if reach else 0) + step)
        return [low - v for v in reach[::-1]] + line + [high + v for v in reach]

    def height(x, y):
        p = V((x / 900, y / 900, 3.1))
        # Дълги вълни, хълмчета и ситните гънки от течението.
        ripple = math.sin((x * 0.5 + y) / 34 + 3 * noise.noise(p * 1.7)) * 2.2 * (0.5 + noise.noise(p * 2.3))
        return 34 * noise.noise(p) + 13 * noise.noise(p * 3.7) + 4 * noise.noise(p * 11) + ripple

    xs, ys = axis(-2300, 400, 26, 0), axis(-2100, 2100, 26, 0)
    P, N, U, F = [], [], [], []
    for x in xs:
        for y in ys:
            P.append((x, y, height(x, y)))
            N.append(V((height(x - 12, y) - height(x + 12, y), height(x, y - 12) - height(x, y + 12), 24)).normalized())
            U.append((x / 260, y / 260))
    row = len(ys)
    for i in range(len(xs) - 1):
        for k in range(row - 1):
            a = i * row + k
            F.append([a, a + 1, a + row + 1, a + row])
    m.add(P, N, F, U, "Seabed", 0.0)

    def rock(x, y, r, seed):
        rings, sides = 9, 14
        squash = V((MAT.uniform(0.8, 1.35), MAT.uniform(0.7, 1.1), MAT.uniform(0.45, 0.8)))
        turn = MAT.uniform(0, 6.3)
        dots = []
        for i in range(rings + 1):
            for k in range(sides + 1):
                u, v = math.pi * i / rings, 2 * math.pi * k / sides
                d = V((math.sin(u) * math.cos(v), math.sin(u) * math.sin(v), math.cos(u)))
                far = r * (1 + 0.42 * noise.noise(d * 1.3 + V((seed, 0, 0))) + 0.18 * noise.noise(d * 3.6 + V((0, seed, 0))))
                q = V((d.x * squash.x, d.y * squash.y, d.z * squash.z)) * far
                dots.append(V((q.x * math.cos(turn) - q.y * math.sin(turn), q.x * math.sin(turn) + q.y * math.cos(turn), q.z)))
        faces = [[i * (sides + 1) + k, i * (sides + 1) + k + 1, (i + 1) * (sides + 1) + k + 1, (i + 1) * (sides + 1) + k] for i in range(rings) for k in range(sides)]
        normals = [V((0, 0, 0)) for _ in dots]
        for f in faces:
            n = (dots[f[1]] - dots[f[0]]).cross(dots[f[2]] - dots[f[0]]) + (dots[f[2]] - dots[f[0]]).cross(dots[f[3]] - dots[f[0]])
            for i in f:
                normals[i] += n if n.dot(dots[i]) > 0 else -n
        for i in range(rings + 1):
            both = normals[i * (sides + 1)] + normals[i * (sides + 1) + sides]
            normals[i * (sides + 1)] = normals[i * (sides + 1) + sides] = both
        at = V((x, y, height(x, y) + r * squash.z * MAT.uniform(-0.25, 0.2)))
        m.add([at + d for d in dots], [n.normalized() if n.length > 1e-6 else V((0, 0, 1)) for n in normals], faces,
              [(k / sides * r * 6.28 / 100, i / rings * r * 3.14 / 100) for i in range(rings + 1) for k in range(sides + 1)], "Boulder", 0.0)

    # Около местата на ракетите няма големи камъни: те лягат в тиня.
    rests = [(sx, side * 1350) for sx in (-850, -1200) for side in (-1, 1)]
    for k in range(620):
        x, y = MAT.uniform(-3600, 2200), MAT.uniform(-3200, 3200)
        r = 7 + 75 * MAT.random() ** 4
        if min(math.hypot(x - a, y - b) for a, b in rests) > (430 if r > 14 else 120):
            rock(x, y, r, k * 1.7)
    return m


def build_ballast():
    noise.seed_set(7)
    MAT.seed(9)
    return [*room(), puddles(), machines(), pipes(), console(), *console_parts(), screen(), tilt_dial(), shaft_fill(), hook(), *bridge(), hull(), lid(), missile(), seabed()]
