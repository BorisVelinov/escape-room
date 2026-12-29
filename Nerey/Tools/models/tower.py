"""Загадка 9: кулата с площадката, капсулата и двата прозрачни листа. Мерките са в tower_layout.py, линиите на плана в plan_signs.py.

Площадката е направо в координатите на нивото, капсулата е в осите на EscapeCapsule.cpp. Етап А: прости форми.
"""
import math

from bridge_layout import CAPSULE as WELL
from bridge_layout import CAPSULE_HOLE
from shapes import Frame, Model, rounded
from tower_layout import HALF, HATCH_HOLE, HATCH_UP, HATCHES, HIGH, LANDING, LOW, SHEET, SHEET_GRIP, SHELF, SKIN, SLOPE, TOP, WINDOW

FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))


def around(x0, x1, half, hole, r):
    hx, hy = hole
    return (x0, hx - r, -half, half), (hx + r, x1, -half, half), (hx - r, hx + r, -half, hy - r), (hx - r, hx + r, hy + r, half)


def circle(radius, center):
    """Кръгъл отвор за plate()."""
    return rounded(radius * 2, radius * 2, radius - 0.01, center, 12)


def landing():
    x0, x1, half = LANDING
    m = Model("SM_Tower_Landing")
    for a, b, c, d in around(x0, x1, half, WELL, CAPSULE_HOLE):
        m.box(((a + b) / 2, (c + d) / 2, LOW - 2), (b - a, d - c, 4), "DarkSteel", bevel=0.1, wear=0)
    m.box(((x0 + x1) / 2, 0, TOP + 3), (x1 - x0 + 2 * SKIN, 2 * half + 2 * SKIN, 6), "PaintGrey", bevel=0.1, wear=0)
    m.box((x0 - SKIN / 2, 0, (LOW + TOP) / 2), (SKIN, 2 * half + 2 * SKIN, TOP - LOW), "PaintGrey", bevel=0.1, wear=0)
    for side in (-1, 1):
        m.box(((x0 + x1) / 2, side * (half + SKIN / 2), (LOW + TOP) / 2), (x1 - x0, SKIN, TOP - LOW), "PaintGrey", bevel=0.1, wear=0)
    # Стената към капсулата има кръгъл отвор зад люк 4.
    _, y, _ = HATCHES[4]
    wall = Frame((x1 + SKIN, 0, (LOW + TOP) / 2), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    m.plate(rounded(2 * half, TOP - LOW, 0.2), SKIN, "PaintGrey", wall, circle(HATCH_HOLE, (y, LOW + HATCH_UP - (LOW + TOP) / 2)), bevel=0.05, wear=0, margin=0.5)
    sx, sy, up = SHELF
    m.box((sx + 14, sy, LOW + up - 1.5), (28, 38, 3), "Steel", bevel=0.4, wear=0)
    return m


def shell():
    """Капсулата отвътре: под, стени, наклонена стена с големия илюминатор."""
    hx, hy = HALF
    foot, rise = SLOPE
    m = Model("SM_Capsule_Shell")
    m.box(((foot - hx) / 2, 0, -2), (foot + hx, 2 * hy, 4), "DarkSteel", bevel=0.1, wear=0)
    m.box((0, 0, HIGH + 2), (2 * hx + 8, 2 * hy + 8, 4), "PaintUpper", bevel=0.1, wear=0)
    for side in (-1, 1):
        m.box((0, side * (hy + 2), HIGH / 2), (2 * hx + 8, 4, HIGH), "PaintUpper", bevel=0.1, wear=0)
    m.box((hx + 2, 0, (rise + HIGH) / 2), (4, 2 * hy, HIGH - rise), "PaintUpper", bevel=0.1, wear=0)
    aft = Frame((-hx - 4, 0, HIGH / 2), (0, 1, 0), (0, 0, 1), (1, 0, 0))
    # Капсулата е в средата на кулата, а люкът е на Y = -40.
    m.plate(rounded(2 * hy, HIGH, 0.2), 4, "PaintUpper", aft, circle(HATCH_HOLE, (HATCHES[4][1], LOW + HATCH_UP - 535 - HIGH / 2)), bevel=0.05, wear=0, margin=0.5)
    length = math.hypot(hx - foot, rise)
    s = math.sqrt(0.5)
    slope = Frame(((hx + foot) / 2 + 6 * s, 0, rise / 2 - 6 * s), (0, -1, 0), (s, 0, s), (-s, 0, s))
    m.plate(rounded(2 * hy, length + 8, 0.2), 6, "PaintUpper", slope, circle(WINDOW, (0, 0)), bevel=0.05, wear=0, margin=0.5)
    m.lathe([(WINDOW - 1, 5), (WINDOW - 1, 9), (WINDOW + 7, 9), (WINDOW + 8, 6)], "Steel", slope, 64, 0, smooth=30)
    for k in range(16):
        t = 2 * math.pi * k / 16
        m.bolt(slope.at((WINDOW + 3.5) * math.cos(t), (WINDOW + 3.5) * math.sin(t), 9), 1.5)
    return m


def sheet(number):
    """Прозрачен лист с линии. Гледа по +X, нулата е там, където го държи ръката."""
    m = Model(f"SM_Plan_{number}")
    m.picture(SHEET, SHEET, (0, 0, 1, 1), f"Plan{number}_glass", FACE.at(b=SHEET_GRIP))
    return m


def build_tower():
    return [landing(), shell(), sheet(1), sheet(2)]
