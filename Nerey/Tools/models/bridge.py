"""Мостикът (загадка 8) с прости форми и новите части отвън: парче дъно, скала и винт. Мерките са в bridge_layout.py.

Стаята е направо в координатите на нивото, а частите отвън са в осите на OuterSea.cpp.
"""
import math
import random

from mathutils import noise

from bridge_layout import CAPSULE, CAPSULE_HOLE, CAPSULE_ROOM, FLOOR_TILE, LOW, PROPELLER, ROCK, ROOM, TOP
from ballast_layout import BRIDGE, BRIDGE_HOLE
from passage import aft, deck, forward, panel, port, roof, starboard
from room import ALONG_X
from shapes import FLOOR, Frame, Model, V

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


def cliff():
    """Скалата от сонара, засега проста форма. На височината на корпуса е кръг с радиус ROCK: там я усеща ударът."""
    m = Model("SM_Sea_Cliff")
    stone(m, V((0, 0, 0)), ROCK, 3.0, V((1, 1, 1)), 24, 36, 0.10)
    return m


def propeller():
    """Винтът: главина и седем прости лопатки. Върти се около X."""
    m = Model("SM_Outer_Propeller")
    m.lathe([(0, -70), (30, -60), (52, -20), (56, 40), (50, 60), (0, 60)], "Brass", ALONG_X, 40, 0.2, smooth=50)
    for k in range(7):
        t = 2 * math.pi * k / 7
        out, across = V((0, math.cos(t), math.sin(t))), V((0, -math.sin(t), math.cos(t)))
        P, N, F, U = [], [], [], []
        for i in range(9):
            share = i / 8
            far = 40 + (PROPELLER - 40) * share
            wide = 34 + 64 * math.sin(math.pi * min(1, 0.18 + share * 0.86)) ** 0.8
            pitch = math.radians(62 - 34 * share)
            along = V((math.cos(pitch), 0, 0)) + across * math.sin(pitch)
            for way in (-1, 1):
                P.append(out * far + across * (30 * share * share) + along * (wide * way * 0.5))
                U.append((far / 100, way * wide / 200))
            N += [across.cross(out).normalized() * 0.5 + across * 0.5] * 2
        F = [[2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2] for i in range(8)]
        for way in (1, -1):
            m.add([p + (across * 1.5 * way) for p in P], [(n * way).normalized() for n in N], F, U, "Brass", 0.0)
    return m


def build_bridge():
    noise.seed_set(7)
    MAT.seed(8)
    return [*room(), sea_floor(), cliff(), propeller()]
