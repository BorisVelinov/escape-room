"""Мостикът (загадка 8) и новите части отвън: дъно, скали, стабилизатори и винт. Мерките са в bridge_layout.py, картинките в bridge_signs.py.

Стаята е направо в координатите на нивото, пултът е в осите на HelmConsole.cpp, а частите отвън в тези на OuterSea.cpp.
"""
import math
import random

from mathutils import noise

import bridge_layout
from bridge_layout import (CAMERA, CAPSULE, CAPSULE_HOLE, CAPSULE_ROOM, CHAIR, FLOOR_TILE, HELM, HELM_WALL, HELM_WIDTH, LOCK, LOW, PERISCOPE, PROPELLER, RACK, RACKS, READOUT, ROCK, ROCKS,
                           ROOM, SCREEN, SCREENS, SONAR, SPEED, TOP, WHEEL)
from ballast_layout import BRIDGE, BRIDGE_HOLE, HULL_AXIS
from ballast_layout import SCREEN as PICTURE
from fittings import CABLES, dial, junction, louvers, pilot, swag, tray, valve
from passage import aft, deck, forward, panel, port, roof, starboard
from room import ALONG_X, flange
from shapes import FLOOR, Frame, Model, V, rounded

FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
DESK, BACK = 84, 206

MAT = random.Random(8)


def around(x0, x1, half, hole, r):
    """Четирите парчета около квадратен отвор: X от, X до, Y от, Y до."""
    hx, hy = hole
    return (x0, hx - r, -half, half), (hx + r, x1, -half, half), (hx - r, hx + r, -half, hy - r), (hx - r, hx + r, hy + r, half)


def room():
    x0, x1, half = ROOM
    walls, floor, ceiling = (Model(f"SM_Bridge_{name}") for name in ("Walls", "Floor", "Ceiling"))
    panel(walls, port(-half), x0, x1, LOW, TOP, 110)
    panel(walls, starboard(half), x0, x1, LOW, TOP, 110)
    panel(walls, aft(x0), -half, half, LOW, TOP, 125)
    # Ребрата са встрани от люка: отвореният капак опира почти до тази стена.
    panel(walls, forward(x1), -half, half, LOW, TOP, 250)
    for a, b, c, d in around(x0, x1, half, BRIDGE, BRIDGE_HOLE):
        deck(floor, a, b, c, d, LOW)
    for a, b, c, d in around(x0, x1, half, CAPSULE, CAPSULE_HOLE):
        roof(ceiling, a, b, c, d, TOP, 160)

    # Стълбата към капсулата: от пода до люка.
    cx, cy = CAPSULE
    ladder = Model("SM_Bridge_Ladder")
    x = cx - CAPSULE_HOLE + 3
    for side in (-1, 1):
        ladder.tube([(x, cy + side * 18, LOW), (x, cy + side * 18, TOP + 1)], 1.8, "Red", sides=12, wear=0.4)
    for k in range(9):
        ladder.tube([(x, cy - 17, LOW + 22 + k * 25), (x, cy + 17, LOW + 22 + k * 25)], 1.3, "Steel", sides=10, wear=0.4)

    # Тъмната шахта над люка. Самата капсула е загадка 9.
    a0, a1, b0, b1, z0, z1 = CAPSULE_ROOM
    well = Model("SM_Capsule_Well")
    for a, b, c, d in ((a0, cx - CAPSULE_HOLE, b0, b1), (cx + CAPSULE_HOLE, a1, b0, b1), (cx - CAPSULE_HOLE, cx + CAPSULE_HOLE, b0, cy - CAPSULE_HOLE), (cx - CAPSULE_HOLE, cx + CAPSULE_HOLE, cy + CAPSULE_HOLE, b1)):
        well.box(((a + b) / 2, (c + d) / 2, z0 - 2), (b - a, d - c, 4), "DarkSteel", bevel=0.1, wear=0)
    for x in (a0 - 3, a1 + 3):
        well.box((x, (b0 + b1) / 2, (z0 + z1) / 2), (6, b1 - b0 + 12, z1 - z0), "DarkSteel", bevel=0.2, wear=0)
    for y in (b0 - 3, b1 + 3):
        well.box(((a0 + a1) / 2, y, (z0 + z1) / 2), (a1 - a0, 6, z1 - z0), "DarkSteel", bevel=0.2, wear=0)
    well.box(((a0 + a1) / 2, (b0 + b1) / 2, z1 + 3), (a1 - a0 + 12, b1 - b0 + 12, 6), "DarkSteel", bevel=0.2, wear=0)
    return [walls, floor, ceiling, ladder, well]


def plaque(m, name, frame, width, thick=0.5):
    """Табелка от T_Bridge."""
    frame = right_hand(frame)
    w, h = bridge_layout.LAYOUT[name][2:]
    height = width * h / w
    m.box((0, 0, thick / 2), (width + 0.8, height + 0.8, thick), "Steel", frame, bevel=0.12, wear=0.3)
    m.picture(width, height, bridge_layout.spot(name), "Bridge", frame.at(c=thick + 0.12))


def right_hand(frame):
    """Стена, на която надписите не са огледални: a сочи надясно за гледащия."""
    return Frame(frame.o, -frame.a, frame.b, frame.c) if frame.a.cross(frame.b).dot(frame.c) > 0 else frame


def rack(m, glow, base, kind, name, seed):
    """Шкаф с уреди: долу вратичка с жалузи, плот, горе наклонено лице. base: в средата на гърба му, на пода. kind: името на светещия екран или None."""
    rng = random.Random(seed)
    w = RACK - 1.4
    m.box((0, 41, 21), (w, 82, 42), "PaintGrey", base, bevel=1.0)
    m.box((0, 4, 21.5), (w - 3, 8, 42), "DarkSteel", base, bevel=0.3)
    m.box((0, 83.4, 23), (w + 0.6, 2.8, 48), "Steel", base, bevel=0.6, wear=0.7)
    for side in (-1, 1):
        cell = base.at(side * w / 4, 45, 42)
        m.plate(rounded(w / 2 - 4, 62, 2), 1.4, "PaintGrey", cell, bevel=0.4)
        louvers(m, cell.at(b=-14, c=1.5), w / 2 - 14, 22)
        m.tube([(side * -13, 16, 1.4), (side * -13, 16, 4.4), (side * -13, 4, 4.4), (side * -13, 4, 1.4)], 0.6, "Steel", cell, 10, bend=1.4, wear=0.4)
    m.box((0, 134, 14), (w, 98, 28), "PaintGrey", base, bevel=1.2)
    face = base.at(0, 134, 28)
    m.plate(rounded(w - 3, 94, 2), 0.9, "DarkSteel", face, bevel=0.3)
    for a in (-w / 2 + 4, w / 2 - 4):
        for b in (-43, 0, 43):
            m.bolt(face.at(a, b, 0.9), 0.7)
    plaque(m, name, face.at(0, 40.5, 0.7), 40)
    if kind:
        glass = face.at(-14, 10, 1)
        m.plate(rounded(50, 48, 5), 4.6, "Bakelite", glass, rounded(42, 40, 3), bevel=0.8, margin=0.8)
        m.box((0, 0, 0.3), (43, 41, 0.6), "Rubber", glass, bevel=0.05, wear=0)
        l, t = SCREENS[kind]
        glow.picture(41, 39, (l, t, l + 0.5, t + 0.5), "Screen_glass", right_hand(glass.at(c=1.0)))
        for k, (dial_name, needle) in enumerate(((("volt", 20), ("pressure", -40)), (("battery", 60), ("oxygen", 25)), (("depth", 21), ("trim", -130)))[seed % 3]):
            dial(m, right_hand(face.at(27, 22 - 23 * k, 1.6)), 8.4, bridge_layout.spot(dial_name), "Bridge", needle)
    else:
        for k, dial_name in enumerate(("compass", "speed", "depth", "battery", "oxygen", "pressure")):
            dial(m, right_hand(face.at(-26 + 26 * (k % 3), 21 - 25 * (k // 3), 1.6)), 9.6, bridge_layout.spot(dial_name), "Bridge", {"compass": 140, "speed": -135, "depth": 21}.get(dial_name, rng.uniform(-60, 80)))
    # Ключове, лампички и копчета в два реда.
    for row, b in enumerate((-22, -34)):
        for k in range(9):
            at = face.at(-34 + k * 8.5, b, 0.9)
            pick = (k + row + seed) % 4
            if pick == 0:
                pilot(m, at, rng.choice(("Red", "PipeGreen", "Brass")), 1.0)
            elif pick == 1:
                m.lathe([(2.4, 0), (2.4, 1.6), (2.0, 2.0), (0, 2.1)], "Bakelite", at, 24, 0)
                m.box((0, 1.2, 2.1), (0.4, 2, 0.4), "Ceramic", at.at(spin=rng.uniform(-120, 120)), bevel=0.05, wear=0)
            else:
                m.lathe([(1.5, 0), (1.5, 0.5), (0.8, 0.7)], "Chrome", at, 16, 0)
                m.tube([(0, 0, 0.6), (0, rng.choice((-1, 1)) * 1.4, 3.0)], 0.45, "Chrome", at, 10, wear=0)
    # Козирка с мека сянка и кабели нагоре.
    m.box((0, 184, 16), (w, 2, 34), "DarkSteel", base, bevel=0.4)
    for k in range(4):
        a = -24 + k * 9 + rng.uniform(-2, 2)
        m.tube([(a, 184, 10), (a, 200, 10 + rng.uniform(-3, 3)), (a + rng.uniform(-4, 4), 216, 7)], rng.uniform(0.9, 1.5), CABLES[k], base, 9, bend=5, wear=0)


def racks():
    """Апаратите по двата борда. Светещите картини са отделен модел: материалът им е друг."""
    m, glow = Model("SM_Bridge_Racks"), Model("SM_Bridge_Screens")
    half, (x0, count) = ROOM[2], RACKS
    kinds = {-1: (("fall", "acoustic"), (None, "watch"), ("status", "engines"), ("trace", "depth_rack"), (None, "trim_rack")),
             1: (("plan", "nav"), ("status", "power"), (None, "air"), ("fall", "radio"), ("trace", "nav"))}
    for side in (-1, 1):
        wall = port(-half) if side < 0 else starboard(half)
        for k in range(count):
            kind, name = kinds[side][k]
            wall = right_hand(wall)
            rack(m, glow, wall.at((x0 + RACK * (k + 0.5)) * wall.a.x, LOW), kind, name, k + (7 if side > 0 else 0))
    # Масата за карти до преградата към кърмата.
    table = aft(ROOM[0])
    m.box((0, LOW + 41, 26), (150, 82, 50), "PaintGrey", table, bevel=1.0)
    m.box((0, LOW + 4, 26.5), (146, 8, 50), "DarkSteel", table, bevel=0.3)
    m.box((0, LOW + 84, 30), (158, 3.4, 62), "WoodDark", table, bevel=0.7, wear=0)
    for k in range(3):
        cell = table.at(-49 + 49 * k, LOW + 60, 51)
        m.plate(rounded(45, 30, 2), 1.2, "PaintGrey", cell, bevel=0.4)
        m.box((0, 0, 2.4), (12, 1.4, 1.6), "Brass", cell, bevel=0.4)
    m.picture(84, 56, bridge_layout.spot("chart"), "Bridge", Frame((ROOM[0] + 33, 6, LOW + 85.95), (0, 1, 0), (-1, 0, 0), (0, 0, 1)))
    for y in (-46, 50):
        # Тежести по краищата на картата.
        m.lathe([(3.6, 0), (3.6, 2.2), (3.0, 2.8), (0, 2.9)], "Brass", FLOOR.at(ROOM[0] + 12, y * 0.8, LOW + 85.8), 24, 0.3)
    plaque(m, "charts", right_hand(table).at(0, LOW + 150, 0.4), 30)
    return [m, glow]


def periscope():
    """Прибраният перископ: дебела полирана тръба от пода до тавана, окулярът и двете дръжки."""
    m = Model("SM_Bridge_Periscope")
    x, y = PERISCOPE
    at = FLOOR.at(x, y, LOW)
    m.lathe([(24, 0), (24, 2.4), (21, 4), (17, 4.4), (17, 0.4), (13, 0.4)], "DarkSteel", at, 56, 0.7)
    for k in range(10):
        t = 2 * math.pi * k / 10
        m.bolt(at.at(math.cos(t) * 21, math.sin(t) * 21, 3.2), 1.1)
    m.lathe([(10.5, 0), (10.5, 220)], "Stainless", at, 56, 0)
    for z, r, tall in ((96, 12.6, 7), (178, 12.6, 6), (212, 19, 8)):
        m.lathe([(10.5, z), (r, z), (r + 0.6, z + 0.6), (r + 0.6, z + tall - 0.6), (r, z + tall), (10.5, z + tall)], "DarkSteel", at, 56, 0.6)
    # Кутията с окуляра гледа към кърмата: наблюдателят стои с лице към носа.
    box = Frame((x, y, LOW + 146), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    m.box((0, 0, 0), (28, 40, 27), "PaintDoor", box, bevel=2.2, wear=0.7)
    m.box((0, 3, 15.5), (19, 14, 5), "DarkSteel", box, bevel=1.4)
    for side in (-1, 1):
        eye = box.at(side * 3.4, 4, 18)
        m.lathe([(2.7, 0), (2.7, 3), (3.3, 4.4), (3.5, 6.2), (2.7, 6.4), (2.2, 4.6), (2.0, 3.4)], "Rubber", eye, 28, 0)
        m.lathe([(2.0, 3.3), (0, 3.6)], "Clear_glass", eye, 20, 0)
        m.lathe([(2.6, 0), (2.6, 1.4), (1.9, 1.8), (0, 1.9)], "Brass", box.at(side * 8, -11, 13.5), 26, 0.4)
        # Дръжките са сгънати надолу.
        hinge = V((x, y + side * 17, LOW + 128))
        m.box(tuple(hinge + V((0, -side * 1.5, 2))), (6, 5, 8), "Steel", bevel=0.8)
        m.tube([hinge + V((0, 0, 1)), hinge + V((0, side * 3.4, -8)), hinge + V((0, side * 3.6, -14))], 1.5, "Steel", sides=16, bend=3, wear=0.5)
        m.tube([hinge + V((0, side * 3.6, -13)), hinge + V((0, side * 3.6, -28))], 2.2, "Bakelite", sides=20, wear=0)
    m.box((0, 14.5, 15), (16, 3, 1.4), "Leather", box, bevel=0.6, wear=0)
    dial(m, right_hand(box.at(0, -9.5, 13.6)), 5.2, bridge_layout.spot("compass"), "Bridge", 0)
    plaque(m, "periscope", right_hand(Frame((x + 13.6, y, LOW + 150), (0, 1, 0), (0, 0, 1), (1, 0, 0))), 18)
    m.tube([(x + 9, y + 13, LOW + 160), (x + 14, y + 17, LOW + 185), (x + 12, y + 14, LOW + 219)], 1.3, "Rubber", sides=10, bend=8, wear=0)
    return m


def chair():
    """Столът на капитана: въртящ се крак, дебела седалка, подлакътници. Нулата е на пода, гледа по +X."""
    m = Model("SM_Bridge_Chair")
    m.lathe([(27, 0), (27, 1.6), (24, 3), (9, 5.4), (7, 7)], "DarkSteel", FLOOR, 48, 0.7)
    for k in range(6):
        t = 2 * math.pi * k / 6
        m.bolt(FLOOR.at(math.cos(t) * 23, math.sin(t) * 23, 2.9), 1.1)
    m.lathe([(6.2, 6), (6.2, 30), (4.4, 31), (4.4, 46)], "Stainless", FLOOR, 32, 0)
    m.box((0, 0, 47), (36, 34, 3), "DarkSteel", bevel=0.8)

    def cushion(center, size, tilt, seams):
        # Издута тапицерия: заоблен правоъгълник с дебелина, която намалява към ръба, и шевове.
        a, b, thick = size
        frame = Frame(center).at(tilt=0)
        turn = math.radians(tilt)
        frame = Frame(center, (math.cos(turn), 0, math.sin(turn)), (0, 1, 0), (-math.sin(turn), 0, math.cos(turn)))
        n, k = 22, 22
        for way in (1, -1):
            P, N, U, F = [], [], [], []
            def h(u, v):
                edge = max(0.0, 1 - abs(u) ** 5) ** 0.5 * max(0.0, 1 - abs(v) ** 5) ** 0.5
                seam = min(1.0, min(abs(v - q) for q in seams) / 0.055) if seams else 1.0
                return way * thick / 2 * edge * (0.86 + 0.14 * seam ** 0.5)
            for i in range(n + 1):
                for j in range(k + 1):
                    u, v = 2 * i / n - 1, 2 * j / k - 1
                    P.append((u * a / 2, v * b / 2, h(u, v)))
                    e = 0.02
                    N.append(V((-(h(min(1, u + e), v) - h(max(-1, u - e), v)) / (2 * e * a / 2), -(h(u, min(1, v + e)) - h(u, max(-1, v - e))) / (2 * e * b / 2), way)).normalized())
                    U.append((u * a / 200, v * b / 200))
            for i in range(n):
                for j in range(k):
                    q = i * (k + 1) + j
                    F.append([q, q + 1, q + k + 2, q + k + 1])
            m.add(P, N, F, U, "SeatLeather", 0.0, frame)
    cushion((2, 0, 53.5), (50, 50, 13), 3, (-0.34, 0.34))
    cushion((-22, 0, 88), (62, 48, 12), 100, (-0.34, 0.34))
    cushion((-29.5, 0, 126), (19, 32, 9), 100, ())
    for side in (-1, 1):
        m.tube([(-20, side * 25, 47), (-20, side * 29, 52), (-20, side * 29, 71), (20, side * 29, 71), (20, side * 29, 52), (14, side * 22, 47)], 1.5, "Steel", sides=14, bend=5, wear=0.4)
        m.box((1, side * 29, 73.6), (40, 7.4, 4), "Leather", bevel=1.6, wear=0)
        m.tube([(-24, side * 10, 47), (-29, side * 10, 56), (-34, side * 10, 118)], 1.4, "Steel", sides=12, bend=8, wear=0.4)
    return m


def mug():
    """Емайлирана чаша с изстинало кафе. Нулата е на дъното."""
    m = Model("SM_Bridge_Mug")
    m.lathe([(0, 0), (3.7, 0), (4.1, 0.5), (4.1, 8.6), (4.35, 9.0), (4.1, 9.2), (3.85, 8.9), (3.85, 6.7)], "Enamel", FLOOR, 44, 0.8, smooth=50)
    m.lathe([(3.86, 6.7), (0, 6.7)], "Tea", FLOOR, 36, 0)
    m.lathe([(4.14, 7.6), (4.14, 8.3)], "EnamelBlue", FLOOR, 44, 0.3)
    m.tube([(3.9, 0, 7.4), (6.4, 0, 7.6), (7.0, 0, 4.8), (5.6, 0, 2.2), (3.9, 0, 2.0)], 0.5, "Enamel", sides=12, bend=1.6, wear=0.4)
    return m


def services():
    """Тръби, скари и кабели под тавана и по стените. Само за гледане."""
    m = Model("SM_Bridge_Services")
    x0, x1, half = ROOM
    for y, z, r, mat, joints in ((-half + 13, TOP - 13, 6, "PipeBlue", (2250, 2600)), (-half + 27, TOP - 10, 3.6, "PipeGreen", (2420,)), (half - 13, TOP - 13, 6, "PipeBrown", (2320, 2660)),
                                 (half - 27, TOP - 9, 3, "Copper", ()), (-34, TOP - 9, 3.4, "Galvanized", (2360, 2600))):
        m.tube([(x0, y, z), (x1, y, z)], r, mat, sides=22, wear=0.3)
        for x in joints:
            flange(m, ALONG_X.at(y, z, x), r, mat)
    valve(m, (2620, half - 13, TOP - 13), 6, "PipeBrown", (0, -0.6, -0.8))
    valve(m, (2640, -half + 13, TOP - 13), 6, "PipeBlue", (0, 0.6, -0.8))
    tray(m, x0 + 3, x1 - 3, -166, TOP - 14, 26, TOP - 1, 9)
    tray(m, x0 + 3, x1 - 3, 158, TOP - 14, 22, TOP - 1, 7)
    # Снопове от скарите към гърба на пулта и провиснали кабели между уредите.
    bx, by = HELM
    for k in range(9):
        y = by - 96 + k * 5
        # Зад лицето на пулта: пред надписа над екраните не минава нищо.
        m.tube([(2500 + k * 3, -172 + k * 2.4, TOP - 11), (bx - 5 + (k % 3) * 2, -166 + k * 2, TOP - 9), (bx - 5 + (k % 3) * 2, y, TOP - 5 - k % 2), (bx - 5 + (k % 3) * 2, y, LOW + BACK - 2)], RNG_CABLE[k % 4], CABLES[k % len(CABLES)], sides=9, bend=9, wear=0)
    for k, (a, b, sag) in enumerate((((2128, -168, TOP - 14), (2246, 60, TOP - 10), 16), ((2246, 96, TOP - 10), (2330, 156, TOP - 14), 11), ((2140, 156, TOP - 14), (2210, 216, LOW + 186), 8))):
        swag(m, a, b, sag, 1.2, CABLES[k])
        swag(m, V(a) + V((3, 2, 0)), V(b) + V((2, 3, 0)), sag * 1.35, 0.9, CABLES[k + 2])
    # Преградата към носа, зад пулта: кутии и табели до люка.
    bow = forward(x1)
    junction(m, bow.at(120, LOW + 150, 0.2), 34, 46, 11, 24)
    junction(m, bow.at(168, LOW + 146, 0.2), 26, 34, 9, 34)
    junction(m, bow.at(-168, LOW + 150, 0.2), 34, 46, 11, 24)
    plaque(m, "engines", right_hand(bow).at(-120 if right_hand(bow).a.y < 0 else 120, LOW + 118, 0.3), 26)
    # Табелата до люка към капсулата, на тавана, се чете от щурвала назад.
    plaque(m, "capsule", right_hand(aft(x0)).at(96 * right_hand(aft(x0)).a.y, LOW + 196, 0.4), 54)
    return m


RNG_CABLE = (1.1, 0.8, 1.4, 1.0)


# ------------------------------------------------------------------ Пултът

def console():
    """Пултът: плот с перило, изправен шкаф с двата екрана, цифровите прозорци, процепите на лостовете и стойката на щурвала. Свободно стои, затова има и гръб."""
    m = Model("SM_Helm_Console")
    half = HELM_WIDTH / 2
    front, sheet, top = FACE.at(c=66), FACE.at(c=HELM_WALL), Frame((0, 0, DESK), (0, -1, 0), (-1, 0, 0), (0, 0, 1))
    m.box((33, 0, 40), (64, HELM_WIDTH - 4, 80), "PaintGrey", bevel=1.4)
    m.box((34, 0, 4), (62, HELM_WIDTH - 8, 9), "DarkSteel", bevel=0.4)
    m.box((34, 0, DESK - 2.4), (68, HELM_WIDTH + 2, 2.6), "Steel", bevel=0.6, wear=0.8)
    m.box((34, 0, DESK - 0.7), (64, HELM_WIDTH - 4, 1.2), "Rubber", bevel=0.3, wear=0)
    for k in range(5):
        cell = front.at((k - 2) * 60, 30, -1)
        m.plate(rounded(56, 40, 2), 1.6, "PaintGrey", cell, bevel=0.5)
        if k in (0, 2, 4):
            louvers(m, cell.at(c=1.8), 42, 24)
        else:
            m.tube([(20, 11, 1.6), (20, 11, 5), (20, -2, 5), (20, -2, 1.6)], 0.7, "Steel", cell, 10, bend=1.6, wear=0.4)
    m.tube([(66, half - 6, 58), (75, half - 6, 58), (75, -half + 6, 58), (66, -half + 6, 58)], 1.7, "Steel", sides=14, bend=6, wear=0.5)
    m.box((HELM_WALL / 2 - 0.6, 0, (DESK + BACK) / 2), (HELM_WALL - 1.2, HELM_WIDTH - 2, BACK - DESK), "PaintGrey", bevel=1.4)
    for a in (-half + 4, -0.7, half - 4):
        for b in (92, 108, 190, 202):
            m.bolt(sheet.at(a, b, -1.1), 0.8)

    # Екранът с камерите и сонарът: дебели рамки с козирка.
    w, h = PICTURE[:2]
    for y, z, wide, tall, rim in ((SCREEN[0], SCREEN[1], w, h, 6.8), (SONAR[0], SONAR[1], SONAR[2], SONAR[2], 4.8)):
        frame = sheet.at(-y, z, -1.2)
        m.plate(rounded(wide + 2 * rim, tall + 11, 5), 6.6, "DarkSteel", frame, rounded(wide - 1, tall - 1, 2.5), bevel=1.0, margin=1.0)
        m.box((0, 0, 1.2), (wide + 1, tall + 1, 2), "Rubber", frame, bevel=0.1, wear=0)
        for a in (-1, 1):
            for b in (-1, 1):
                m.bolt(frame.at(a * (wide / 2 + rim / 2), b * (tall / 2 + 2.8), 6.6), 0.7)
        m.box((HELM_WALL + 8, y, z + tall / 2 + 5.0), (17, wide + 2 * rim, 1.1), "DarkSteel", bevel=0.4)
    plaque(m, "outside", sheet.at(-SCREEN[0], 99, -1.1), 34, 0.4)
    plaque(m, "sonar", sheet.at(-SONAR[0], 99, -1.1), 40, 0.4)
    m.plate(rounded(207, 15.4, 2), 2.0, "DarkSteel", sheet.at(0, 198, -1.2), rounded(200.4, 12.2, 1), bevel=0.4, margin=0.6)
    for z in (168, 147, 126):
        m.plate(rounded(67, 18.6, 1.5), 2.0, "DarkSteel", sheet.at(-READOUT, z, -1.2), rounded(62.4, 15.2, 1), bevel=0.4, margin=0.6)
    plaque(m, "distance", sheet.at(-READOUT, 182.2, -1.1), 46, 0.5)
    for k in range(7):
        pilot(m, sheet.at(-READOUT - 24 + 8 * k, 108, -1.0), ("PipeGreen", "Brass", "Red", "PipeGreen", "Brass", "PipeGreen", "Red")[k], 1.1)

    # Процепите на лостовете.
    def slot(place, name, width):
        at = top.at(-place[1], -place[0])
        m.plate(rounded(16, 48, 3), 1.0, "PaintDoor", at, bevel=0.4)
        m.plate(rounded(5.4, 38, 2.4), 1.8, "Rubber", at, bevel=0.5, wear=0)
        for a in (-1, 1):
            for b in (-1, 1):
                m.bolt(at.at(a * 6, b * 21.5, 1.0), 0.6)
        plaque(m, name, front.at(-place[1], DESK - 9, 2.2), width, 0.5)
    slot(SPEED, "speed_plate", 34)
    slot(LOCK, "lock", 40)
    # Делението до лоста за скорост лежи на плота.
    plaque(m, "telegraph", top.at(-SPEED[1] + 14.6, -SPEED[0], 0.05), 11.4, 0.3)
    m.plate(rounded(15, 15, 2), 1.0, "Steel", top.at(-CAMERA[1], -CAMERA[0]), bevel=0.4)
    plaque(m, "camera", front.at(-CAMERA[1], DESK - 8, 2.2), 34, 0.5)
    plaque(m, "wheel", front.at(-WHEEL[1], DESK - 8, 2.2), 34, 0.5)

    # Стойката на щурвала: наклонена колона и лагер.
    x, y, z, r = WHEEL
    m.box((28, y, DESK + 3), (22, 20, 6), "DarkSteel", bevel=1.4)
    m.tube([(28, y, DESK + 4), (34, y, z - 3), (x - 9, y, z)], 5.4, "PaintGrey", sides=28, bend=9, wear=0.5)
    m.lathe([(5.6, x - 12), (7.4, x - 11), (7.4, x - 5), (6.0, x - 4), (2.6, x - 3.6), (2.6, x)], "DarkSteel", ALONG_X.at(y, z, 0), 36, 0.6)

    # Разлято кафе, листове и молив до чашата.
    spill = [(0, 0, 0)] + [((5.6 + 1.7 * noise.noise(V((math.cos(t) * 1.4, math.sin(t) * 1.4, 4)))) * math.cos(t), (4.6 + 2.2 * noise.noise(V((math.cos(t), math.sin(t), 9)))) * math.sin(t), 0) for t in (2 * math.pi * k / 36 for k in range(36))]
    m.add(spill, [(0, 0, 1)] * 37, [[0, k + 1, (k + 1) % 36 + 1] for k in range(36)], [(p[0] / 100, p[1] / 100) for p in spill], "Tea", 0.0, FLOOR.at(43, 126, DESK + 0.02))
    for spin, dx, dy in ((14, 0, 0), (-9, 5, 3)):
        m.box((0, 0, 0.05 + 0.05 * (dx > 0)), (21, 15, 0.06), "Paper", FLOOR.at(44 + dx, 104 + dy, DESK - 0.02, spin), bevel=0.01, wear=0)
    m.tube([(49, 96, DESK + 0.6), (40, 108, DESK + 0.6)], 0.4, "PaintStripe", sides=6, wear=0)

    # Гърбът: вижда го всеки, който излиза от люка.
    rear = Frame((0, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    for k in range(4):
        cell = rear.at(-114 + 76 * k, 104, -0.9)
        m.plate(rounded(70, 176, 2), 1.4, "PaintGrey", cell, bevel=0.4)
        louvers(m, cell.at(0, 58, 1.5), 50, 26)
        for a in (-31, 31):
            for b in (-82, 0, 82):
                m.bolt(cell.at(a, b, 1.4), 0.8)
    return m


def wheel():
    """Щурвалът: дървен венец с радиус 19 см и дебелина като дръжките на лостовете, три спици, главина. Върти се около X, лицето е по +X."""
    m = Model("SM_Helm_Wheel")
    r = WHEEL[3]
    ring = [(0, r * math.cos(2 * math.pi * k / 72), r * math.sin(2 * math.pi * k / 72)) for k in range(72)]
    m.tube(ring, 1.7, "WoodDark", sides=20, closed=True, wear=0)
    for k in range(3):
        t = math.radians(90 + 120 * k)
        out = V((0, math.cos(t), math.sin(t)))
        m.tube([out * 3 + V((0.4, 0, 0)), out * 10 + V((1.2, 0, 0)), out * (r - 1.2)], 1.15, "Brass", sides=16, bend=4, wear=0.2)
        for side in (-1, 1):
            # Обков, където спицата хваща венеца.
            a = t + side * 0.13
            m.lathe([(1.85, -1.1), (1.85, 1.1)], "Brass", Frame((0, r * math.cos(a), r * math.sin(a)), (1, 0, 0), (0, math.cos(a), math.sin(a)), (0, -math.sin(a), math.cos(a))), 20, 0.3)
    m.lathe([(0, -3), (3.6, -3), (4.4, -1.6), (4.4, 1.2), (3.4, 2.6), (1.4, 3.4), (0, 3.5)], "Brass", FACE, 40, 0.3, smooth=40)
    # Белегът „направо“: стои горе, когато рулът е в средата.
    m.lathe([(2.0, -1.4), (2.0, 1.4)], "Red", Frame((0, 0, r), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 20, 0.2)
    return m


# ------------------------------------------------------------------ Отвън

def sea_floor():
    """Квадрат дъно, който се повтаря без шев: височината се повтаря точно през страната му. Нулата е в средата."""
    m = Model("SM_Sea_Floor")
    count, side = 60, FLOOR_TILE
    waves = [(MAT.randint(1, 7), MAT.randint(-7, 7), MAT.uniform(0, 6.3), MAT.uniform(0.5, 1.0)) for _ in range(16)]

    def height(x, y):
        # Само цели вълни в страната: левият ръб съвпада с десния.
        u, v = 2 * math.pi * x / side, 2 * math.pi * y / side
        return sum(9.0 * share / math.sqrt(a * a + b * b) ** 0.6 * math.sin(a * u + b * v + phase) for a, b, phase, share in waves)

    P, N, U, F = [], [], [], []
    for i in range(count + 1):
        for k in range(count + 1):
            x, y = side * (i / count - 0.5), side * (k / count - 0.5)
            P.append((x, y, height(x, y)))
            N.append(V((height(x - 20, y) - height(x + 20, y), height(x, y - 20) - height(x, y + 20), 40)).normalized())
            U.append((24 * i / count, 24 * k / count))
    row = count + 1
    for i in range(count):
        for k in range(count):
            a = i * row + k
            F.append([a, a + 1, a + row + 1, a + row])
    m.add(P, N, F, U, "Seabed", 0.0)
    # Камъните личат на движение: без тях дъното изглежда неподвижно.
    for k in range(150):
        r = 9 + 95 * MAT.random() ** 3
        x, y = MAT.uniform(-side / 2 + 130, side / 2 - 130), MAT.uniform(-side / 2 + 130, side / 2 - 130)
        stone(m, V((x, y, height(x, y) + r * 0.1)), r, k * 1.9, V((MAT.uniform(0.8, 1.3), MAT.uniform(0.7, 1.1), MAT.uniform(0.5, 0.8))), 8, 12)
    return m


def stone(m, at, r, seed, squash, rings, sides, rough=0.42):
    dots, uvs = [], []
    for i in range(rings + 1):
        for k in range(sides + 1):
            u, v = math.pi * i / rings, 2 * math.pi * (k % sides) / sides
            d = V((math.sin(u) * math.cos(v), math.sin(u) * math.sin(v), math.cos(u)))
            far = r * (1 + rough * noise.noise(d * 1.3 + V((seed, 0, 0))) + rough * 0.43 * noise.noise(d * 3.6 + V((0, seed, 0))))
            dots.append(V((d.x * squash.x, d.y * squash.y, d.z * squash.z)) * far)
            uvs.append((k / sides * r * 6.28 / 100, i / rings * r * 3.14 / 100))
    row = sides + 1
    faces = [[i * row + k, i * row + k + 1, (i + 1) * row + k + 1, (i + 1) * row + k] for i in range(rings) for k in range(sides)]
    normals = [V((0, 0, 0)) for _ in dots]
    for f in faces:
        n = (dots[f[2]] - dots[f[0]]).cross(dots[f[3]] - dots[f[1]])
        for i in f:
            normals[i] += n if n.dot(dots[f[0]] + dots[f[2]]) > 0 else -n
    for i in range(rings + 1):
        both = normals[i * row] + normals[i * row + sides]
        normals[i * row] = normals[i * row + sides] = both
    m.add([at + d for d in dots], [n.normalized() if n.length > 1e-6 else V((0, 0, 1)) for n in normals], faces, uvs, "Boulder", 0.0)


def cliff(number):
    """Напукана скала от дъното до над корпуса. На височината на корпуса никъде не излиза извън ROCK: там я усещат ударът и сонарът."""
    m = Model(f"SM_Sea_Cliff_{number}")
    seed, tall = 11.7 * number, (31, 38, 27)[number - 1]
    rings, sides, low = 120, 170, -31.0
    shape = ((low, 1.42), (-20, 1.18), (-11, 1.0), (12, 0.98), (tall * 0.62, 0.82), (tall * 0.86, 0.56), (tall, 0.0))

    def profile(h):
        for (h0, r0), (h1, r1) in zip(shape, shape[1:]):
            if h <= h1:
                t = (h - h0) / (h1 - h0)
                return r0 + (r1 - r0) * (t * t * (3 - 2 * t) if h1 < tall else t ** 1.8)
        return 0.0

    def radius(t, h):
        c, s_ = math.cos(t), math.sin(t)
        base = V((c * 1.9, s_ * 1.9, h / 10 + seed))
        # Вертикални пукнатини, пластове като стъпала, дребни ръбове.
        crack = 1 - abs(noise.noise(V((c * 3.4 + seed, s_ * 3.4, h / 26)))) * 2
        crack = max(0.0, crack - 0.62) / 0.38
        layer = (h / 5.2 + 0.9 * noise.noise(base * 0.7) + 8) % 1
        ledge = layer ** 3
        big = 0.5 + 0.5 * noise.noise(base * 0.8)
        fine = abs(noise.noise(V((c * 9, s_ * 9, h / 2.1 + seed)))) + 0.5 * abs(noise.noise(V((c * 21, s_ * 21, h / 0.9 + seed))))
        return max(0.0, profile(h)) * (1 - 0.13 * big - 0.12 * crack ** 2 - 0.055 * ledge - 0.06 * min(1, fine))

    P, U = [], []
    for i in range(rings + 1):
        h = low + (tall - low) * i / rings
        for k in range(sides + 1):
            t = 2 * math.pi * (k % sides) / sides
            r = radius(t, h) * ROCK
            P.append(V((r * math.cos(t), r * math.sin(t), h * 100)))
            # Четири картини около скалата: шевът съвпада.
            U.append((k / sides * 120, h))
    row = sides + 1
    N = []
    for i in range(rings + 1):
        for k in range(sides + 1):
            a, b = P[i * row + (k + 1) % sides], P[i * row + (k - 1) % sides]
            c, d = P[min(i + 1, rings) * row + k], P[max(i - 1, 0) * row + k]
            n = (a - b).cross(c - d)
            N.append(n.normalized() if n.length > 1e-3 else V((0, 0, 1)))
    F = [[i * row + k, i * row + k + 1, (i + 1) * row + k + 1, (i + 1) * row + k] for i in range(rings) for k in range(sides)]
    m.add(P, N, F, U, "Cliff", 0.0)
    return m


def fin(m, root, way, lead, chords, span, thick, mat="HullTile"):
    """Плосък стабилизатор. root: началото по X и радиусът от оста, way: посоката навън, chords: дължината в корена и на върха."""
    x, start = root
    rows, steps = 10, 14
    across = V((1, 0, 0)).cross(way)
    P, N, U, F = [], [], [], []
    for i in range(rows + 1):
        q = i / rows
        long = chords[0] + (chords[1] - chords[0]) * q
        for k in range(2 * steps + 1):
            t = math.pi * (k / steps)
            u, side = (1 - math.cos(t)) / 2, 1 if k <= steps else -1
            half = thick * (1 - 0.35 * q) * 1.9 * math.sqrt(max(0.0, u)) * (1 - u) ** 0.8
            P.append(V((x - lead * q - long * u, 0, HULL_AXIS)) + way * (start + span * q) + across * half * side)
            N.append((across * side + V((0.8 - u, 0, 0)) * 0.6).normalized())
            U.append(((x - lead * q - long * u) / 100, (start + span * q) / 100))
    row = 2 * steps + 1
    F = [[i * row + k, i * row + k + 1, (i + 1) * row + k + 1, (i + 1) * row + k] for i in range(rows) for k in range(2 * steps)]
    m.add(P, N, F, U, mat, 0.0)
    tip = P[rows * row:]
    m.add(tip, [way] * row, [[k, k + 1, 2 * steps - k - 1, 2 * steps - k] for k in range(steps - 1)] + [[steps - 1, steps, steps + 1]], [(p.x / 100, p.y / 100) for p in tip], mat, 0.0)


def tail():
    """Неподвижните стабилизатори на кърмата и обтекателят пред винта."""
    m = Model("SM_Outer_Tail")
    for way, span in ((V((0, 1, 0)), 520), (V((0, -1, 0)), 520), (V((0, 0, 1)), 330), (V((0, 0, -1)), 330)):
        fin(m, (-4060, 330), way, 90, (330, 230), span, 17)
    return m


def rudder():
    """Рулът: горната и долната подвижна плоскост. Нулата е на оста му, по X -4400."""
    m = Model("SM_Outer_Rudder")
    shift = Model("shift")
    for way in (V((0, 0, 1)), V((0, 0, -1))):
        fin(shift, (-4392, 250), way, 24, (190, 150), 420, 15)
    m.add([p - V((-4400, 0, HULL_AXIS)) for p in shift.points], shift.normals, shift.faces, shift.uvs, "HullTile", 0.0)
    return m


def propeller():
    """Винтът: главина с обтекател и седем извити като сърп лопатки. Върти се около X."""
    m = Model("SM_Outer_Propeller")
    m.lathe([(0, -120), (14, -112), (32, -88), (46, -52), (52, -10), (54, 40), (50, 62), (0, 62)], "Brass", ALONG_X, 56, 0.2, smooth=60)
    rows, steps = 18, 12
    for k in range(7):
        t0 = 2 * math.pi * k / 7
        P, N, F, U = [], [], [], []
        for i in range(rows + 1):
            q = i / rows
            r = 46 + (PROPELLER - 46) * q
            # Сърпът: краят изостава от корена.
            back = math.radians(46) * q ** 1.7
            chord = (92 + 60 * math.sin(math.pi * q ** 0.8)) * (1 - q ** 7) ** 0.5
            pitch = math.atan2(300, 2 * math.pi * r / 2.2)
            for n in range(2 * steps + 1):
                a = math.pi * n / steps
                u, side = (1 - math.cos(a)) / 2 - 0.5, 1 if n <= steps else -1
                thick = 7.5 * (1 - 0.8 * q) * math.sqrt(max(0.0, 1 - (2 * u) ** 2))
                along, off = u * chord, side * thick / 2 + 5 * (1 - 4 * u * u)
                angle = t0 - back + (along * math.cos(pitch) - off * math.sin(pitch)) / r
                x = along * math.sin(pitch) + off * math.cos(pitch) - 26 * q
                out = V((0, math.cos(angle), math.sin(angle)))
                tangent = V((0, -math.sin(angle), math.cos(angle)))
                P.append(out * r + V((x, 0, 0)))
                N.append((V((math.cos(pitch), 0, 0)) - tangent * math.sin(pitch)) * side)
                U.append((r / 60, u * chord / 60))
        row = 2 * steps + 1
        F = [[i * row + n, i * row + n + 1, (i + 1) * row + n + 1, (i + 1) * row + n] for i in range(rows) for n in range(2 * steps)]
        m.add(P, N, F, U, "Brass", 0.0)
    return m


def build_bridge():
    noise.seed_set(7)
    MAT.seed(8)
    return [*room(), *racks(), periscope(), chair(), mug(), services(), console(), wheel(), sea_floor(), *(cliff(k + 1) for k in range(ROCKS)), tail(), rudder(), propeller()]
