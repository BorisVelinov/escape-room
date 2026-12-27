"""Старият телефон със счупен екран, картата за реактора, втората лента и ключалката с букви до вратата на реактора.

Предметите са с лице по +X, както ги очаква ItemPickup. Ключалката е в осите на ReactorLock.cpp.
"""
import math

from access_layout import ARROWS, CLEAR, COLUMNS, FIRST_KEY, KEY, KEY_STEP, KEYS, MENU, PHONE, spot
from radio import reel
from shapes import V, Frame, Model, rounded

FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))


def silhouette(shrink=0.0):
    """Контурът на телефона: леко стеснен в средата, по-заоблен долу."""
    w, h = PHONE[0] / 2 - shrink, PHONE[1] / 2 - shrink
    points = []
    for k in range(96):
        t = 2 * math.pi * k / 96
        c, s = math.cos(t), math.sin(t)
        power = 0.36 if s < 0 else 0.42
        x, y = math.copysign(abs(c) ** power, c) * w, math.copysign(abs(s) ** power, s) * h
        points.append((x * (1 - 0.05 * math.exp(-((y - 0.2) / 2.2) ** 2)), y))
    return points


def flat_uv(x, y):
    l, t, r, b = spot("phone")
    return l + (r - l) * (x / PHONE[0] + 0.5), 1 - (t + (b - t) * (0.5 - y / PHONE[1]))


def dome(m, center, axes, spin, low, high):
    """Изпъкнало копче, чието лице взима рисунката право отгоре."""
    cos, sin = math.cos(math.radians(spin)), math.sin(math.radians(spin))
    P, N, U, F = [], [], [], []
    rings, around = ((1.0, low), (1.0, high - 0.05), (0.9, high), (0.5, high + 0.03), (0.0, high + 0.035)), 32
    for ring, (share, c) in enumerate(rings):
        for k in range(around):
            t = 2 * math.pi * k / around
            a, b = math.cos(t) * axes[0] * share, math.sin(t) * axes[1] * share
            x, y = center[0] + a * cos - b * sin, center[1] + a * sin + b * cos
            out = V((math.cos(t) * cos - math.sin(t) * sin, math.cos(t) * sin + math.sin(t) * cos, 0))
            P.append((x, y, c))
            N.append(tuple(out + V((0, 0, (0.0, 0.8, 4.0, 9.0, 99.0)[ring]))))
            U.append(flat_uv(x, y))
    for ring in range(len(rings) - 1):
        for k in range(around):
            n = (k + 1) % around
            F.append([ring * around + k, ring * around + n, (ring + 1) * around + n, (ring + 1) * around + k])
    m.add(P, N, F, U, "Access", 0.0, FACE)


def phone():
    m = Model("SM_Phone")
    # Гръб, кант и леко изпъкнало лице. Лицето е с рисунката.
    m.plate(silhouette, 0.7, "PhoneShell", FACE.at(c=-1.1), bevel=0.35, margin=0.2, wear=0)
    m.plate(silhouette, 0.9, "PhoneShell", FACE.at(c=-0.45), bevel=0.12, margin=0.1, wear=0)
    P, N, U, F = [], [], [], []
    rings, count = (0.04, 0.22, 0.7, 1.5), 96
    for ring, shrink in enumerate(rings):
        for x, y in silhouette(shrink):
            P.append((x, y, 0.45 + 0.1 * math.sqrt(ring / (len(rings) - 1))))
            N.append((x * 0.12 * (1.6 - ring * 0.4), y * 0.05 * (1.6 - ring * 0.4), 1))
            U.append(flat_uv(x, y))
    for ring in range(len(rings) - 1):
        for k in range(count):
            n = (k + 1) % count
            F.append([ring * count + k, ring * count + n, (ring + 1) * count + n, (ring + 1) * count + k])
    # Средата е ветрило от една точка: така посоката на всяко парче е сигурна.
    P.append((0, 0, 0.555))
    N.append((0, 0, 1))
    U.append(flat_uv(0, 0))
    F += [[(len(rings) - 1) * count + k, (len(rings) - 1) * count + (k + 1) % count, len(P) - 1] for k in range(count)]
    m.add(P, N, F, U, "Access", 0.0, FACE)
    for _, _, x, y, spin in KEYS:
        dome(m, (x, y), KEY, spin, 0.4, 0.68)
    dome(m, MENU[:2], MENU[2:], 0, 0.4, 0.68)
    for x, y in (CLEAR, ARROWS):
        dome(m, (x, y), (0.5, 0.36), 0, 0.4, 0.66)
    # Копчето отгоре.
    m.box((0, PHONE[1] / 2, -0.2), (1.1, 0.16, 0.4), "Rubber", FACE, bevel=0.06, wear=0)
    return m


def card():
    m = Model("SM_Reactor_Card")
    m.plate(rounded(8.6, 5.4, 0.35), 0.2, "Ceramic", FACE.at(c=-0.1), bevel=0.05, wear=0)
    m.picture(8.4, 5.25, spot("card"), "Access", FACE.at(c=0.21))
    return m


def second_tape():
    m = reel("SM_Tape_2", 7.6)
    m.box((0, 4.9, 0.66), (8.4, 2.8, 0.08), "Paper", FACE, bevel=0.02, wear=0)
    m.picture(8.2, 2.73, spot("tape"), "Access", FACE.at(0, 4.9, 0.72))
    return m


def lock():
    body, key, reader = Model("SM_Reactor_Lock"), Model("SM_Reactor_Lock_Key"), Model("SM_Reactor_Lock_Reader")
    body.box((0, 0, 1), (54, 70, 2), "DarkSteel", FACE, bevel=0.4)
    body.box((0, 0, 2.6), (48, 60, 4.4), "PaintGrey", FACE, bevel=0.9)
    # Екранът е в рамка с козирка.
    body.plate(rounded(44, 18, 1.8, (0, 18)), 1.5, "Bakelite", FACE.at(c=4.6), rounded(38.4, 13.4, 0.8, (0, 18)), bevel=0.4, margin=0.6, wear=0)
    body.box((0, 28, 6.6), (45, 1.2, 5), "PaintGrey", FACE, bevel=0.4)
    middle = (0, FIRST_KEY[1] - 1.5 * KEY_STEP)
    body.plate(rounded(COLUMNS * KEY_STEP + 1.4, 4 * KEY_STEP + 1.4, 1.2, middle), 0.4, "Gunmetal", FACE.at(c=4.75), bevel=0.12, wear=0)
    for a in (-1, 1):
        for b in (-1, 1):
            body.bolt(FACE.at(a * 25.4, b * 33, 2), 0.8)
            body.lathe([(0.7, 0), (0.6, 0.3), (0, 0.35)], "Steel", FACE.at(a * 22.6, b * 28.4 - (0 if b < 0 else 2), 4.8), 10, 0.3)
    body.lathe([(3.2, 0), (3.2, 0.8), (2.5, 1.0), (2.5, 0.3)], "Steel", FACE.at(16.5, -23.4, 4.8), 24, 0.4)
    # Табелата над ключалката и кабелът към вратата.
    body.box((0, 43, 0.4), (49, 13, 0.8), "Steel", FACE, bevel=0.15, wear=0.4)
    body.picture(48, 12, spot("sign"), "Access", FACE.at(0, 43, 0.92))
    for a, r in ((-15, 1.6), (-9, 1.2)):
        body.tube([(a, -29, 3), (a, -40, 3), (a - 2, -48, 1.8), (a - 2, -128, 1.8)], r, "Galvanized", FACE, 12, bend=5, wear=0.2)
        body.lathe([(r + 0.2, 0), (r + 1.3, 0), (r + 1.3, 1.8), (r, 3.4)], "Brass", Frame(FACE.point((a, -29.6, 3)), FACE.a, FACE.c, -FACE.b), 6, 0.6, smooth=1)

    key.box((0, 0, 0), (5.0, 5.0, 1.4), "Bakelite", FACE, bevel=0.4, wear=0)
    reader.box((0, 0, 0), (26, 8, 5), "PaintDoor", FACE, bevel=0.8)
    reader.box((0, 0.6, 2.5), (20, 1.1, 0.5), "Rubber", FACE, bevel=0.1, wear=0)
    for a in (-11, 11):
        reader.lathe([(0.6, 0), (0.5, 0.25), (0, 0.3)], "Steel", FACE.at(a, -2.4, 2.4), 10, 0.3)
    for k in range(3):
        reader.box((-3 + 3 * k, -2.3, 2.5), (1.6, 0.5, 0.3), "Enamel", FACE.at(), bevel=0.05, wear=0)
    return [body, key, reader]


def build_access():
    return [phone(), card(), second_tape(), *lock()]
