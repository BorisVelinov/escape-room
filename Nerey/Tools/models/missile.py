"""Ракетният отсек с истински вид: шахтите, решетъчните пътеки, мостикът горе, инсталациите и ракетният пулт.

Стаята е направо в координатите на нивото. Частите на пулта са в осите на MissileConsole.cpp: лицето е към +X, нулата е на пода до стената.
Подът и тръбите са само за гледане: играчът ходи по невидима плоскост (Block_Missile_Floor).
"""
import math

from fittings import CABLES, extinguisher, hose, junction, louvers, pilot, swag, tray, valve
from missile_layout import (BAR, BAY, BAY_TOP, CATWALK, GUARD_Z, LAYOUT, LOCK_X, LOCK_Y, LOCK_Z, PIT, RAIL, SHAFT_TOP, SWITCH_X, SWITCH_Y, SWITCH_Z, spot)
from passage import aft, deck, door_wall, forward, panel, port, roof, starboard
from passage_layout import HATCH, MISSILE, SHAFT, SHAFTS, SIDE, WELL
from room import ALONG_X, flange, handwheel
from shapes import FLOOR, Frame, Model, rounded

FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
GRIP = 1.7                      # радиусът на дръжките: същият е в make_hands.py
RING = 8                        # колко излизат фланците на шахтите


def plaque(m, name, frame, width, thick=0.5, bolts=True):
    """Табелка от картинката на винтчета."""
    if frame.a.cross(frame.b).dot(frame.c) > 0:
        frame = Frame(frame.o, -frame.a, frame.b, frame.c)
    w, h = LAYOUT[name][2:]
    height = width * h / w
    m.box((0, 0, thick / 2), (width + 1, height + 1, thick), "Steel", frame, bevel=0.12, wear=0.4)
    m.picture(width, height, spot(name), "Missile", frame.at(c=thick + 0.12))
    if bolts and width > 14:
        for a in (-1, 1):
            for b in (-1, 1):
                m.bolt(frame.at(a * (width / 2 - 1.4), b * (height / 2 - 1.4), thick + 0.1), 0.42)


def curved(m, x, y, radius, middle, width, z0, z1, uv, repeat=1):
    """Картинка върху цилиндър. middle: ъгълът на средата ѝ в градуси, width: дъгата в градуси."""
    l, t, r, b = uv
    for part in range(repeat):
        count = max(2, round(width / repeat / 5))
        P, N, U = [], [], []
        for k in range(count + 1):
            share = k / count
            a = math.radians(middle + width / 2 - width * (part + share) / repeat)
            for z, v in ((z0, b), (z1, t)):
                P.append((x + math.cos(a) * radius, y + math.sin(a) * radius, z))
                N.append((math.cos(a), math.sin(a), 0))
                U.append((l + (r - l) * share, 1 - v))
        m.add(P, N, [[2 * k, 2 * k + 2, 2 * k + 3, 2 * k + 1] for k in range(count)], U, "Missile")


# ------------------------------------------------------------------ Стаята

def shell():
    x0, x1, half = MISSILE
    b0, b1, side = BAY
    walls, floors, bay = Model("SM_Missile_Walls"), Model("SM_Missile_Floor"), Model("SM_Missile_Bay")
    door_wall(walls, forward(x1), -half, half, 240, (SIDE[0] + SIDE[1]) / 2, swing=True)
    door_wall(walls, aft(x0), -half, half, 240, 0, back=False)
    panel(walls, port(-half), x0, x1, 0, 240, 200)
    panel(walls, starboard(half), x0, x1, 0, 240, 200)
    for a, b, c, d in ((x0, b0, -half, half), (b1, x1, -half, half), (b0, b1, -half, -side), (b0, b1, side, half)):
        roof(walls, a, b, c, d, 240)
    hx, hy = HATCH
    for a, b, c, d in ((x0, b0, -side, side), (b1, x1, -side, side), (x0, x1, side, half), (x0, hx - WELL, -half, -side), (hx + WELL, x1, -half, -side),
                       (hx - WELL, hx + WELL, -half, hy - WELL), (hx - WELL, hx + WELL, hy + WELL, -side)):
        deck(floors, a, b, c, d)

    # Високата част над шахтите: ребра, греди и ръб с предупредителна лента.
    for frame, a0, a1 in ((port(-side), b0, b1), (starboard(side), b0, b1), (aft(b0), -side, side), (forward(b1), -side, side)):
        panel(bay, frame, a0, a1, 240, BAY_TOP, 113, floor=0)
        bay.box(((a0 + a1) / 2, 236, 1.5), (a1 - a0, 14, 5), "DarkSteel", frame, bevel=0.6, wear=0.8)
        bay.box(((a0 + a1) / 2, 380, 5), (a1 - a0, 12, 10), "PaintDoor", frame, bevel=0.6)
        count = round((a1 - a0) / 90)
        out = frame if frame.a.cross(frame.b).dot(frame.c) < 0 else Frame(frame.o, -frame.a, frame.b, frame.c)
        flip = 1 if out is frame else -1
        for k in range(count):
            a = (a0 + (a1 - a0) * (k + 0.5) / count) * flip
            bay.picture((a1 - a0) / count, 11, spot("hazard"), "Missile", out.at(a, 236, 4.12))
    roof(bay, b0, b1, -side, side, BAY_TOP, 113)
    for y in (-side / 3, side / 3):
        bay.box(((b0 + b1) / 2, y, BAY_TOP - 9), (b1 - b0, 14, 18), "PaintDoor", bevel=0.8)
    return [walls, floors, bay]


def shafts():
    """Четирите шахти: от дъното под решетката почти до горе, всяка с капак, фланци, ребра и ревизионен люк."""
    m = Model("SM_Missile_Shafts")
    for number, (x, y) in enumerate(SHAFTS):
        base = FLOOR.at(x, y)
        for z0, z1, mat in ((PIT, 0, "DarkSteel"), (0, 104, "PaintLower"), (104, 107, "PaintStripe"), (107, SHAFT_TOP - 22, "PaintUpper")):
            m.lathe([(SHAFT, z0), (SHAFT, z1)], mat, base, 72, 0)
        # Фланци с болтове
        for z, tall in ((0, 12), (228, 12), (262, 12), (400, 14)):
            m.lathe([(SHAFT, z), (SHAFT + RING, z), (SHAFT + RING, z + tall), (SHAFT, z + tall)], "PaintDoor", base, 72, 0.7)
            for k in range(28):
                a = 2 * math.pi * (k + 0.5) / 28
                m.bolt(FLOOR.at(x + math.cos(a) * (SHAFT + 4), y + math.sin(a) * (SHAFT + 4), z + tall), 1.3)
        # Заваръчни шевове
        for z in (58, 168, 330):
            m.lathe([(SHAFT, z - 0.9), (SHAFT + 0.7, z), (SHAFT, z + 0.9)], "Steel", base, 72, 0.5)
        # Ребрата са над главата на играча: долу биха стеснили пътеката.
        for k in range(16):
            a = 2 * math.pi * k / 16
            out = Frame((x + math.cos(a) * SHAFT, y + math.sin(a) * SHAFT, 337), (-math.sin(a), math.cos(a), 0), (0, 0, 1), (math.cos(a), math.sin(a), 0))
            m.box((0, 0, 3), (2.4, 126, 6), "PaintUpper", out, bevel=0.3, wear=0.7)
        # Капакът: купол, пръстен с ключалки и панта
        top = FLOOR.at(x, y, SHAFT_TOP - 22)
        m.lathe([(SHAFT, 0), (SHAFT + 11, 0), (SHAFT + 11, 10), (SHAFT + 4, 12), (SHAFT + 4, 15)], "PaintDoor", top, 72, 0.7)
        m.lathe([(SHAFT + 6, 12), (SHAFT + 6, 18), (SHAFT - 8, 24), (55, 31), (0, 34)], "PaintLower", top, 72, 0.5, smooth=60)
        for k in range(12):
            lug = top.at(spin=360 * k / 12)
            m.box((SHAFT + 8, 0, 12), (12, 11, 9), "Steel", lug, bevel=0.7)
            m.lathe([(2.4, 0), (2.4, 3), (0, 3)], "DarkSteel", lug.at(SHAFT + 9, 0, 16.5), 6, 0.8, smooth=1)
        # Ревизионният люк е към десния борд.
        face = Frame((x, y + SHAFT - 5, 92), (-1, 0, 0), (0, 0, 1), (0, 1, 0))
        m.plate(rounded(66, 100, 12), 9, "PaintDoor", face, bevel=0.8)
        handwheel(m, face.at(0, -18, 12), 14)
        # Прозорче с дебело стъкло: през него се вижда има ли ракета (World/ShaftGauge).
        m.lathe([(19, 8), (19, 11.5), (17.6, 13), (14.4, 13), (13.2, 11.6), (13, 9.1)], "Steel", face.at(0, 24), 44, 0.6)
        m.lathe([(13, 9.1), (0, 9.1)], "Rubber", face.at(0, 24), 40, 0)
        for k in range(8):
            t = 2 * math.pi * (k + 0.5) / 8
            m.bolt(face.at(math.cos(t) * 16.2, 24 + math.sin(t) * 16.2, 13), 0.7)
        for a in (-27, 27):
            for b in (-42, 0, 42):
                m.bolt(face.at(a, b, 9), 1.2)
    return m


def marks():
    """Номерата, предупредителните ленти и табелите. Отделно са, за да не участват в сблъсъка."""
    m = Model("SM_Missile_Marks")
    for number, (x, y) in enumerate(SHAFTS):
        inner = 90 if y < 0 else -90
        for angle in (inner, 0 if x < -1000 else 180, -inner):
            # Номер на височината на очите. Големият е горе.
            curved(m, x, y, SHAFT + 0.35, angle, 24, 136, 136 + math.radians(24) * SHAFT, spot(f"num_{number + 1}"))
        curved(m, x, y, SHAFT + 0.3, 0, 360, 212, 226, spot("hazard"), 6)
        curved(m, x, y, SHAFT + 0.3, 0, 360, 14, 26, spot("hazard"), 6)
        # Номер върху пръстена с ребрата, четен от пода и от мостика.
        for angle in (0 if x < -1000 else 180, inner):
            a = math.radians(angle)
            out = Frame((x + math.cos(a) * (SHAFT + 6.2), y + math.sin(a) * (SHAFT + 6.2), 338), (math.sin(a), -math.cos(a), 0), (0, 0, 1), (math.cos(a), math.sin(a), 0))
            plaque(m, f"num_{number + 1}", out, 76, 1.2)
    half = MISSILE[2]
    plaque(m, "warn_hatch", starboard(half).at(-1040, 150, 0.2), 38)
    plaque(m, "warn_pressure", starboard(half).at(-770, 152, 0.2), 32)
    plaque(m, "warn_volt", aft(MISSILE[0]).at(236, 152, 0.2), 32)
    plaque(m, "warn_auth", Frame((-1395, -296.6, 152), (-1, 0, 0), (0, 0, 1), (0, 1, 0)), 34)
    plaque(m, "warn_hatch", port(-half).at(-745, 156, 0.2), 34)
    plaque(m, "launch", port(-half).at(-1080, 198, 0.2), 90)
    # Сандъкът с инструментите
    plaque(m, "tools", Frame((-1560, 436.8, 24), (-1, 0, 0), (0, 0, 1), (0, -1, 0)), 34, 0.3)
    return m


# ------------------------------------------------------------------ Решетъчният под и мостикът

def spans(x0, x1, y, clear):
    """Отсечките по X на височина y, които не влизат в шахтите."""
    parts = [(x0, x1)]
    for sx, sy in SHAFTS:
        gap = clear * clear - (y - sy) ** 2
        if gap <= 0:
            continue
        reach = math.sqrt(gap)
        parts = [piece for a, b in parts for piece in ((a, min(b, sx - reach)), (max(a, sx + reach), b)) if piece[1] - piece[0] > 1.5]
    return parts


def across(y0, y1, x, clear):
    parts = [(y0, y1)]
    for sx, sy in SHAFTS:
        gap = clear * clear - (x - sx) ** 2
        if gap <= 0:
            continue
        reach = math.sqrt(gap)
        parts = [piece for a, b in parts for piece in ((a, min(b, sy - reach)), (max(a, sy + reach), b)) if piece[1] - piece[0] > 1.5]
    return parts


def bar(m, center, size, mat="Galvanized"):
    """Проста летва: шест стени без скосени ръбове, защото са стотици."""
    m.box(center, size, mat, bevel=0.05, wear=0.5)


def grating():
    """Решетка около шахтите, под нея трюм с тръби и слаба светлина."""
    x0, x1, side = BAY
    m, pit = Model("SM_Missile_Grating"), Model("SM_Missile_Pit")
    clear = SHAFT + RING + 5
    y = -side + 6
    while y < side - 3:
        for a, b in spans(x0 + 4, x1 - 4, y, clear):
            bar(m, ((a + b) / 2, y, -1.7), (b - a, 0.6, 3.2))
        y += 4.4
    x = x0 + 10
    while x < x1 - 6:
        for a, b in across(-side + 4, side - 4, x, clear):
            bar(m, (x, (a + b) / 2, -0.6), (0.8, b - a, 0.9))
        x += 11
    # Рамката, пръстените около шахтите и носещите греди
    for yy in (-side + 2, side - 2):
        m.box(((x0 + x1) / 2, yy, -3), (x1 - x0, 4, 6), "DarkSteel", bevel=0.3)
    for xx in (x0 + 2, x1 - 2):
        m.box((xx, 0, -3), (4, 2 * side, 6), "DarkSteel", bevel=0.3)
    for sx, sy in SHAFTS:
        m.lathe([(clear - 2, -5), (clear + 1.5, -5), (clear + 1.5, -0.05), (clear - 2, -0.05), (clear - 2, -5)], "DarkSteel", FLOOR.at(sx, sy), 64, 0.7, smooth=1)
    for k in range(7):
        xx = x0 + (x1 - x0) * (k + 0.5) / 7
        for a, b in across(-side, side, xx, clear):
            m.box((xx, (a + b) / 2, -9), (7, b - a, 11), "DarkSteel", bevel=0.4)
    # Трюмът
    pit.box(((x0 + x1) / 2, 0, PIT + 1), (x1 - x0, 2 * side, 2), "DarkSteel", bevel=0.1, wear=0)
    for yy in (-side - 2, side + 2):
        pit.box(((x0 + x1) / 2, yy, PIT / 2 - 6), (x1 - x0, 4, -PIT - 10), "DarkSteel", bevel=0.1, wear=0)
    for xx in (x0 - 2, x1 + 2):
        pit.box((xx, 0, PIT / 2 - 6), (4, 2 * side, -PIT - 10), "DarkSteel", bevel=0.1, wear=0)
    for yy, z, r, mat in ((-38, -34, 7, "PipeGreen"), (-20, -38, 4, "PipeBlue"), (28, -32, 9, "Galvanized"), (46, -41, 3, "Copper")):
        pit.tube([(x0, yy, z), (x1, yy, z)], r, mat, sides=20)
        for xx in (-1230, -1000, -770):
            flange(pit, ALONG_X.at(yy, z, xx), r, mat)
    for xx, z, r, mat in ((-1046, -28, 6, "PipeBrown"), (-962, -30, 5, "Red")):
        pit.tube([(xx, -side, z), (xx, side, z)], r, mat, sides=20)
    for k in range(5):
        pit.tube([(x0, -62 - k * 3, PIT + 5), (x1, -62 - k * 3, PIT + 5)], 1.1, CABLES[k], sides=8, wear=0)
    return [m, pit]


def catwalk():
    """Мостикът напречно над средата. До него няма стълба: само за дежурните отгоре."""
    m = Model("SM_Missile_Catwalk")
    x, z, half = CATWALK
    side = BAY[2]
    for sx in (-1, 1):
        m.box((x + sx * half, 0, z - 6), (6, 2 * side, 16), "PaintDoor", bevel=0.5)
        for b, r in ((52, 1.6), (100, 2.0)):
            m.tube([(x + sx * half, -side, z + b), (x + sx * half, side, z + b)], r, "PaintStripe", sides=12, wear=0.4)
        for k in range(7):
            y = -side + 8 + (2 * side - 16) * k / 6
            m.tube([(x + sx * half, y, z), (x + sx * half, y, z + 100)], 1.7, "PaintStripe", sides=10, wear=0.4)
    for k in range(int(2 * side / 6)):
        bar(m, (x, -side + 3 + k * 6, z), (2 * half, 0.7, 3))
    for k in range(9):
        bar(m, (x - half + 10 + k * 10, 0, z + 1), (0.8, 2 * side, 1))
    return m


# ------------------------------------------------------------------ Инсталациите

def services():
    """Кабели, тръби, хидравлика и противопожарни неща. Само за гледане."""
    m = Model("SM_Missile_Services")
    x0, x1, half = MISSILE
    b0, b1, side = BAY
    right, left = starboard(half), port(-half)
    # Скари с кабели по двата борда
    tray(m, x0 + 6, x1 - 8, half - 34, 212, 26, 239, 8)
    tray(m, x0 + 6, x1 - 8, -half + 16, 214, 24, 239, 7)
    # Тръби по десния борд, под скарата
    for y, z, r, mat, joints in ((half - 8, 196, 6, "PipeGreen", (-1500, -1120, -820)), (half - 7, 181, 4, "PipeBlue", (-1400, -920)), (half - 6, 30, 4, "Red", (-1380, -900)), (half - 5, 18, 2.4, "Copper", ())):
        m.tube([(x0, y, z), (x1, y, z)], r, mat, sides=22)
        for x in joints:
            flange(m, ALONG_X.at(y, z, x), r, mat)
    valve(m, (-1220, half - 8, 196), 6, "PipeGreen", (0, -0.75, -0.66))
    valve(m, (-960, half - 6, 30), 4, "Red", (0, -1, 0.1))
    for x in (-1400, -560):
        junction(m, right.at(x, 126, 0.2), 32, 44, 11, 70)
    extinguisher(m, right.at(-1330, 88, 0.4))
    hose(m, right.at(-880, 128))
    junction(m, left.at(-600, 128, 0.2), 30, 40, 10, 74)
    junction(m, aft(x0).at(-300, 130, 0.2), 34, 46, 11, 74)
    junction(m, aft(x0).at(330, 126, 0.2), 30, 40, 10, 76)
    # Снопове кабели по външната страна на всяка шахта, със скоби
    for number, (x, y) in enumerate(SHAFTS):
        out = 1 if y > 0 else -1
        back = -1 if x < -1000 else 1
        middle = math.atan2(out * 0.72, back)
        for k in range(7):
            a = middle + (k - 3) * 0.034
            r = SHAFT + 2.2
            m.tube([(x + math.cos(a) * r, y + math.sin(a) * r, 14), (x + math.cos(a) * r, y + math.sin(a) * r, 226)], 1.5, CABLES[k], sides=9, wear=0)
            r = SHAFT + 9.6
            m.tube([(x + math.cos(a) * r, y + math.sin(a) * r, 222), (x + math.cos(a) * r, y + math.sin(a) * r, SHAFT_TOP - 26)], 1.5, CABLES[k], sides=9, wear=0)
        for z in (44, 84, 124, 200, 300, 370, 430):
            low = z < 226
            r = SHAFT + (2.2 if low else 9.6)
            clamp = Frame((x + math.cos(middle) * r, y + math.sin(middle) * r, z), (-math.sin(middle), math.cos(middle), 0), (0, 0, 1), (math.cos(middle), math.sin(middle), 0))
            m.box((0, 0, 1.6), (30, 3, 0.8), "Steel", clamp, bevel=0.2, wear=0.7)
        # Две хидравлични линии нагоре до капака и дебел маркуч от стената
        for k, (mat, r) in enumerate((("Copper", 1.8), ("Galvanized", 2.6))):
            a = middle + 0.30 + 0.07 * k
            px, py = x + math.cos(a) * (SHAFT + 11), y + math.sin(a) * (SHAFT + 11)
            m.tube([(px, py, 244), (px, py, SHAFT_TOP - 20)], r, mat, sides=14, wear=0.3)
        a = math.atan2(out, back * 0.55)
        start = (x + math.cos(a) * (SHAFT + 6), y + math.sin(a) * (SHAFT + 6), 392)
        for k in range(2):
            swag(m, (start[0] + 9 * k, start[1], start[2] - 8 * k), (x + back * (40 + 14 * k), out * (side - 2), 446 - 6 * k), 34, 3.0, "Rubber")
    # Въздуховодът над мостика и лъчите му
    m.box(((b0 + b1) / 2, 0, BAY_TOP - 40), (b1 - b0, 46, 34), "Galvanized", bevel=1.0, wear=0.4)
    for x in range(int(b0) + 60, int(b1), 110):
        m.box((x, 0, BAY_TOP - 40), (4, 49, 37), "Galvanized", bevel=0.5, wear=0.7)
    for x in (b0 + 115, b1 - 115):
        louvers(m, Frame((x, 0, BAY_TOP - 57.6), (1, 0, 0), (0, 1, 0), (0, 0, -1)), 60, 30)
    # Тръби по стената на високата част
    for y, sign in ((-side, 1), (side, -1)):
        for z, r, mat in ((268, 6, "PipeBrown"), (286, 4, "PipeBlue"), (414, 8, "PipeGreen")):
            yy = y + sign * (r + 11 if z == 414 else r + 7)
            m.tube([(b0, yy, z), (b1, yy, z)], r, mat, sides=20)
            for x in (-1240, -860):
                flange(m, ALONG_X.at(yy, z, x), r, mat)
    return m


# ------------------------------------------------------------------ Пултът

def console():
    """Дълъг стоманен пулт: плот, шкаф с екраните, клавиатурата и превключвателите, двете ключалки по краищата и парапетът."""
    m = Model("SM_Launch_Console")
    front = FACE.at(c=62)
    m.box((31, 0, 41), (62, 440, 82), "PaintGrey", bevel=1.4)
    m.box((32, 0, 4), (58, 436, 9), "DarkSteel", bevel=0.4)
    for k in range(6):
        cell = front.at((k - 2.5) * 71, 44)
        m.plate(rounded(66, 62, 2), 1.4, "PaintGrey", cell, bevel=0.5)
        if k in (1, 4):
            louvers(m, cell.at(b=4, c=1.6), 46, 30)
        else:
            m.tube([(24, 14, 1.4), (24, 14, 4.6), (24, 0, 4.6), (24, 0, 1.4)], 0.7, "Steel", cell, 10, bend=1.6, wear=0.4)
        for a in (-30, 30):
            for b in (-28, 28):
                m.bolt(cell.at(a, b, 1.4), 0.8)
    m.box((32, 0, 82.8), (64, 443, 2), "Steel", bevel=0.5, wear=0.8)
    m.box((32, 0, 83.6), (60, 438, 1), "Rubber", bevel=0.3, wear=0)

    # Шкафът: отпред е на x = 24
    m.box((11, 0, 129), (22, 330, 92), "PaintGrey", bevel=1.2)
    sheet = FACE.at(c=22)
    # Вляво: големият екран в дебела рамка
    screen = sheet.at(-88, 138)
    m.plate(rounded(104, 78, 5), 6.5, "DarkSteel", screen, rounded(86, 60, 2.5), bevel=0.9, margin=1.0)
    m.box((0, 0, 1), (88, 62, 2), "Rubber", screen, bevel=0.1, wear=0)
    for a in (-48, 48):
        for b in (-35, 35):
            m.bolt(screen.at(a, b, 6.5), 0.7)
    # Средата: малкият екран и клавиатурата
    m.plate(rounded(78, 86, 2), 1.6, "PaintDoor", sheet.at(-5, 129), bevel=0.3)
    small = sheet.at(-5, 160)
    m.plate(rounded(72, 30, 3), 4.6, "DarkSteel", small, rounded(64.4, 22.4, 1.5), bevel=0.6, margin=0.8)
    m.box((0, 0, 1.2), (66, 24, 2), "Rubber", small, bevel=0.1, wear=0)
    m.plate(rounded(32, 36, 2), 2.1, "Bakelite", sheet.at(-5, 126), bevel=0.3, wear=0)
    m.lathe([(4.4, 1.6), (4.4, 2.6), (3.2, 3)], "Chrome", sheet.at(20, 118), 28, 0)
    for k in range(3):
        pilot(m, sheet.at(17 + k * 7, 134, 1.6), "Rubber")
    # Вдясно: превключвателите на черен панел
    m.plate(rounded(100, 86, 2), 1.6, "PaintDoor", sheet.at(85, 129), bevel=0.3)
    m.plate(rounded(94, 58, 2), 2.4, "Bakelite", sheet.at(85, 119), bevel=0.3, wear=0)
    plaque(m, "reverse", sheet.at(85, 162, 1.6), 84, 0.6)
    for k, y in enumerate(SWITCH_Y):
        a = -y
        plaque(m, f"missile_{k + 1}", sheet.at(a, 97, 2.4), 18.5, 0.4, False)
        m.plate(rounded(12, 25, 1.4), 3.4, "Steel", sheet.at(a, SWITCH_Z), rounded(6.4, 15, 1), bevel=0.35, margin=0.5)
        m.box((0, 0, 1.6), (7, 15.6, 1.6), "Rubber", sheet.at(a, SWITCH_Z), bevel=0.1, wear=0)
        for side in (-1, 1):
            m.box((side * 5.6, GUARD_Z - SWITCH_Z + 0.5, 4.2), (1.2, 3, 4), "Steel", sheet.at(a, SWITCH_Z), bevel=0.3)
        m.lathe([(1.7, 2.4), (1.7, 3.1), (1.2, 3.4)], "Chrome", sheet.at(a + 8.4, 109.5), 20, 0)
    for a in (-163, 163):
        for b in (90, 129, 168):
            m.bolt(sheet.at(a * 0.985, b), 0.9)

    # Ключалките: тежък корпус с кръгла шайба
    for k, y in enumerate(LOCK_Y):
        m.box((28, y, LOCK_Z - 1), (18, 30, 31), "PaintDoor", bevel=1.6)
        m.box((19, y, 90), (28, 36, 13), "DarkSteel", bevel=1.0)
        disc = FACE.at(-y, LOCK_Z, 37)
        m.lathe([(11.5, 0), (11.5, 1), (10.6, 1.7), (7.8, 1.7), (7.4, 1.2), (0, 1.2)], "Steel", disc, 48, 0.5)
        for n in range(8):
            t = 2 * math.pi * (n + 0.5) / 8
            m.bolt(disc.at(math.cos(t) * 9.4, math.sin(t) * 9.4, 1.7), 0.5)
        for t in (0, 90):
            # Чертичките на двете положения
            r = math.radians(t)
            m.box((math.sin(r) * 13.2, math.cos(r) * 13.2, 0.3), (1.0 if t == 0 else 3, 3 if t == 0 else 1.0, 0.5), "Red" if t else "Enamel", disc, bevel=0.05, wear=0)
        plaque(m, f"lock_{k + 1}", FACE.at(-y, 118.5, 25), 25, 0.5)
        m.box((22, y, 118), (6, 28, 11), "PaintDoor", bevel=0.6)
        m.lathe([(2.4, 0), (2.4, 0.9), (1.5, 1.3)], "Chrome", FACE.at(-y + 11.5, LOCK_Z + 11.5, 37), 22, 0)
        plaque(m, "two_keys", FACE.at(-(196 if y > 0 else -196), 151, 0.4), 52, 0.6)
    # Парапетът до ключ 1: тръба от плота нагоре и назад към стената
    x, y = RAIL
    m.tube([(x, y - 14, 70), (x, y, 70), (x, y, 126), (3, y, 126)], 1.9, "Steel", sides=18, bend=7, wear=0.5)
    m.tube([(x, y, 92), (3, y, 92)], 1.4, "Steel", sides=14, wear=0.5)
    for b in (92, 126):
        m.lathe([(4.2, 0), (4.2, 0.9), (0, 1)], "DarkSteel", Frame((0.4, y, b), (0, -1, 0), (0, 0, 1), (1, 0, 0)), 20, 0.5)
    m.lathe([(4.2, 0), (4.2, 0.9), (0, 1)], "DarkSteel", Frame((x, 220.4, 70), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 20, 0.5)
    return m


def console_parts():
    """Подвижните части. Нулата на всяка е оста, около която се върти."""
    # Дръжката на ключалката: шийка напред и напречна дръжка по Y.
    handle = Model("SM_Launch_Handle")
    handle.lathe([(6.8, -4.6), (6.8, -3), (5.8, -2.2), (3, -1.8), (2.6, 4.4), (0, 4.6)], "Steel", FACE, 32, 0.6, smooth=30)
    along = Frame((BAR, -8, 0), (1, 0, 0), (0, 0, 1), (0, 1, 0))
    handle.lathe([(0, 0), (GRIP - 0.35, 0), (GRIP, 0.5), (GRIP, 15.5), (GRIP - 0.35, 16), (0, 16)], "Red", along, 26, 0.7)
    handle.lathe([(GRIP + 0.5, 6.2), (GRIP + 0.7, 6.6), (GRIP + 0.7, 9.4), (GRIP + 0.5, 9.8)], "Steel", along, 26, 0.6)

    # Същият ключ като в инвентара, вкаран в средата на дръжката. Пръстенът му стърчи към играча.
    key = Model("SM_Launch_Key")
    key.tube([(BAR - 1, 0, 0), (BAR + 3.4, 0, 0)], 0.42, "Brass", sides=14, wear=0.2)
    key.tube([(BAR + 4.7 + 1.55 * math.cos(math.pi * k / 14), 0, 1.55 * math.sin(math.pi * k / 14)) for k in range(28)], 0.38, "Brass", sides=12, closed=True, wear=0.2)
    key.tube([(BAR + 6.0, 0, -0.6), (BAR + 6.2, 0.4, -2.2), (BAR + 5.6, 0.6, -3.4)], 0.1, "Steel", sides=6, bend=0.6)
    key.box((BAR + 5.4, 0.6, -5.1), (0.3, 3.4, 3.4), "Red", bevel=0.08, wear=0)

    # Превключвател: лост към играча с напречна дръжка. Наклонът му идва от C++.
    toggle = Model("SM_Launch_Switch")
    toggle.lathe([(1.5, -1.4), (1.5, 0.4), (0.8, 1.0), (0.75, 7.4), (0, 7.5)], "Steel", FACE, 20, 0.5)
    toggle.lathe([(0, -3.3), (1.0, -3.3), (1.25, -2.9), (1.25, 2.9), (1.0, 3.3), (0, 3.3)], "Chrome", Frame((8, 0, 0), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 22, 0)

    # Капачето: червен улей, който пада върху превключвателя. Нулата е пантата горе.
    guard = Model("SM_Launch_Guard")
    guard.tube([(0, -5, 0), (0, 5, 0)], 0.6, "Steel", sides=12, wear=0.4)
    guard.box((12.4, 0, -11), (0.7, 9.6, 22), "Red", bevel=0.3, wear=0.7)
    guard.box((6.2, 0, -0.5), (12.6, 9.6, 0.7), "Red", bevel=0.3, wear=0.7)
    for y in (-4.6, 4.6):
        guard.box((8.4, y, -11), (8, 0.6, 21.6), "Red", bevel=0.25, wear=0.6)
    guard.box((13.0, 0, -19.4), (1.2, 7, 1.6), "Red", bevel=0.4, wear=0.8)
    return [handle, key, toggle, guard]


def holders():
    """Каиш, отвертка и пружина, докато държат ключа. Нулата е куката на парапета, другият край е на 24 см по +Y. C++ ги опъва по Y."""
    spring, strap, driver = Model("SM_Launch_Spring"), Model("SM_Launch_Strap"), Model("SM_Launch_Driver")
    turns, start, end = 15, 5.0, 19.0
    coil = [(1.5 * math.cos(2 * math.pi * k / 14), start + (end - start) * k / (14 * turns), 1.5 * math.sin(2 * math.pi * k / 14)) for k in range(14 * turns + 1)]
    spring.tube(coil, 0.3, "Steel", sides=7, wear=0.3)
    hook = lambda y, way: [(2.2 * math.cos(t) * 1.0, y - way * 2.2 * math.sin(t), 0) for t in (math.pi * (0.0 + 1.35 * k / 12) for k in range(13))]
    for y, way, joint in ((0, 1, start), (24, -1, end)):
        spring.tube([*hook(y, way)[::-1], (1.2, y + way * 2.6, 0), (0, y + way * 3.8, 0), (0.6, joint - way * 0.3, 0), (1.5, joint, 0)], 0.3, "Steel", sides=7, wear=0.3)

    for x in (-1.9, 1.9):
        strap.box((x, 12, 0), (0.35, 25, 3.0), "Leather", bevel=0.1, wear=0)
    for y in (0, 24):
        strap.lathe([(1.75, -1.5), (2.1, -1.5), (2.1, 1.5), (1.75, 1.5)], "Leather", Frame((0, y, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1)), 22, 0)
    strap.box((2.3, 13, 0), (0.7, 3.6, 4.0), "Steel", bevel=0.2, wear=0.4)
    strap.box((2.5, 17.5, -0.6), (0.3, 7, 2.6), "Leather", bevel=0.08, wear=0)

    along = Frame((0, 26, 0), (1, 0, 0), (0, 0, 1), (0, -1, 0))
    driver.lathe([(0, 0), (1.3, 0.2), (1.6, 1.4), (1.35, 4), (1.6, 7.5), (1.2, 10.2), (0.7, 11), (0, 11)], "WoodDark", along, 18, 0, smooth=60)
    driver.lathe([(0.75, 10.6), (0.75, 11.6), (0.42, 12), (0.42, 24.5), (0, 24.6)], "Steel", along, 14, 0.3)
    driver.box((0, 0, 0), (1.0, 3, 0.18), "Steel", bevel=0.05, wear=0.4)
    return [spring, strap, driver]


def build_missile():
    return [*shell(), shafts(), marks(), *grating(), catwalk(), services(), console(), *console_parts(), *holders()]
