"""Загадка 9: кулата с площадката и люковете, капсулата, прозрачните листа и подробностите по корпуса, които се виждат от нея.
Мерките са в tower_layout.py, линиите на плана в plan_signs.py.

Площадката е направо в координатите на нивото. Капсулата, люковете и таблото са в осите на своите .cpp файлове, лицето е по +X.
"""
import math
import random

from ballast import wet
from ballast_layout import HULL_RADIUS, TOWER
from bridge_layout import CAPSULE as WELL
from bridge_layout import CAPSULE_HOLE
from fittings import clips, junction, tray, valve
from passage import aft, deck, forward, port, roof, starboard
from room import ALONG_X, flange
from shapes import FLOOR, Frame, Model, V, rounded
from tower_layout import (CAPSULE, HALF, HATCH_HOLE, HATCH_UP, HATCHES, HIGH, LANDING, LOW, SHEET, SHEET_GRIP, SHELF, SLOPE, TABLE, TOP, WINDOW)

FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
MAT = random.Random(91)


def around(x0, x1, half, hole, r):
    hx, hy = hole
    return (x0, hx - r, -half, half), (hx + r, x1, -half, half), (hx - r, hx + r, -half, hy - r), (hx - r, hx + r, hy + r, half)


def circle(radius, center):
    """Кръгъл отвор за plate()."""
    return rounded(radius * 2, radius * 2, radius - 0.01, center, 12)


def ring_bolts(m, frame, radius, count, size=0.9, c=0.0, shift=0.5):
    for k in range(count):
        t = 2 * math.pi * (k + shift) / count
        m.bolt(frame.at(radius * math.cos(t), radius * math.sin(t), c), size)


def landing():
    """Тясна стоманена камера: дебели ребра, шевове, мокри стени."""
    x0, x1, half = LANDING
    m = Model("SM_Tower_Landing")
    for a, b, c, d in around(x0, x1, half, WELL, CAPSULE_HOLE):
        deck(m, a, b, c, d, LOW)
    roof(m, x0, x1, -half, half, TOP, 90)

    def wall(frame, a0, a1, seams=()):
        for low, high, mat in ((LOW, LOW + 62, "PaintLower"), (LOW + 62, LOW + 65, "PaintStripe"), (LOW + 65, TOP, "PaintUpper")):
            m.box(((a0 + a1) / 2, (low + high) / 2, -4), (a1 - a0, high - low, 8), mat, frame, bevel=0.05, wear=0)
        for a in seams:
            # Ребро от заварена винкелова стомана.
            m.box((a, (LOW + TOP) / 2, 2.4), (1.2, TOP - LOW, 4.8), "PaintUpper", frame, bevel=0.2)
            m.box((a, (LOW + TOP) / 2, 5.2), (7, TOP - LOW, 1.2), "PaintUpper", frame, bevel=0.25)
            for b in (LOW + 14, LOW + 62, LOW + 176, TOP - 14):
                m.bolt(frame.at(a, b, 5.8), 0.8)
    xs = [HATCHES[k][0] for k in (1, 2, 3)]
    wall(port(-half), x0, x1, ((xs[0] + xs[1]) / 2, (xs[1] + xs[2]) / 2, x1 - 9))
    wall(starboard(half), x0, x1, ((HATCHES[5][0] + HATCHES[6][0]) / 2, 2353, x1 - 9))
    wall(aft(x0), -half, half, (-half + 9, 24, half - 9))
    # Преградата към капсулата: две дебели плочи с кръгъл отвор и пръстен от болтове.
    y = HATCHES[4][1]
    front = Frame((x1 + 6, 0, (LOW + TOP) / 2), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    spot = (y, LOW + HATCH_UP - (LOW + TOP) / 2)
    m.plate(rounded(2 * half, TOP - LOW, 0.2), 6, "PaintUpper", front, circle(HATCH_HOLE, spot), bevel=0.05, wear=0, margin=0.5)
    m.plate(rounded(104, 118, 12, spot), 1.4, "PaintUpper", front.at(c=6), circle(HATCH_HOLE + 11, spot), bevel=0.4, margin=1.0)
    ring_bolts(m, front.at(*spot), 46, 24, 1.0, 7.4)
    for b in (LOW + 31, ):
        m.box((0, b - (LOW + TOP) / 2, 6.2), (2 * half, 62, 0.4), "PaintLower", front, bevel=0.05, wear=0)
    # Борд около люка към мостика и ръкохватки за излизане.
    hx, hy = WELL
    r = CAPSULE_HOLE
    for a, b, w, d in ((hx - r - 1.2, hy, 2.4, 2 * r + 4.8), (hx + r + 1.2, hy, 2.4, 2 * r + 4.8), (hx, hy - r - 1.2, 2 * r, 2.4), (hx, hy + r + 1.2, 2 * r, 2.4)):
        m.box((a, b, LOW + 0.9), (w, d, 2.0), "PaintStripe", bevel=0.4)
    sx, sy, up = SHELF
    m.box((sx + 14, sy, LOW + up - 1.0), (28, 40, 2), "Steel", bevel=0.5)
    m.box((sx + 27.4, sy, LOW + up + 1.4), (1.2, 40, 3.6), "Steel", bevel=0.4)
    for side in (-16, 16):
        m.tube([(sx, sy + side, LOW + up - 20), (sx + 22, sy + side, LOW + up - 2)], 1.0, "Steel", sides=10, wear=0.4)
    return wet(m)


def services():
    """Тръбите, кабелите и ръкохватките в кулата. Само за гледане."""
    x0, x1, half = LANDING
    m = Model("SM_Tower_Services")
    for side, z, r, mat, joints in ((-1, TOP - 14, 5.2, "PipeBlue", (2300, 2452)), (-1, TOP - 25, 2.6, "Copper", (2380,)), (1, TOP - 14, 4.2, "PipeGreen", (2262, 2420)), (1, TOP - 24, 2.4, "Galvanized", ())):
        y = side * (half - 10)
        m.tube([(x0, y, z), (x1, y, z)], r, mat, sides=22, wear=0.35)
        for x in joints:
            flange(m, ALONG_X.at(y, z, x), r, mat)
    valve(m, (2356, half - 10, TOP - 14), 4.2, "PipeGreen", (0, -0.75, -0.66))
    tray(m, x0, x1, -34, TOP - 12, 22, TOP, 6)
    # Щрангове до пода в ъглите и по преградата.
    for x, y, r, mat in ((x0 + 8, -half + 8, 3.4, "PipeBrown"), (x0 + 17, -half + 7, 2.0, "Galvanized"), (x1 - 9, -half + 8, 3.0, "PipeBlue"), (x1 - 8, -half + 17, 1.8, "Copper")):
        m.tube([(x, y, LOW), (x, y, TOP - 6)], r, mat, sides=18, wear=0.4)
        for z in (LOW + 30, LOW + 120, LOW + 190):
            m.lathe([(r, -1.2), (r + 0.9, -1.2), (r + 0.9, 1.2), (r, 1.2)], "Steel", FLOOR.at(x, y, z), 20, 0.6)
    junction(m, aft(x0).at(a=8, b=LOW + 152), 20, 26, 8, 38)
    clips(m, starboard(half), [(2390, TOP - 40)], 0.9)
    # Ръкохватки до люковете: в наклонен корпус няма за какво друго да се хванеш.
    for frame, a in ((port(-half), 2295), (port(-half), 2375), (forward(x1), 22)):
        m.tube([(a, LOW + 86, 0), (a, LOW + 86, 7), (a, LOW + 130, 7), (a, LOW + 130, 0)], 1.5, "Red", frame, 14, bend=5, wear=0.5)
        for b in (LOW + 86, LOW + 130):
            m.lathe([(3.2, 0), (3.2, 0.9), (0, 1)], "Red", frame.at(a, b), 18, 0.5)
    return wet(m)


# ------------------------------------------------------------------ Люковете

def hatch_frame():
    """Дебел пръстен на стената с шест клина, които затягат капака."""
    m = Model("SM_Tower_Hatch_Frame")
    m.lathe([(HATCH_HOLE, -8), (HATCH_HOLE, 1.0), (HATCH_HOLE + 0.8, 1.8), (31.5, 1.8), (31.5, 0.6), (34.6, 0.6), (34.6, 3.4), (35.4, 4.2), (39.2, 4.2), (40.4, 3), (40.4, 0)], "PaintDoor", FACE, 72, 0.7, smooth=20)
    m.lathe([(31.7, 0.7), (33.0, 1.7), (34.4, 0.7)], "Rubber", FACE, 72, 0)
    for k in range(6):
        t = math.radians(30 + 60 * k)
        lug = FACE.at(38.6 * math.cos(t), 38.6 * math.sin(t), 4, spin=math.degrees(t))
        m.box((0, 0, 1.6), (6.4, 5.4, 3.4), "Steel", lug, bevel=0.6)
        m.box((-3.4, 0, 4.4), (10, 3.2, 2.0), "Steel", lug, bevel=0.5)
        m.lathe([(1.5, 5), (1.5, 6.6), (0, 6.8)], "Brass", lug, 6, 0.8, smooth=1)
    # Пантата е вляво за гледащия.
    for b in (-9, 9):
        m.box((-36.5, b, 4.6), (9, 5, 7), "PaintDoor", FACE, bevel=1.0)
    m.tube([(-34.5, -14, 6.4), (-34.5, 14, 6.4)], 1.5, "Steel", FACE, 14, wear=0.6)
    ring_bolts(m, FACE, 37.4, 18, 0.7, 4.2, 0.0)
    return wet(m)


def hatch_lid(name="SM_Tower_Hatch_Lid", radius=33.6, inner=False):
    """Тежък изпъкнал капак. Нулата е в средата, лицето е към +X."""
    m = Model(name)
    back = -4.5
    m.lathe([(0, back), (radius - 6, back), (radius - 4.6, back + 1.2), (radius - 4.4, 0), (radius - 0.8, 0.2), (radius, 1.0), (radius, 2.8), (radius - 0.9, 3.6), (radius - 5, 4.0), (radius - 8, 5.0), (radius * 0.42, 6.6), (0, 7.0)],
            "PaintGrey" if inner else "PaintDoor", FACE, 72, 0.75, smooth=32)
    for k in range(6):
        # Ребра по капака.
        t = math.radians(60 * k)
        m.box(((radius - 14) * 0.5 + 6, 0, 6.1), (radius - 16, 2.2, 2.6), "PaintGrey" if inner else "PaintDoor", FACE.at(spin=math.degrees(t)), bevel=0.7)
    m.lathe([(7.4, 6), (7.4, 8.6), (6.4, 9.6), (3.2, 9.8), (3.0, 12.2), (0, 12.2)], "Steel", FACE, 36, 0.6)
    ring_bolts(m, FACE, 5.4, 6, 0.6, 9.4)
    if not inner:
        for b in (-9, 9):
            # Раменете към пантата.
            m.box((-radius + 6, b, 5.2), (20, 4.4, 3.4), "PaintDoor", FACE, bevel=0.9)
    return wet(m)


def hatch_wheel(name, radius, mat, thick):
    """Колелото: венецът е с дебелината на дръжките, които ръката стиска. Върти се около X."""
    m = Model(name)
    ring = [(0, radius * math.sin(2 * math.pi * k / 60), radius * math.cos(2 * math.pi * k / 60)) for k in range(60)]
    m.tube(ring, thick, mat, sides=18, closed=True, wear=0.55)
    for k in range(4):
        t = math.radians(45 + 90 * k)
        out = V((0, math.sin(t), math.cos(t)))
        m.tube([out * 2 + V((0.6, 0, 0)), out * (radius * 0.55) + V((-0.6, 0, 0)), out * radius], 1.05, mat, sides=12, bend=4, wear=0.5)
    m.lathe([(0, -2.6), (3.2, -2.6), (3.6, -1.4), (3.6, 1.0), (2.6, 1.9), (0, 2.0)], mat, FACE, 28, 0.7)
    m.lathe([(1.4, 1.9), (1.4, 3.0), (0, 3.1)], "Steel", FACE, 6, 0.9, smooth=1)
    return wet(m)


# ------------------------------------------------------------------ Таблото с плана

def light_board():
    m = Model("SM_Plan_Board")
    m.plate(rounded(58, 58, 3), 4.6, "PaintDoor", FACE, rounded(47.4, 47.4, 1.2), bevel=0.8, margin=1.6)
    m.box((0, 0, 1.2), (49, 49, 2.2), "DarkSteel", FACE, bevel=0.1, wear=0)
    for a in (-1, 1):
        for b in (-1, 1):
            m.bolt(FACE.at(a * 26.2, b * 26.2, 4.6), 0.8)
    m.box((0, -36, 1.6), (54, 15, 3.2), "PaintDoor", FACE, bevel=0.9)
    for a in (-13, 13):
        m.lathe([(5.6, 3.2), (5.6, 4.2), (4.6, 4.8), (4.4, 3.6)], "Chrome", FACE.at(a, -34), 32, 0)
    m.tube([(20, 29, 2), (20, 36, 2), (24, 41, 1.2), (24, 62, 1.2)], 0.9, "Rubber", FACE, 10, bend=4, wear=0)
    return m


def round_button():
    m = Model("SM_Plan_Button")
    m.lathe([(4.2, -3), (4.2, 1.6), (3.6, 2.4), (0, 2.8)], "Red", FACE, 32, 0.4, smooth=30)
    return m


# ------------------------------------------------------------------ Капсулата

def shell():
    """Капсулата отвътре: заоблени тапицирани стени, ребра, под от рифел и дебелият илюминатор в наклонената стена."""
    hx, hy = HALF
    foot, rise = SLOPE
    m = Model("SM_Capsule_Shell")
    deck(m, -hx, foot + 4, -hy, hy, 0)
    m.box((0, 0, HIGH + 4), (2 * hx + 16, 2 * hy + 16, 8), "PaintUpper", bevel=0.05, wear=0)
    # Стените са плочи с меки панели между ребрата.
    for side in (-1, 1):
        frame = port(-hy) if side < 0 else starboard(hy)
        m.box((0, HIGH / 2, -4), (2 * hx + 16, HIGH, 8), "PaintUpper", frame, bevel=0.05, wear=0)
        for a in (-hx + 4, -62, 2, 64, hx - 4):
            m.box((a, HIGH / 2, 2.6), (1.4, HIGH, 5.2), "PaintUpper", frame, bevel=0.2)
            m.box((a, HIGH / 2, 5.4), (7, HIGH, 1.3), "PaintUpper", frame, bevel=0.3)
        for a, wide in ((-91.5, 48), (-30, 54), (33, 52)):
            for b, tall in ((52, 84), (150, 96)):
                cushion(m, frame.at(a, b, 0.6), wide, tall, 4.2)
        # Скосът към тавана обира ъгъла: отвътре капсулата е по-скоро бъчва, отколкото кутия.
        lean = Frame((0, side * (hy - 13), HIGH - 13), (1, 0, 0), V((0, -side, 1)).normalized(), V((0, -side, -1)).normalized())
        m.box((0, 0, -1), (2 * hx, 38, 2.4), "PaintUpper", lean, bevel=0.1, wear=0)
        for a in (-62, 2, 64):
            m.box((a, 0, 2), (7, 38, 1.6), "PaintUpper", lean, bevel=0.3)
    m.box((hx + 4, 0, (rise + HIGH) / 2), (8, 2 * hy, HIGH - rise), "PaintUpper", bevel=0.05, wear=0)
    back = Frame((-hx - 6, 0, HIGH / 2), (0, 1, 0), (0, 0, 1), (1, 0, 0))
    spot = (HATCHES[4][1], LOW + HATCH_UP - CAPSULE[2] - HIGH / 2)
    m.plate(rounded(2 * hy, HIGH, 0.2), 6, "PaintUpper", back, circle(HATCH_HOLE, spot), bevel=0.05, wear=0, margin=0.5)
    m.lathe([(HATCH_HOLE, 5.8), (HATCH_HOLE, 8.6), (HATCH_HOLE + 1, 9.4), (HATCH_HOLE + 7, 9.4), (HATCH_HOLE + 8.4, 8.4), (HATCH_HOLE + 8.4, 6)], "PaintDoor", back.at(*spot), 64, 0.7, smooth=20)
    ring_bolts(m, back.at(*spot), HATCH_HOLE + 5, 18, 0.8, 9.4)

    # Наклонената стена и илюминаторът: дълбок стоманен пръстен, по който личи колко е дебело стъклото.
    length, s = math.hypot(hx - foot, rise), math.sqrt(0.5)
    slope = Frame(((hx + foot) / 2 + 6 * s, 0, rise / 2 - 6 * s), (0, -1, 0), (s, 0, s), (-s, 0, s))
    m.plate(rounded(2 * hy, length + 10, 0.2), 6, "PaintUpper", slope, circle(WINDOW + 3, (0, 0)), bevel=0.05, wear=0, margin=0.5)
    m.lathe([(WINDOW - 0.5, -9), (WINDOW - 0.5, 9.6), (WINDOW + 0.6, 10.8), (WINDOW + 3.4, 10.8), (WINDOW + 4, 9.8), (WINDOW + 9.6, 9.8), (WINDOW + 11, 8.6), (WINDOW + 11, 6)], "Stainless", slope, 96, 0, smooth=24)
    m.lathe([(WINDOW - 0.4, 2.2), (WINDOW - 2.0, 3.0), (WINDOW - 0.4, 3.9)], "Rubber", slope, 96, 0)
    ring_bolts(m, slope, WINDOW + 6.8, 24, 1.25, 9.8)
    for a in (-88, 88):
        cushion(m, slope.at(a, 0, 6.2), 30, length - 34, 3.4)
    return m


def cushion(m, frame, wide, tall, thick, mat="SeatLeather"):
    """Мек панел с заоблен ръб, прикован с копчета."""
    n, k = 14, 18
    knobs = [(a, b) for a in (-0.42, 0.42) for b in (-0.62, 0, 0.62)]

    def height(u, v):
        edge = max(0.0, 1 - abs(u) ** 7) ** 0.5 * max(0.0, 1 - abs(v) ** 9) ** 0.5
        dent = min(1.0, min(math.hypot((u - a) * wide / tall * 1.3, v - b) for a, b in knobs) / 0.2)
        return thick * edge * (0.72 + 0.28 * dent ** 0.6)
    P, N, U, F = [], [], [], []
    e = 0.015
    for i in range(n + 1):
        for j in range(k + 1):
            u, v = 2 * i / n - 1, 2 * j / k - 1
            P.append((u * wide / 2, v * tall / 2, height(u, v)))
            du = (height(min(1, u + e), v) - height(max(-1, u - e), v)) / (2 * e * wide / 2)
            dv = (height(u, min(1, v + e)) - height(u, max(-1, v - e))) / (2 * e * tall / 2)
            N.append(V((-du, -dv, 1)).normalized())
            U.append((u * wide / 200, v * tall / 200))
    row = k + 1
    F = [[i * row + j, i * row + j + 1, (i + 1) * row + j + 1, (i + 1) * row + j] for i in range(n) for j in range(k)]
    m.add(P, N, F, U, mat, 0.0, frame)
    for a, b in knobs:
        m.lathe([(1.0, 0), (0.7, 0.5), (0, 0.6)], "Steel", frame.at(a * wide / 2, b * tall / 2, height(a, b) - 0.1), 14, 0.2)


def capsule_services():
    """Бутилки с кислород, регулатори, кабели, лампички и ръкохватки в капсулата."""
    hx, hy = HALF
    m = Model("SM_Capsule_Services")

    def bottle(x, y, z, r, tall):
        at = FLOOR.at(x, y, z)
        m.lathe([(0, 0), (r - 1.6, 0), (r, 1.6), (r, tall - r * 0.9), (r * 0.86, tall - r * 0.42), (r * 0.5, tall - r * 0.1), (2.2, tall), (2.2, tall + 3), (0, tall + 3)], "OxygenBlue", at, 40, 0.35, smooth=50)
        m.lathe([(r + 0.05, tall * 0.60), (r + 0.05, tall * 0.68)], "Ceramic", at, 40, 0)
        m.lathe([(1.8, tall + 3), (2.6, tall + 3.4), (2.6, tall + 7), (1.6, tall + 7.6), (0, tall + 7.6)], "Brass", at, 20, 0.4)
        m.tube([(-3.2, 0, tall + 5.4), (3.2, 0, tall + 5.4)], 0.9, "Brass", at, 12, wear=0.3)
    # Четири бутилки в ъгъла до люка, стегнати с ленти.
    for k, x in enumerate((-112, -94)):
        bottle(x, hy - 15, 4, 8.4, 96)
    for x, y in ((-34, hy - 14), (-17, hy - 14)):
        bottle(x, y, 4, 7.4, 78)
    for z in (30, 74):
        m.box((-103, hy - 24, z), (40, 1.0, 4.2), "Webbing", bevel=0.2, wear=0)
        m.box((-25.5, hy - 22, z * 0.8), (36, 1.0, 4), "Webbing", bevel=0.2, wear=0)
    m.box((-103, hy - 24.8, 74), (6, 1.6, 6), "Stainless", bevel=0.4, wear=0)
    # Общата тръба с регулатор и уред.
    m.tube([(-112, hy - 15, 110), (-112, hy - 15, 122), (-94, hy - 15, 122), (-60, hy - 9, 122), (-60, hy - 9, 176), (40, hy - 9, 186)], 1.1, "Copper", sides=12, bend=6, wear=0.2)
    m.tube([(-94, hy - 15, 110), (-94, hy - 15, 122)], 1.1, "Copper", sides=12, wear=0.2)
    m.lathe([(0, -3.6), (3.6, -3.6), (4.2, -2.4), (4.2, 2.4), (3.6, 3.6), (0, 3.6)], "Brass", ALONG_X.at(hy - 11, 122, -76), 24, 0.4)
    gauge = Frame((-76, hy - 16, 127), (-1, 0, 0), (0, 0, 1), (0, -1, 0))
    m.lathe([(4.6, -2), (4.6, 1.2), (4.1, 1.6), (3.9, 1.0)], "Brass", gauge, 32, 0.3)
    m.lathe([(3.9, 0.9), (0, 0.9)], "Ceramic", gauge, 32, 0)
    m.box((0.9, 1.2, 1.1), (0.5, 4.2, 0.2), "Rubber", gauge.at(spin=-38), bevel=0.05, wear=0)
    # Кабели по тавана и покрай илюминатора.
    for k, (y, r, mat) in enumerate(((-22, 1.1, "Rubber"), (-18.6, 0.8, "CableGrey"), (-15.6, 1.0, "Rubber"), (19, 0.9, "CableGrey"), (22, 1.1, "Rubber"))):
        m.tube([(-hx + 2, y, HIGH - 3 - k % 2), (-30, y, HIGH - 2), (60, y * 1.4, HIGH - 3), (hx - 4, y * 2.6, HIGH - 8), (hx - 3, y * 2.8, 128)], r, mat, sides=10, bend=9, wear=0)
    # Пултче с лампички над илюминатора и вентилационна решетка.
    face = Frame((hx - 0.5, 0, 158), (0, -1, 0), (0, 0, 1), (-1, 0, 0))
    m.box((0, 0, 3), (96, 34, 6), "PaintGrey", face, bevel=1.6)
    m.plate(rounded(88, 27, 1.5), 0.8, "DarkSteel", face.at(c=6), bevel=0.3)
    for row in range(2):
        for k in range(9):
            at = face.at(-34 + 8.5 * k, 6 - 13 * row, 6.8)
            if (k + row) % 3:
                m.lathe([(1.5, 0), (1.5, 0.6), (1.1, 0.8)], "Chrome", at, 18, 0)
                m.lathe([(1.0, 0.4), (1.0, 1.0), (0, 1.6)], "LampGreen" if (k * 7 + row) % 5 else "LampAmber", at, 16, 0, smooth=60)
            else:
                m.lathe([(1.7, 0), (1.7, 0.8), (0.7, 1.0), (0.5, 3.2), (0, 3.4)], "Steel", at.at(tilt=MAT.choice((-16, 16))), 14, 0.3)
    # Лампа в клетка на тавана.
    lamp = Frame((-38, 0, HIGH - 0.5), (1, 0, 0), (0, 1, 0), (0, 0, -1))
    m.lathe([(9.5, 0), (9.5, 2), (8, 3), (6.6, 3)], "PaintGrey", lamp, 40, 0.5)
    m.lathe([(6.4, 2.6), (6.4, 7.6), (4.6, 10), (0, 10.6)], "LampGlass", lamp, 32, 0, smooth=60)
    for k in range(6):
        t = math.pi * k / 6
        m.tube([(7.4 * math.cos(t), 7.4 * math.sin(t), 2.6), (7.4 * math.cos(t), 7.4 * math.sin(t), 9), (0, 0, 12.4), (-7.4 * math.cos(t), -7.4 * math.sin(t), 9), (-7.4 * math.cos(t), -7.4 * math.sin(t), 2.6)], 0.35, "Steel", lamp, 8, bend=5, wear=0.3)
    # Ръкохватки от двете страни на илюминатора.
    for side in (-1, 1):
        m.tube([(26, side * 92, 40), (18, side * 92, 48), (74, side * 92, 104), (82, side * 92, 96)], 1.5, "PaintStripe", sides=14, bend=6, wear=0.4)
    return m


def seat():
    """Спасителна седалка: метална рамка, дебели възглавници, подглавник. Нулата е на пода, гледа по +X."""
    m = Model("SM_Capsule_Seat")
    for side in (-1, 1):
        m.tube([(18, side * 19, 0), (18, side * 19, 30), (-16, side * 19, 34), (-30, side * 19, 122)], 1.7, "Galvanized", sides=14, bend=7, wear=0.5)
        m.tube([(-22, side * 19, 0), (-17, side * 19, 34)], 1.5, "Galvanized", sides=12, wear=0.5)
        for x in (18, -22):
            m.lathe([(4, 0), (4, 0.8), (2, 1.4)], "Galvanized", FLOOR.at(x, side * 19), 18, 0.5)
    for x, z in ((18, 12), (-20.6, 12), (-28, 108)):
        m.tube([(x, -19, z), (x, 19, z)], 1.3, "Galvanized", sides=12, wear=0.4)
    def pad(center, tilt, wide, tall, thick):
        turn = math.radians(tilt)
        cushion(m, Frame(center, (0, 1, 0), (math.cos(turn), 0, math.sin(turn)), (-math.sin(turn), 0, math.cos(turn))), wide, tall, thick)
        m.box((0, 0, -0.8), (wide - 3, tall - 3, 1.6), "DarkSteel", Frame(center, (0, 1, 0), (math.cos(turn), 0, math.sin(turn)), (-math.sin(turn), 0, math.cos(turn))), bevel=0.3, wear=0.3)
    pad((0, 0, 36), 5, 43, 42, 8.5)
    pad((-22.5, 0, 74), 101, 43, 62, 7.5)
    pad((-29.4, 0, 122), 101, 28, 22, 6.5)
    return m


def loose_belts():
    """Разкопчаните колани на празна седалка: висят от облегалката и лежат на възглавницата."""
    m = Model("SM_Capsule_Belts_Loose")
    for side in (-1, 1):
        path = [(-20, side * 9, 116), (-12, side * 10, 96), (-9, side * 11, 72), (-6, side * 12, 52), (3, side * 14, 47), (17, side * (16 + side), 46.4), (23, side * 17, 40), (24, side * 17, 24)]
        strap(m, path, 4.6)
        m.box((24.2, side * 17, 21), (1.6, 6, 6.4), "Stainless", bevel=0.5, wear=0)
    return m


def strap(m, path, width, mat="Webbing", across=V((0, 1, 0)), thick=0.32):
    """Плоска лента по крива линия."""
    from shapes import fillet
    path = fillet([V(p) for p in path], 6)
    P, N, U, F = [], [], [], []
    walk = 0.0
    for i, p in enumerate(path):
        t = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        side = (across - t * across.dot(t)).normalized()
        out = t.cross(side).normalized()
        if out.x < -0.2 and abs(out.x) > abs(out.z) or (abs(out.x) <= abs(out.z) and out.z < 0):
            out = -out
        walk += (p - path[i - 1]).length if i else 0
        for w, c in ((-1, 1), (1, 1), (1, -1), (-1, -1)):
            P.append(p + side * (w * width / 2) + out * (c * thick / 2)); N.append(out * c); U.append((w * width / 200, walk / 100))
    for i in range(len(path) - 1):
        a, b = 4 * i, 4 * i + 4
        F += [[a, a + 1, b + 1, b], [a + 2, a + 3, b + 3, b + 2], [a + 1, a + 2, b + 2, b + 1], [a + 3, a, b, b + 3]]
    m.add(P, N, F, U, mat, 0.0)


def worn_belt(side):
    """Коланът на героя, закопчан. Нулата е дръжката, която ръката стиска. Лентата идва от рамото и слиза до катарамата."""
    m = Model("SM_Capsule_Belt_Right" if side > 0 else "SM_Capsule_Belt_Left")
    # Лентата минава през халка до дръжката, откъм рамото, и слиза пред нея: през дланта не бива да мине нищо.
    strap(m, [(-36, side * 11, 21), (-24, side * 11.4, 19), (-9, side * 10.6, 9), (-1.4, side * 9.9, 0), (3.2, side * 7.6, -9), (3.4, side * 0.5, -21), (2.4, side * -8.4, -34)], 5.0)
    m.tube([(-1.4, side * 6.8, 0.5), (-1.4, side * 13.0, 0.5)], 0.42, "Stainless", sides=12, wear=0)
    m.box((-1.4, side * 13.1, 0), (3.0, 0.7, 3.0), "Stainless", bevel=0.25, wear=0)
    # Дръжката за затягане: напречна, с дебелината, която ръката стиска.
    m.tube([(0, -6.4, 0), (0, 6.4, 0)], 1.7, "Bakelite", sides=20, wear=0)
    for y in (-6.6, 6.6):
        m.box((-1.4, y, 0), (5.4, 1.0, 4.4), "Stainless", bevel=0.35, wear=0)
    if side > 0:
        buckle = Frame((4.2, -8.8, -35), (0, 1, 0), (0, 0, 1), (1, 0, 0))
        m.lathe([(0, -1.4), (6.2, -1.4), (6.6, -0.8), (6.6, 0.8), (5.8, 1.5), (2.8, 1.6), (2.6, 2.3), (0, 2.4)], "Stainless", buckle, 40, 0, smooth=30)
        m.lathe([(2.4, 2.3), (2.4, 2.7), (0, 2.8)], "Red", buckle, 24, 0.2)
        for y in (-30, 14):
            strap(m, [(3.6, y * 0.4 - 8, -36), (0, y - 6, -41), (-14, y * 1.2 - 5, -45)], 4.8, across=V((0, 0, 1)))
    return m


def release_box():
    """Кутията на ръчката „ОТДЕЛЯНЕ“. Нулата е оста на лоста, лицето с надписа е към седалката (-X)."""
    m = Model("SM_Capsule_Release")
    m.box((0, 0, -46), (19, 25, 84), "PaintGrey", bevel=1.6)
    m.box((0, 0, -3.2), (21, 27, 3.4), "PaintStripe", bevel=0.8)
    m.plate(rounded(17, 5.6, 2.4), 1.0, "Rubber", Frame((0, 0, -1.5), (1, 0, 0), (0, 1, 0), (0, 0, 1)), bevel=0.4, wear=0)
    for k in range(5):
        m.box((-9.8 + 4.9 * k, 0, -1.4), (2.2, 27.2, 0.3), "Rubber", bevel=0.05, wear=0)
    for y in (-10.6, 10.6):
        for z in (-14, -78):
            m.bolt(Frame((-9.5, y, z), (0, 1, 0), (0, 0, 1), (-1, 0, 0)), 0.8)
    m.tube([(0, 0, -88), (0, 0, -92)], 9, "DarkSteel", sides=24, wear=0.4)
    return m


def release_lever():
    """Жълто-черната ръчка: две рамена и напречна дръжка на 23 см от оста."""
    m = Model("SM_Capsule_Release_Lever")
    for y in (-6.6, 6.6):
        m.box((0, y, 11), (2.6, 1.6, 26), "PaintStripe", bevel=0.5)
    m.tube([(0, -7.2, 0), (0, 7.2, 0)], 1.4, "Steel", sides=16, wear=0.4)
    m.tube([(0, -7.4, 23), (0, 7.4, 23)], 1.7, "Red", sides=20, wear=0.35)
    return m


def terminal():
    """Терминалът на капсулата: плътна кутия с козирка над екрана. Лицето е по +X."""
    m = Model("SM_Capsule_Terminal")
    m.box((0, 0, 2.6), (47, 75, 5.2), "PaintGrey", FACE, bevel=1.6)
    m.plate(rounded(43.6, 26, 2, (0, 21)), 1.3, "DarkSteel", FACE.at(c=5.1), rounded(40.6, 22.6, 1, (0, 21)), bevel=0.4, margin=0.6)
    m.box((0, 35.6, 8.4), (45, 1.2, 7), "PaintGrey", FACE, bevel=0.5)
    m.plate(rounded(30, 36, 2, (0, -12)), 0.5, "DarkSteel", FACE.at(c=5.1), bevel=0.2)
    for a in (-21, 21):
        for b in (-34.6, 32.5):
            m.bolt(FACE.at(a, b, 5.2), 0.7)
    m.tube([(-12, -37, 3), (-12, -48, 3), (-10, -58, 1.4), (-10, -116, 1.4)], 1.4, "Rubber", FACE, 12, bend=6, wear=0)
    return m


def window_glass():
    """Стъклото: леко изпъкнало и дебело. През него се гледа, отблясъците са от лампите вътре."""
    m = Model("SM_Capsule_Glass")
    m.lathe([(WINDOW - 0.6, 0), (WINDOW * 0.8, 1.0), (WINDOW * 0.5, 1.9), (WINDOW * 0.2, 2.3), (0, 2.4)], "Porthole_glass", FACE, 96, 0, smooth=80)
    return m


def cracks():
    """Пукнатините след ударната вълна: лъчи от едно място и няколко дъги между тях."""
    m = Model("SM_Capsule_Cracks")
    rng = random.Random(17)
    center = V((15, 8))
    rays = []
    for k in range(11):
        t = 2 * math.pi * k / 11 + rng.uniform(-0.2, 0.2)
        at, path = center.copy(), [center.copy()]
        way = t
        for step in range(rng.randint(5, 10)):
            way += rng.uniform(-0.26, 0.26)
            at = at + V((math.cos(way), math.sin(way))) * rng.uniform(3.4, 7)
            if at.length > WINDOW - 3:
                break
            path.append(at.copy())
        rays.append(path)
    def line(path, wide):
        for i, (a, b) in enumerate(zip(path, path[1:])):
            n = V((-(b - a).y, (b - a).x)).normalized()
            w0, w1 = wide * (1 - i / len(path)), wide * (1 - (i + 1) / len(path))
            m.add([(a.x - n.x * w0, a.y - n.y * w0, 0), (a.x + n.x * w0, a.y + n.y * w0, 0), (b.x + n.x * w1, b.y + n.y * w1, 0), (b.x - n.x * w1, b.y - n.y * w1, 0)], [(n.x * 0.5, n.y * 0.5, 1)] * 4, [[0, 1, 2, 3]], [(0, 0)] * 4, "Crack_glass", 0.0, FACE)
    for path in rays:
        line(path, 0.075)
        if len(path) > 4:
            branch = path[2:4] + [path[3] + (path[3] - path[2]).normalized() * 5 + V((rng.uniform(-3, 3), rng.uniform(-3, 3)))]
            line(branch[1:], 0.045)
    for a, b in zip(rays, rays[1:] + rays[:1]):
        for step in (1, 2):
            if len(a) > step and len(b) > step and rng.random() < 0.4:
                line([a[step], (a[step] + b[step]) / 2 + (center - a[step]) * 0.12, b[step]], 0.04)
    return m


# ------------------------------------------------------------------ Отвън, гледано от капсулата

def outer_detail():
    """Подробностите по „Нерей“, които се виждат само отблизо: отвореният люк на кулата, стъпала, люкове, шевове, лампи, въжета."""
    m = Model("SM_Outer_Detail")
    x0, x1, half, high = TOWER
    mouth = FLOOR.at(CAPSULE[0], 0, high)
    # Гнездото на капсулата: дебел борд, откачените скоби и тъмната шахта.
    m.lathe([(92, 0), (96, 14), (96, 26), (92, 30), (84, 30), (80, 26), (80, 1)], "PaintGrey", mouth, 72, 0.6, smooth=24)
    m.lathe([(91, 30.2), (86, 30.2)], "PaintStripe", mouth, 72, 0.4)
    m.lathe([(80, 0.6), (0, 0.6)], "Rubber", mouth, 48, 0)
    for k in range(4):
        lug = mouth.at(spin=45 + 90 * k)
        m.box((74, 0, 20), (26, 18, 14), "Steel", lug.at(tilt=0), bevel=2)
        m.box((60, 0, 27), (16, 10, 6), "PaintStripe", lug, bevel=1.4)
    for k in range(28):
        t = 2 * math.pi * k / 28
        m.bolt(mouth.at(88 * math.cos(t), 88 * math.sin(t), 30), 1.8)
    # Отвореният капак, облегнат към кърмата.
    turn = math.radians(104)
    lid = Frame((CAPSULE[0] - 104, 0, high + 18), (0, 1, 0), (-math.cos(turn), 0, math.sin(turn)), (math.sin(turn), 0, math.cos(turn)))
    m.lathe([(0, -10), (84, -10), (92, -4), (94, 6), (88, 12), (0, 20)], "HullTile", lid.at(b=94), 72, 0.6, smooth=30)
    for k in range(8):
        m.box((44, 0, -13), (76, 5, 6), "PaintGrey", lid.at(b=94, spin=45 * k), bevel=1)
    m.lathe([(80, -11), (84, -11)], "Rubber", lid.at(b=94), 60, 0)
    for y in (-34, 34):
        m.box((CAPSULE[0] - 102, y, high + 14), (26, 14, 20), "Steel", bevel=3)
    # Покривът на кулата: решетъчни капаци, парапет, люк за вахтата.
    for x in (2300, 2400):
        m.box((x, 0, high + 1.5), (80, 120, 3), "DarkSteel", bevel=0.8)
        for k in range(9):
            m.box((x - 34 + 8.5 * k, 0, high + 3.4), (2, 112, 1.6), "PaintGrey", bevel=0.3)
    edge = [(x0 + 40, half * 0.62), (x0 + 90, half * 0.86), (x1 - 100, half * 0.93)]
    for side in (-1, 1):
        for x, y in edge + [(2480, half * 0.9)]:
            m.tube([(x, side * y, high), (x, side * y, high + 62)], 2.2, "Galvanized", sides=12, wear=0.3)
        for z in (30, 60):
            m.tube([(x, side * y, high + z) for x, y in edge], 1.8, "Galvanized", sides=10, wear=0.3)
        # Стъпала по борда на кулата и прозорчета на мостика.
        for k in range(9):
            z = 640 + 44 * k
            m.tube([(2380, side * (half - 1), z), (2380, side * (half + 13), z), (2424, side * (half + 13), z), (2424, side * (half - 1), z)], 1.7, "Galvanized", sides=10, bend=5, wear=0.4)
        for x in (2700, 2744):
            wall = Frame((x, side * (half - (4 if x > 2720 else 0)), high - 62), (1, 0, 0), (0, 0, 1), (0, side, 0))
            m.lathe([(15, -2), (15, 3), (12, 4), (10.5, 2)], "Steel", wall, 32, 0.4)
            m.lathe([(10.5, 1.4), (0, 1.8)], "Rubber", wall, 24, 0)
    # Гърбът на корпуса: пътека, шевове, кръгли люкове, кнехтове.
    r = HULL_RADIUS
    top = lambda x, y, up=0.0: (x, y, 50 + math.sqrt(r * r - y * y) + up)
    for y in (-120, 120):
        for a, b in ((900, 2150), (2850, 3080), (-3750, -1800)):
            steps = max(2, int((b - a) / 160))
            for k in range(steps + 1):
                x = a + (b - a) * k / steps
                m.tube([top(x, y), top(x, y, 74)], 2.0, "Galvanized", sides=10, wear=0.3)
            for z in (38, 72):
                m.tube([top(a, y, z), top(b, y, z)], 1.5, "Galvanized", sides=8, wear=0.3)
    for x in list(range(700, 2200, 250)) + [2900, 3050] + list(range(-3700, -1750, 250)):
        # Заварен шев през гърба на корпуса.
        arc = [(x, r * math.sin(t) * 1.0, 50 + r * math.cos(t) + 0.6) for t in (math.radians(a) for a in range(-64, 65, 8))]
        m.tube(arc, 2.6, "HullTile", sides=8, wear=0.2)
    for x, y in ((1150, 0), (1850, 40), (2980, 0), (-2100, 0), (-2900, -30), (-3500, 0)):
        spot = FLOOR.at(*top(x, y, -2))
        m.lathe([(46, 0), (46, 7), (42, 10), (36, 10), (34, 13), (0, 17)], "PaintGrey", spot, 48, 0.6, smooth=28)
        m.lathe([(44, 9.9), (38, 10.2)], "PaintStripe", spot, 48, 0.4)
        for k in range(12):
            m.bolt(spot.at(39 * math.cos(math.pi * k / 6), 39 * math.sin(math.pi * k / 6), 10), 1.5)
    for x in (760, 1500, 2120, -1850, -2500, -3200, -3680):
        for y in (-190, 190):
            foot = FLOOR.at(*top(x, y, -2))
            for dx in (-15, 15):
                m.lathe([(9, 0), (7, 5), (7, 20), (10, 23), (10, 27), (0, 29)], "DarkSteel", foot.at(dx), 20, 0.6)
    # Антенно въже от кулата към кърмата.
    m.tube([(x0 + 20 + (-3500 - x0) * t, 0, high + 40 - 430 * t - 90 * 4 * t * (1 - t) * 0.5) for t in (k / 24 for k in range(25))], 1.6, "DarkSteel", sides=8, wear=0)
    return m


def lamp_head():
    """Прожектор по корпуса: къса стойка, клетка и светещо стъкло. Нулата е на светещото."""
    m = Model("SM_Outer_Lamp")
    m.lathe([(0, -16), (15, -15), (19, -6), (19, 2)], "DarkSteel", FLOOR, 32, 0.4)
    m.lathe([(17.5, 1), (15, 6), (8, 9), (0, 10)], "HullLamp", FLOOR, 32, 0, smooth=60)
    m.tube([(0, 0, -14), (0, 0, -96)], 4, "PaintGrey", sides=14, wear=0.4)
    for k in range(3):
        t = math.pi * k / 3
        m.tube([(19 * math.cos(t), 19 * math.sin(t), 0), (12 * math.cos(t), 12 * math.sin(t), 11), (-12 * math.cos(t), -12 * math.sin(t), 11), (-19 * math.cos(t), -19 * math.sin(t), 0)], 0.9, "Steel", sides=8, bend=5, wear=0.3)
    return m


def sheet(number):
    """Прозрачен лист с линии. Гледа по +X, нулата е там, където го държи ръката."""
    m = Model(f"SM_Plan_{number}")
    m.picture(SHEET, SHEET, (0, 0, 1, 1), f"Plan{number}_glass", FACE.at(b=SHEET_GRIP))
    return m


def build_tower():
    MAT.seed(91)
    return [landing(), services(), hatch_frame(), hatch_lid(), hatch_lid("SM_Tower_Hatch_Inner", 28.4, True), hatch_wheel("SM_Tower_Hatch_Wheel", 13, "Red", 1.7), hatch_wheel("SM_Tower_Valve", 9, "Brass", 1.55),
            light_board(), round_button(), shell(), capsule_services(), seat(), loose_belts(), worn_belt(1), worn_belt(-1), release_box(), release_lever(), terminal(), window_glass(), cracks(), outer_detail(), lamp_head(), sheet(1), sheet(2)]
