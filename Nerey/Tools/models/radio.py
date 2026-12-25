"""Загадка 4: обвивката на радиорубката и входа на реактора, направо в координатите на нивото, и двата предмета от нея.

Апаратите и мебелите засега са прости кутии: виж build_radio_room в build_prototype.py и конструкторите в C++.
"""
from room import ceiling, hull_side, rib
from shapes import Frame, Model, rounded

# Стените с врати са на X = 2086 и X = 2426, а отсекът е между тях. След втората започва реакторът.
X0, X1 = 2100, 2426
HALF, CURVE = 120, 50
REACTOR_X0, REACTOR_X1 = X1 + 14, 2740
FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))


def floor(name, x0, x1, half):
    """Гумени плочи и праг под вратата откъм началото."""
    m = Model(name)
    m.box(((x0 - 14 + x1) / 2, 0, -9), (x1 - x0 + 14, 2 * half + 20, 12), "DarkSteel", bevel=0.1)
    rows, columns = round((x1 - x0) / 100), round(2 * half / 100)
    long, wide = (x1 - x0) / rows, 2 * half / columns
    for i in range(rows):
        for j in range(columns):
            m.box((x0 + long * (i + 0.5), -half + wide * (j + 0.5), -1.5), (long - 0.7, wide - 0.7, 3), "RubberMat", bevel=0.35)
    m.box((x0 - 7, 0, -1.6), (16, 104, 3), "DarkSteel", bevel=0.3)
    return m


def shell(name, x0, x1, half, curve, ribs):
    return [hull_side(f"SM_{name}_Left", -1, x0, x1, half, curve), hull_side(f"SM_{name}_Right", 1, x0, x1, half, curve),
            ceiling(f"SM_{name}_Ceiling", x0, x1, half - curve), rib(f"SM_{name}_Ribs", ribs, half, curve), floor(f"SM_{name}_Floor", x0, x1, half)]


def reactor_end():
    """Челната стена зад входа на реактора: дотук стига играта засега."""
    m = Model("SM_Reactor_End")
    m.box((REACTOR_X1 + 4, 0, 120), (8, 320, 260), "PaintUpper", bevel=0.1, wear=0)
    m.box((REACTOR_X1 - 0.2, 0, 52), (0.6, 300, 104), "PaintLower", bevel=0.1, wear=0)
    m.box((REACTOR_X1 - 0.3, 0, 105.5), (0.6, 300, 3), "PaintStripe", bevel=0.1, wear=0.3)
    return m


def tape():
    """Ролка с магнитна лента, с лице по +X."""
    m = Model("SM_Tape")
    m.lathe([(2.2, -0.6), (8.6, -0.6), (8.6, -0.45), (2.2, -0.45)], "Stainless", FACE, 48, 0)
    m.lathe([(2.0, -0.45), (6.6, -0.45), (6.6, 0.45), (2.0, 0.45)], "Tea", FACE, 48, 0)
    m.lathe([(2.2, 0.45), (8.6, 0.45), (8.6, 0.6), (2.2, 0.6)], "Stainless", FACE, 48, 0)
    m.lathe([(0.5, -0.6), (2.6, -0.6), (2.6, 0.8), (0.5, 0.8)], "Bakelite", FACE, 32, 0)
    # Етикет на главината
    m.box((0, 4.6, 0.68), (7.5, 2.6, 0.1), "Paper", FACE, bevel=0.02, wear=0)
    return m


def telegram():
    """Бланка с няколко лепени ленти текст. Самият текст се чете на екрана."""
    m = Model("SM_Telegram")
    m.plate(rounded(20, 14, 0.2), 0.08, "Paper", FACE, bevel=0.02, margin=0.1, wear=0)
    m.box((0, 5.2, 0.1), (17, 0.5, 0.05), "Red", FACE, bevel=0.01, wear=0)
    for k, width in enumerate((16, 13.5, 11)):
        m.box((-(16 - width) / 2, 2.2 - k * 2.6, 0.12), (width, 1.5, 0.05), "Sheet", FACE, bevel=0.01, wear=0)
        m.box((-(16 - width) / 2, 2.2 - k * 2.6, 0.15), (width - 1, 0.45, 0.03), "Rubber", FACE, bevel=0.01, wear=0)
    return m


def build_radio():
    return [*shell("Radio", X0, X1, HALF, CURVE, (2150,)), *shell("Reactor", REACTOR_X0, REACTOR_X1, 150, 60, (2510, 2660)), reactor_end(), tape(), telegram()]
