"""Загадка 4: радиорубката и входът на реактора.

Обвивката и мебелите са направо в координатите на нивото. Апаратите са с местна нула на гърба и гледат по +X, както ги очаква C++.
Надписите са в radio_signs.py.
"""
import math

from cabin import wall_frame
from cabinets import RADIO_DESK
from radio_layout import spot
from room import ALONG_X, carcass, ceiling, flange, gauge, hull_side, rib
from shapes import RNG, V, Frame, Model, rounded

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


# ------------------------------------------------------------------ Дребни части

def knob(m, frame, radius, tall=2.2, mat="Bakelite"):
    """Копче с набраздена стена и бяла чертичка нагоре."""
    m.lathe([(radius * 1.12, 0), (radius * 1.12, 0.4), (radius, 0.6), (radius * 0.94, tall - 0.3), (radius * 0.84, tall), (0, tall)], mat, frame, 32, 0.1)
    for k in range(18):
        a = 2 * math.pi * k / 18
        m.box((math.cos(a) * radius * 0.96, math.sin(a) * radius * 0.96, tall / 2 + 0.2), (radius * 0.12, radius * 0.12, tall - 0.7), mat, frame, bevel=0.03, wear=0)
    m.box((0, radius * 0.5, tall + 0.02), (radius * 0.13, radius * 0.75, 0.08), "Enamel", frame, bevel=0.02, wear=0)


def toggle(m, frame):
    m.lathe([(1.0, 0), (1.0, 0.5), (0.7, 0.6), (0.7, 1), (0, 1)], "Steel", frame, 6, 0.3, smooth=1)
    m.lathe([(0.25, 0.8), (0.36, 2.8), (0.2, 3.1), (0, 3.15)], "Chrome", frame.at(tilt=-24), 12, 0)


def grip(m, frame, length):
    """Дръжка на апарат, по оста b."""
    for s in (-1, 1):
        m.lathe([(1.1, 0), (1.1, 0.4), (0.7, 0.6)], "Steel", frame.at(b=s * length / 2), 14, 0.4)
    m.tube([(0, -length / 2, 0), (0, -length / 2, 3.4), (0, length / 2, 3.4), (0, length / 2, 0)], 0.55, "Steel", frame, 12, bend=1.4, wear=0.3)


def picture(m, name, frame, width, height):
    m.picture(width, height, spot(name), "Radio", frame)


def shell_box(m, width, height, depth, mat):
    """Кутия на апарат: заоблена, с рамка около лицето. Долният ръб е на нулата."""
    m.box((depth / 2 - 0.4, 0, height / 2 + 0.6), (depth - 0.8, width, height - 1.2), mat, bevel=0.9)
    front = FACE.at(0, height / 2 + 0.6, depth - 1.2)
    m.plate(rounded(width, height - 1.2, 1.4), 1.2, mat, front, rounded(width - 2.2, height - 3.4, 0.8), bevel=0.35, margin=0.4)
    for a in (-1, 1):
        for c in (3, depth - 3):
            m.lathe([(1.5, 0), (1.3, 0.7), (1.3, 1.2)], "Rubber", Frame((c, a * (width / 2 - 3), 0)), 16, 0)


# ------------------------------------------------------------------ Магнетофон. Местата са от TapeRecorder.cpp.

def recorder():
    m = Model("SM_Recorder")
    shell_box(m, 48, 44, 22, "SafePaint")
    m.plate(rounded(45, 23.4, 0.8, (0, 30.2)), 0.5, "Stainless", FACE.at(c=21), bevel=0.15, wear=0)
    picture(m, "recorder", FACE.at(0, 9.5, 21.65), 44, 16)
    # Глави и водачи на лентата между двете ролки
    m.box((0, 20.2, 22.2), (9, 2.6, 2.2), "Gunmetal", FACE, bevel=0.35, wear=0)
    m.box((0, 21.3, 22.8), (5, 0.6, 1.4), "Chrome", FACE, bevel=0.15, wear=0)
    for a in (-7.4, 7.4):
        m.lathe([(0.8, 0), (0.8, 2.4), (1.1, 2.5), (1.1, 2.9), (0, 2.9)], "Chrome", FACE.at(a, 20.4, 21.4), 18, 0)
    picture(m, "recorder_name", FACE.at(0, 40.4, 21.56), 10.5, 1.75)
    for a in (-1, 1):
        for b in (19.6, 40.6):
            m.lathe([(0.5, 0), (0.45, 0.2), (0, 0.24)], "Steel", FACE.at(a * 21.6, b, 21.5), 10, 0.2)
    # Дръжка отгоре, решетка за топлината и захранващ кабел
    m.tube([(11, -9, 43), (11, -9, 46.4), (11, 9, 46.4), (11, 9, 43)], 0.8, "Rubber", bend=2, sides=14)
    for k in range(7):
        for a in (-24.05, 24.05):
            m.box((5 + k * 1.8, a, 30), (0.8, 0.3, 10), "Rubber", bevel=0.05, wear=0)
    m.tube([(1, 12, 6), (-0.5, 12, 6), (-0.6, 17, 1), (-0.6, 25, 0.6), (2, 32, 0.6)], 0.5, "Rubber", bend=2, sides=10)
    return m


def reel(name, pack):
    """Ролка с три спици. Въртенето се вижда по отворите."""
    m = Model(name)
    for c in (-0.55, 0.45):
        m.lathe([(8.4, c), (10, c), (10, c + 0.12), (8.4, c + 0.12), (8.4, c)], "Stainless", FACE, 56, 0, smooth=20)
        for k in range(3):
            m.box((0, 5.6, c + 0.06), (3.2, 6.4, 0.12), "Stainless", FACE.at(spin=120 * k), bevel=0.03, wear=0)
    m.lathe([(2.6, -0.42), (pack, -0.42), (pack, 0.42), (2.6, 0.42)], "Tea", FACE, 56, 0, smooth=20)
    m.lathe([(0.9, -0.6), (2.8, -0.6), (2.8, 0.75), (2.4, 0.85), (0.9, 0.85)], "Enamel", FACE, 36, 0, smooth=20)
    return m


def tape_path():
    """Лентата между ролките. Вижда се заедно с тях."""
    m = Model("SM_Recorder_Tape")
    for s in (-1, 1):
        a, b = V((s * 17.4, 25.6, 0)), V((s * 7.4, 19.5, 0))
        middle, along = (a + b) / 2, (b - a)
        m.box((0, 0, 23), (along.length, 0.06, 0.65), "Tea", FACE.at(middle.x, middle.y, 0, spin=math.degrees(math.atan2(along.y, along.x))), bevel=0.01, wear=0)
    m.box((0, 21.7, 23), (14.8, 0.06, 0.65), "Tea", FACE, bevel=0.01, wear=0)
    return m


def recorder_parts():
    spindle, button, dial = Model("SM_Recorder_Spindle"), Model("SM_Recorder_Button"), Model("SM_Recorder_Knob")
    spindle.lathe([(0.8, -1.6), (0.8, 1.3), (0.5, 1.7), (0, 1.7)], "Chrome", FACE, 6, 0, smooth=1)
    button.box((0, 0, 0), (7, 5, 2.4), "Red", FACE, bevel=0.5, wear=0.15)
    button.box((0, 0.4, 1.2), (5, 1.1, 0.16), "Enamel", FACE, bevel=0.05, wear=0)
    # Ниско копче със стрелка, която лежи върху панела и стига до чертичките: така и отгоре се вижда точно коя цифра сочи.
    knob(dial, FACE, 2.7, 1.3)
    dial.plate(lambda s: [(-0.95 + s, 1.5), (0.95 - s, 1.5), (0.14, 4.7 - s), (-0.14, 4.7 - s)], 0.3, "Enamel", FACE, bevel=0.05, margin=0.05, wear=0)
    return [spindle, button, dial]


def tape():
    """Същата ролка като предмет, с етикет на ръка. С лице по +X."""
    m = reel("SM_Tape", 7.6)
    m.box((0, 4.9, 0.66), (8.4, 2.8, 0.08), "Paper", FACE, bevel=0.02, wear=0)
    picture(m, "tape", FACE.at(0, 4.9, 0.72), 8.2, 2.73)
    return m


def telegram():
    m = Model("SM_Telegram")
    m.plate(rounded(20, 14, 0.2), 0.08, "Paper", FACE, bevel=0.02, margin=0.1, wear=0)
    picture(m, "telegram", FACE.at(c=0.1), 20, 14)
    return m


# ------------------------------------------------------------------ Радиостанция: екранът е от RadioStation.cpp

def radio_set():
    m = Model("SM_Radio_Set")
    shell_box(m, 56, 38, 24, "PaintGrey")
    m.plate(rounded(53, 14.6, 0.8, (0, 28.6)), 0.5, "Gunmetal", FACE.at(c=23), bevel=0.15, wear=0)
    m.plate(rounded(43, 11.6, 0.9, (0, 27)), 1.1, "Bakelite", FACE.at(c=23.3), rounded(40, 8.8, 0.5, (0, 27)), bevel=0.3, margin=0.3, wear=0)
    picture(m, "set_name", FACE.at(0, 34.3, 23.56), 11.5, 1.9)
    picture(m, "set", FACE.at(0, 11.5, 23.5), 52, 19.4)
    # Говорител зад решетка
    speaker = FACE.at(-19, 11, 23.5)
    m.lathe([(6.4, 0), (6.4, 0.7), (5.7, 0.9), (5.7, 0.2)], "Steel", speaker, 40, 0.3)
    m.lathe([(5.7, 0.15), (0, 0.15)], "Rubber", speaker, 32, 0)
    for k in range(-4, 5):
        m.box((0, k * 1.2, 0.5), (2 * math.sqrt(5.7 ** 2 - (k * 1.2) ** 2), 0.36, 0.5), "Steel", speaker, bevel=0.1, wear=0.2)
    m.box((4, 17.9, 23.9), (29.4, 0.5, 0.7), "Steel", FACE.at(b=2.8), bevel=0.15, wear=0.2)
    m.box((4, 17.9, 23.9), (29.4, 0.5, 0.7), "Steel", FACE.at(b=-2.8), bevel=0.15, wear=0.2)
    for a, r, spin in ((-6, 1.8, 40), (2, 1.8, -70), (13, 3.7, 15)):
        knob(m, FACE.at(a, 8.5, 23.5, spin=spin), r, 2.4)
    for b in (7, 12):
        toggle(m, FACE.at(22, b, 23.5))
    for a in (-1, 1):
        grip(m, FACE.at(a * 24.4, 28.6, 23.5), 9)
        for k in range(8):
            m.box((5 + k * 1.8, a * 28.05, 24), (0.8, 0.3, 14), "Rubber", bevel=0.05, wear=0)
    for k in range(14):
        m.box((5 + k, 0, 38.0), (0.45, 34, 0.25), "Rubber", bevel=0.05, wear=0)
    # Кабели зад апарата: по стената до скарата на тавана
    for k, (y, r) in enumerate(((-18, 1.1), (-14.5, 0.8), (13, 1.0))):
        m.tube([(2, y, 30), (-0.6 + r, y, 34), (0.4, y, 52)], r, "Rubber", bend=3, sides=10)
        m.lathe([(r + 0.1, 0), (r + 0.8, 0), (r + 0.8, 2), (r, 3)], "Brass", Frame((2, y, 37.6)), 6, 0.4, smooth=1)
    return m


# ------------------------------------------------------------------ Терминал: екранът и копчетата са от CodePad.cpp

def terminal():
    m = Model("SM_Terminal")
    m.box((-1.4, 0, 0), (4, 66, 82), "DarkSteel", bevel=0.4)
    m.box((6.5, 0, 0), (13, 60, 76), "PaintGrey", bevel=1.0)
    m.plate(rounded(58, 74, 1.6), 1.0, "PaintGrey", FACE.at(c=12.9), bevel=0.4)
    # Дебела рамка около екрана
    m.plate(rounded(57, 32, 2.4, (0, 19.4)), 2.2, "Bakelite", FACE.at(c=13.8), rounded(51.4, 27.4, 1.6, (0, 20)), bevel=0.8, margin=0.8, wear=0)
    picture(m, "cerberus", FACE.at(0, 4.85, 16.06), 19.2, 2.4)
    m.plate(rounded(31, 36, 1, (0, -16.2)), 0.35, "Gunmetal", FACE.at(c=13.75), bevel=0.12, wear=0)
    m.lathe([(4.2, 0), (4.2, 0.9), (3.4, 1.1), (3.4, 0.3)], "Steel", FACE.at(22, -4, 13.8), 28, 0.4)
    for k in range(7):
        for a in (-22.5, 22.5):
            m.box((a, -14 - k * 2.6, 13.95), (8, 1.0, 0.3), "Rubber", FACE, bevel=0.08, wear=0)
    for a in (-1, 1):
        for b in (-1, 1):
            m.bolt(FACE.at(a * 31.3, b * 38.6, 0.7), 0.8)
            m.lathe([(0.7, 0), (0.6, 0.3), (0, 0.35)], "Steel", FACE.at(a * 27, b * 35, 13.9), 10, 0.3)
    # Бронирани кабели нагоре
    for y, r in ((-16, 1.8), (-10, 1.4), (17, 2.2)):
        m.tube([(5, y, 37), (5, y, 53), (1.5, y, 60), (1.5, y, 66)], r, "CableGrey" if r < 2 else "Galvanized", bend=5, sides=14)
        m.lathe([(r + 0.2, 0), (r + 1.4, 0), (r + 1.4, 2), (r + 0.8, 2.8), (r, 4)], "Brass", Frame((5, y, 37.8)), 6, 0.6, smooth=1)
    return m


# ------------------------------------------------------------------ Обзавеждане, направо в координатите на нивото

def desk():
    m = Model("SM_Radio_Desk")
    (x0, x1), (y0, y1), top, middle = RADIO_DESK["x"], RADIO_DESK["y"], RADIO_DESK["top"], RADIO_DESK["pedestal"]
    m.box(((x0 + x1) / 2, (y0 + y1) / 2, top - 1.5), (x1 - x0 - 1, y1 - y0 - 1, 3), "Laminate", bevel=0.3, wear=0)
    m.box(((x0 + x1) / 2, y0 + 0.3, top - 1.5), (x1 - x0, 1.0, 3.2), "Steel", bevel=0.3)
    for x in (x0 + 0.3, x1 - 0.3):
        m.box((x, (y0 + y1) / 2, top - 1.5), (1.0, y1 - y0, 3.2), "Steel", bevel=0.3)
    front = wall_frame("+y", (middle, 64, 0))
    carcass(m, front, (-15.4, 15.4), (2, 70.6), 53, "WoodDark")
    for b, h in ((4, 2.6), (31.5, 1.4), (50.5, 1.4)):
        m.box((0, b, -0.8), (30, h, 1.6), "WoodDark", front, bevel=0.15, wear=0)
    for y in (y0 + 4, y1 - 6):
        m.box((x1 - 4, y, (top - 3) / 2), (4, 4, top - 3), "PaintGrey", bevel=0.4)
        m.box((x1 - 4, y, 0.5), (9, 9, 1), "PaintGrey", bevel=0.3)
    m.box((x1 - 4, (y0 + y1) / 2, 20), (3, y1 - y0 - 10, 3), "PaintGrey", bevel=0.4)
    m.box(((middle + x1) / 2 + 8, y1 - 5, 58), (x1 - middle - 24, 2, 24), "PaintGrey", bevel=0.3)
    return m


def paper(m, name, x, y, spin, width, height, lift):
    """Лист върху бюрото, обърнат към седналия пред него."""
    picture(m, name, Frame((x, y, RADIO_DESK["top"] + lift), (-1, 0, 0), (0, 1, 0), (0, 0, 1)).at(spin=spin), width, height)


def desk_things():
    """Журнал, листчета, молив, слушалки, микрофон и чаша."""
    m = Model("SM_Radio_Things")
    top = RADIO_DESK["top"]
    m.box((2243, 76, top + 0.7), (22, 30, 1.4), "Leather", Frame((2243, 76, 0)).at(spin=6).at(-2243, -76), bevel=0.4, wear=0)
    paper(m, "journal", 2243, 76, 6, 19, 26.8, 1.5)
    paper(m, "frequencies", 2322, 71, -14, 9, 6.75, 0.12)
    paper(m, "frequencies", 2214, 70, 21, 9, 6.75, 0.12)
    pencil = Frame((2252, 74, top + 1.85), V((0.25, 0.97, 0)).normalized(), (0, 0, 1), V((0.97, -0.25, 0)).normalized())
    m.tube([(-7, 0, 0), (7, 0, 0)], 0.36, "PaintStripe", pencil, 6, wear=0)
    m.lathe([(0.36, 0), (0.08, 1.4), (0, 1.5)], "Ceramic", Frame(pencil.point((7, 0, 0)), pencil.b, pencil.c, pencil.a), 6, 0)

    # Слушалките лежат на бюрото: две чаши и дъга между тях.
    cans = Frame((2310, 103, top)).at(spin=-18)
    for s in (-1, 1):
        cup = Frame(cans.point((s * 7.6, 0, 4.1)), cans.b, cans.c, cans.a * -s)
        m.lathe([(0, -1.6), (3.0, -1.6), (3.7, -0.8), (3.7, 0.9)], "Bakelite", cup, 32, 0, smooth=50)
        m.tube([(math.cos(k * math.pi / 14) * 3.1, math.sin(k * math.pi / 14) * 3.1, 1.4) for k in range(28)], 1.05, "Rubber", cup, 12, closed=True)
        m.tube([(s * 8.6, 0, 6.4), (s * 9.3, 2, 7.2), (s * 9.0, 4, 7.6)], 0.32, "Chrome", cans, 10, wear=0)
    for r, mat, dy in ((9.0, "Steel", 0), (9.4, "Leather", 0.1)):
        m.tube([(math.cos(math.pi * k / 20) * r, 4 + math.sin(math.pi * k / 20) * 8.5 + dy, 7.6 - 4.6 * math.sin(math.pi * k / 20)) for k in range(21)], 0.42 if mat == "Steel" else 0.75, mat, cans, 10, wear=0)
    m.tube([(2302, 101, top + 1), (2296, 98, top + 0.45), (2288, 103, top + 0.45), (2282, 110, top + 0.45), (2276, 112, top + 2)], 0.4, "Rubber", bend=4, sides=8)

    # Настолен микрофон
    base = Frame((2203, 88, top)).at(spin=20)
    m.lathe([(5.2, 0), (5.2, 0.8), (4.4, 1.6), (1.4, 2.2), (0.8, 3), (0.7, 13), (0, 13)], "DarkSteel", base, 32, 0.3, smooth=50)
    head = Frame(base.point((0, 0, 16)), base.a, base.c, base.b * -1).at(tilt=-12)
    m.lathe([(0, -1.6), (2.6, -1.6), (3.5, -0.9), (3.5, 0.9), (3.0, 1.4)], "Chrome", head, 32, 0, smooth=50)
    m.lathe([(3.0, 1.2), (1.6, 1.7), (0, 1.85)], "Rubber", head, 28, 0, smooth=70)
    for k in range(-3, 4):
        m.box((0, k * 0.8, 1.7), (2 * math.sqrt(3.0 ** 2 - (k * 0.8) ** 2), 0.2, 0.4), "Chrome", head, bevel=0.06, wear=0)
    m.tube([(2203, 93, top + 0.8), (2203, 99, top + 0.45), (2209, 107, top + 0.45), (2217, 110, top + 1)], 0.4, "Rubber", bend=4, sides=8)

    # Емайлирана чаша с изстинал чай
    cup = Frame((2387, 105, top))
    m.lathe([(0, 0), (3.6, 0), (3.9, 0.4), (4.0, 8), (4.2, 8.3), (3.8, 8.3), (3.7, 1), (0, 1)], "EnamelBlue", cup, 36, 0.4)
    m.lathe([(3.7, 6), (0, 6)], "Tea", cup, 28, 0)
    m.tube([(3.9, 0, 6.8), (6.6, 0, 6.6), (6.6, 0, 2.6), (3.9, 0, 2.2)], 0.4, "EnamelBlue", cup.at(spin=-120), 10, bend=1.6, wear=0)
    return m


def rack():
    """Шкаф с радиоапаратура до лявата стена."""
    m = Model("SM_Radio_Rack")
    face = wall_frame("-y", (2246, -80, 0))
    carcass(m, face, (-29, 29), (6, 186), 37, "DarkSteel")
    m.box((0, 3, -18), (56, 6, 34), "DarkSteel", face, bevel=0.3)
    for a in (-26, 26):
        m.box((a, 96, -0.4), (4, 180, 1.2), "Steel", face, bevel=0.2)
    b = 8
    for k, (tall, kind) in enumerate(((36, "power"), (26, "vent"), (30, "dials"), (22, "vent"), (30, "dials"), (30, "knobs"))):
        center = b + tall / 2
        unit = face.at(0, center, 0)
        mat = ("PaintGrey", "SafePaint", "PaintGrey", "Gunmetal", "SafePaint", "PaintGrey")[k]
        m.plate(rounded(50, tall - 1, 0.6), 1.6, mat, unit, bevel=0.3)
        for a in (-23.4, 23.4):
            grip(m, unit.at(a, 0, 1.6), tall * 0.42)
            for s in (-1, 1):
                m.bolt(unit.at(a, s * (tall / 2 - 2.2), 1.6), 0.5)
        if kind == "vent":
            for j in range(int((tall - 8) / 2.2)):
                m.box((0, -(tall - 9) / 2 + j * 2.2, 1.7), (36, 1.1, 0.4), "Rubber", unit, bevel=0.1, wear=0)
        elif kind == "dials":
            for a, dial, needle in ((-11, "volt_dial", 0.45), (3, "amp_dial", 0.2)):
                gauge(m, unit.at(a, 3, 1.8), 5.4, dial, needle)
            for a in (13, 18):
                toggle(m, unit.at(a, 4, 1.6))
            for a in (-14, -6, 2, 10):
                knob(m, unit.at(a, -8, 1.6, spin=RNG.uniform(-120, 120)), 1.7, 1.8)
        elif kind == "knobs":
            for a in (-14, -4, 6, 16):
                knob(m, unit.at(a, 4, 1.6, spin=RNG.uniform(-120, 120)), 2.2, 2)
                toggle(m, unit.at(a, -7, 1.6))
        else:
            for a in (-15, -5, 5, 15):
                m.lathe([(2.2, 0), (2.2, 1.4), (1.7, 1.9), (0, 1.9)], "Bakelite", unit.at(a, 6, 1.6), 24, 0)
            m.box((0, -8, 2), (30, 7, 1), "Bakelite", unit, bevel=0.3, wear=0)
        if kind != "vent":
            l, t, r, low = spot("rack")
            j = {0: 3, 2: 1, 4: 2, 5: 0}[k]
            m.picture(11, 6.9 * 0.42, (l + (r - l) * j / 4, t + (low - t) * 0.3, l + (r - l) * (j + 1) / 4, t + (low - t) * 0.7), "Radio", unit.at(-12 if kind != "dials" else 14, tall / 2 - 3 if kind != "dials" else -2.5, 1.64))
        b += tall
    for x, r in ((2226, 1.4), (2231, 1.1), (2236, 1.6), (2262, 1.2), (2266, 1.2)):
        m.tube([(x, -108, 180), (x, -108, 206), (x, -92, 220), (x + 14, -72, 223)], r, "Rubber", bend=10, sides=10)
    return m


def services():
    """Кабелна скара, въздуховод и тръби под тавана."""
    m = Model("SM_Radio_Services")
    x0, x1 = X0 + 1, X1 - 1
    middle, length = (x0 + x1) / 2, x1 - x0
    for y in (-78, -54):
        m.box((middle, y, 222), (length, 1.2, 5), "Galvanized", bevel=0.2)
    for x in range(int(x0) + 8, int(x1), 24):
        m.box((x, -66, 220.2), (2.4, 24, 1.2), "Galvanized", bevel=0.2)
    for x in range(int(x0) + 30, int(x1), 95):
        for y in (-78, -54):
            m.tube([(x, y, 222), (x, y, 241)], 0.5, "Steel", sides=8)
    for k in range(7):
        r = (0.8, 1.1, 1.5, 0.9, 1.3, 1.1, 0.8)[k]
        m.tube([(x, -75 + k * 3 + RNG.uniform(-0.7, 0.7), 221 + r) for x in range(int(x0), int(x1) + 1, 25)], r, "CableGrey" if k in (2, 5) else "Rubber", sides=10)
    for y, z, r, mat in ((84, 214, 5.5, "PipeGreen"), (70, 225, 3, "PipeBlue"), (101, 200, 2.4, "Copper")):
        m.tube([(x0, y, z), (x1, y, z)], r, mat, sides=20)
        for x in (2130, 2290, 2405):
            flange(m, ALONG_X.at(y, z, x), r, mat)
    # Кабелите от бюрото се качват покрай стената.
    for x, r in ((2228, 1.1), (2231.5, 0.8), (2259, 1.0)):
        m.tube([(x, 117.6, 125), (x, 117.6, 186), (x, 104, 214), (x, 60, 236.5), (x, -40, 236.5), (x, -60, 224)], r, "Rubber", bend=14, sides=10)
    for z in (140, 172):
        m.box((2229.7, 118.2, z), (9, 2.6, 2), "Galvanized", bevel=0.2)
        m.box((2259, 118.2, z), (5, 2.6, 2), "Galvanized", bevel=0.2)
    for x, r in ((2324, 1.8), (2330, 1.4), (2357, 2.2)):
        m.tube([(x, -115, 200), (x, -112, 206), (x, -96, 219), (x, -78, 224)], r, "CableGrey" if r < 2 else "Galvanized", bend=8, sides=12)
    # Кутия с прекъсвачи до вратата към парата
    box = wall_frame("+y", (2142, 119, 140))
    m.box((0, 0, 5), (22, 32, 10), "PaintGrey", box, bevel=0.6)
    m.plate(rounded(19, 29, 1), 0.8, "PaintGrey", box.at(c=10), bevel=0.3)
    m.lathe([(1.4, 0), (1.4, 1.2), (0, 1.2)], "Steel", box.at(6.5, 0, 10.8), 16, 0.5)
    m.tube([(2142, 113, 156), (2142, 113, 186), (2142, 100, 206), (2142, 88, 226), (2142, 80, 241)], 1.6, "Galvanized", bend=10, sides=12)
    return m


def signs():
    """Морзовата таблица е отделен модел с нула на гърба: играчът я чете с E."""
    table, plate = Model("SM_Morse_Table"), Model("SM_Reactor_Sign")
    table.box((0, 0, 0.3), (36, 46.4, 0.6), "WoodDark", FACE, bevel=0.15, wear=0)
    table.plate(rounded(38, 48.4, 0.5), 1.4, "WoodDark", FACE, rounded(34.6, 45, 0.3), bevel=0.3, margin=0.3, wear=0)
    picture(table, "morse", FACE.at(c=0.72), 34.6, 45)
    plate.box((0, 0, 0.3), (48, 10.5, 0.6), "Steel", FACE, bevel=0.1, wear=0.4)
    picture(plate, "reactor", FACE.at(c=0.72), 47.6, 10.2)
    for a in (-1, 1):
        plate.lathe([(0.5, 0.7), (0.45, 1), (0, 1.05)], "Steel", FACE.at(a * 22.6, 0), 10, 0.5)
    return [table, plate]


def build_radio():
    return [*shell("Radio", X0, X1, HALF, CURVE, (2150,)), *shell("Reactor", REACTOR_X0, REACTOR_X1, 150, 60, (2510, 2660)), reactor_end(),
            recorder(), reel("SM_Reel_Full", 8.2), reel("SM_Reel_Low", 5), tape_path(), *recorder_parts(), tape(), telegram(),
            radio_set(), terminal(), desk(), desk_things(), rack(), services(), *signs()]
