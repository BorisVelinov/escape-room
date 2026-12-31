"""Реакторният отсек: контролната зала, прозорецът, реакторът зад него и пултът. Мерките са от docs/LAYOUT.md.

Стаята е направо в координатите на нивото. Частите на пулта са в осите на ReactorConsole.cpp: лицето е към +X, нулата е на пода до стената.
"""
import math

from fittings import clips, dial, extinguisher, junction, louvers, pilot, rail, swag, tray, valve
from passage import aft, deck, door_face, forward, panel, port, roof, starboard
from radio import knob, toggle
from reactor_layout import DIALS, LAMPS, LEVERS, PLATES, ROOM, SMALL, VESSEL, WINDOW, spot
from room import ALONG_X, flange, handwheel, hanger
from shapes import FLOOR, V, Frame, Model, rounded

HOLE = rounded(2 * WINDOW["half"], WINDOW["high"] - WINDOW["low"], 12, (0, (WINDOW["high"] + WINDOW["low"]) / 2))
MIDDLE = (WINDOW["high"] + WINDOW["low"]) / 2
# Рамката на вратата е по-широка от отвора: отвореното крило минава до ръба му.
DOOR_GAP = rounded(112, 216, 22, (0, 102.2))
# Лице към гледащия: a е надясно за него.
FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))
HANDLE = 1.7                    # радиусът на дръжката: същият е в make_hands.py


def plaque(m, name, frame, width, thick=0.5):
    """Табелка от картинката на винтчета."""
    w, h = size(name)
    if frame.a.cross(frame.b).dot(frame.c) > 0:
        # При тези стени оста a сочи наляво за гледащия и текстът би бил огледален.
        frame = Frame(frame.o, -frame.a, frame.b, frame.c)
    height = width * h / w
    m.box((0, 0, thick / 2), (width + 1, height + 1, thick), "Steel", frame, bevel=0.12, wear=0.4)
    m.picture(width, height, spot(name), "Reactor", frame.at(c=thick + 0.12))


def size(name):
    from reactor_layout import LAYOUT
    return LAYOUT[name][2:]


# ------------------------------------------------------------------ Стаята

def room():
    x0, x1, half = ROOM
    walls, floors, glass = Model("SM_Reactor_Walls"), Model("SM_Reactor_Floor"), Model("SM_Reactor_Glass")
    panel(walls, port(-half), x0, x1, 0, 240, 150)
    panel(walls, starboard(half), x0, x1, 0, 240, 150)
    panel(walls, aft(x0), -half, half, 0, 240, 120)
    # Преградата към ракетния отсек е от passage.py, тук е само боята откъм залата.
    door_face(walls, forward(x1), -half, half, thin=True, hole=DOOR_GAP)
    for a in (-240, -150, 150, 240):
        walls.box((a, 120, 2.5), (1.2, 240, 5), "PaintUpper", forward(x1), bevel=0.2)
        walls.box((a, 120, 5.4), (8, 240, 1.2), "PaintUpper", forward(x1), bevel=0.2)
    roof(walls, x0, x1, -half, half, 240, 150)
    deck(floors, x0, x1, -half, half)
    # Гумена пътека пред пулта, протрита от дежурните.
    floors.box((WINDOW["x"] + 122, 0, 0.6), (88, 230, 1.2), "RubberMat", bevel=0.5, wear=0)
    for k in range(27):
        floors.box((WINDOW["x"] + 122, -108 + k * 8.3, 1.3), (82, 2.6, 0.5), "RubberMat", bevel=0.2, wear=0)

    front, thick = aft(WINDOW["x"]), WINDOW["thick"]
    walls.plate(lambda s: [(-half - 8, -8), (half + 8, -8), (half + 8, 248), (-half - 8, 248)], thick, "PaintUpper", front.at(c=-thick), HOLE, bevel=0.2, wear=0)
    walls.box((0, 52, 0.2), (2 * half, 104, 0.4), "PaintLower", front, bevel=0.05, wear=0)
    walls.box((0, 105.5, 0.25), (2 * half, 3, 0.5), "PaintStripe", front, bevel=0.05, wear=0.3)
    # Двойна рамка: дебел фланец и притискащ пръстен с болтове.
    grow = lambda by, r: rounded(2 * WINDOW["half"] + by, WINDOW["high"] - WINDOW["low"] + by, r, (0, MIDDLE))
    walls.plate(grow(24, 24), 3.2, "PaintDoor", front, HOLE, bevel=0.7, margin=1.4)
    walls.plate(grow(13, 18), 5.6, "Steel", front, HOLE, bevel=0.6, margin=1.0)
    for k in range(21):
        a = -WINDOW["half"] + 2 * WINDOW["half"] * k / 20
        for b in (WINDOW["low"] - 3.6, WINDOW["high"] + 3.6):
            walls.bolt(front.at(a, b, 5.6), 1.15)
    for k in range(5):
        for a in (-WINDOW["half"] - 3.6, WINDOW["half"] + 3.6):
            walls.bolt(front.at(a, WINDOW["low"] + 10 + 17.5 * k, 5.6), 1.15)
    ring = HOLE(0.6)
    walls.tube([(p[0], p[1], 1) for p in ring], 1.0, "Rubber", front, 8, closed=True, wear=0)
    glass.box((WINDOW["x"] - thick / 2, 0, MIDDLE), (8, 2 * WINDOW["half"] + 2, WINDOW["high"] - WINDOW["low"] + 2), "Clear_glass", bevel=0.2, wear=0)
    return [walls, floors, glass]


def cabinet_face(m, frame, width, height, rows, seed, plates):
    """Лице на шкаф с апаратура: уреди, лампички, ключове и решетки. Само за гледане, затова е на винтове, без вратички."""
    small = list(SMALL)
    b = height - 10
    for r, kind in enumerate(rows):
        tall = {"dials": 26, "switches": 15, "vent": 22, "blank": 24, "plate": 9}[kind]
        b -= tall / 2
        row = frame.at(b=b)
        if kind != "plate":
            m.plate(rounded(width - 5, tall - 1.2, 1.0), 1.0, "PaintDoor", row, bevel=0.3)
            for sa in (-1, 1):
                for sb in (-1, 1):
                    m.bolt(row.at(sa * (width / 2 - 4.6), sb * (tall / 2 - 2.6), 1.0), 0.42)
        if kind == "dials":
            count = max(1, int((width - 12) / 21))
            for k in range(count):
                a = (k - (count - 1) / 2) * 21
                dial(m, row.at(a, 1.5, 1.4), 7.6, spot(small[(seed + r + k) % len(small)]), "Reactor", -135 + (seed * 37 + k * 23 + r * 11) % 60)
                pilot(m, row.at(a - 7, -10.3, 1.0), ("Red", "PipeGreen", "Brass")[(k + r) % 3], 0.9)
                pilot(m, row.at(a + 7, -10.3, 1.0), ("PipeGreen", "Brass", "Red")[(k + r) % 3], 0.9)
        elif kind == "switches":
            count = max(2, int((width - 10) / 9))
            for k in range(count):
                a = (k - (count - 1) / 2) * 9
                if (k + seed) % 4 == 3:
                    knob(m, row.at(a, 0, 1.0), 2.4)
                else:
                    toggle(m, row.at(a, -1.5, 1.0))
                    pilot(m, row.at(a, 3.6, 1.0), ("Brass", "Red")[(k + seed) % 2], 0.7)
        elif kind == "vent":
            louvers(m, row.at(c=1.4), width - 16, tall - 7)
        elif kind == "plate":
            plaque(m, plates.pop(0), row.at(c=0.1), min(34, width - 14))
        else:
            m.box((0, 0, 2.6), (12, 1.4, 1.4), "Chrome", row, bevel=0.4, wear=0)
            for s in (-1, 1):
                m.box((s * 5.4, 0, 1.6), (1, 1.2, 2.2), "Chrome", row, bevel=0.2, wear=0)
        b -= tall / 2


def side_banks():
    """Шкафовете по десния борд и страничният пулт по левия."""
    x_window, _, half = WINDOW["x"], ROOM[1], ROOM[2]
    bank = Model("SM_Reactor_Bank")
    names = list(PLATES)
    for k, (x, width, rows) in enumerate(((-1805, 62, ("plate", "dials", "switches", "blank", "vent", "vent", "vent")),
                                          (-1870, 62, ("plate", "dials", "dials", "switches", "blank", "vent", "vent")),
                                          (-1935, 62, ("plate", "switches", "dials", "switches", "blank", "blank", "vent")),
                                          (-2000, 62, ("plate", "dials", "switches", "vent", "blank", "vent", "vent")))):
        face = Frame((x, half - 42, 8), (-1, 0, 0), (0, 0, 1), (0, -1, 0))
        bank.box((0, 90, -19), (width, 180, 38), "PaintGrey", face, bevel=1.2)
        bank.box((0, -3, -20), (width - 3, 8, 34), "DarkSteel", face, bevel=0.4)
        cabinet_face(bank, face, width, 180, rows, k * 5 + 2, [names[2 + k]])
        # Кабелите излизат отгоре към тавана.
        for a in (-18, -9, 2, 12, 20):
            bank.tube([(x + a, half - 20, 186), (x + a, half - 20, 200 + abs(a) * 0.3), (x + a * 0.8, half - 14, 242)], 1.5, ("Rubber", "CableGrey")[a % 2], sides=9, bend=8, wear=0)
            bank.lathe([(2.3, 0), (2.3, 1.6), (1.7, 2.6)], "Brass", FLOOR.at(x + a, half - 20, 188), 6, 0.6, smooth=1)

    desk = Model("SM_Reactor_Side_Console")
    x0, x1 = -2040, -1880
    middle, wide = (x0 + x1) / 2, x1 - x0
    base = Frame((middle, -half, 0), (1, 0, 0), (0, 0, 1), (0, 1, 0))
    desk.box((0, 38, 22), (wide, 70, 44), "PaintGrey", base, bevel=1)
    desk.box((0, 2.5, 20), (wide - 3, 6, 38), "DarkSteel", base, bevel=0.4)
    for k in range(3):
        louvers(desk, base.at((k - 1) * 50, 40, 44.6), 40, 34)
    slope = math.radians(28)
    top = Frame((middle, -half + 28, 83), (1, 0, 0), (0, -math.sin(math.radians(62)), math.cos(math.radians(62))), (0, math.sin(slope), math.cos(slope)))
    desk.box((0, 0, -4), (wide, 46, 8), "PaintGrey", top, bevel=0.9)
    back = Frame((middle, -half + 8, 122), (1, 0, 0), (0, 0, 1), (0, 1, 0))
    desk.box((0, 0, -1), (wide, 56, 14), "PaintGrey", back, bevel=0.9)
    for k in range(6):
        a = (k - 2.5) * 25
        dial(desk, back.at(a, 9, 6.4), 9.2, spot(list(SMALL)[k % 4]), "Reactor", -135 + (k * 29) % 50)
        pilot(desk, back.at(a - 6, -8, 6), ("Red", "Brass")[k % 2])
        pilot(desk, back.at(a + 6, -8, 6), "PipeGreen")
    for a, name in ((-48, "pump_1"), (28, "pump_2")):
        plaque(desk, name, back.at(a + 10, -18, 6), 30)
    for k in range(14):
        a = (k - 6.5) * 10.6
        toggle(desk, top.at(a, 12))
        pilot(desk, top.at(a, 17), ("Brass", "Red", "PipeGreen")[k % 3], 0.7)
    for a in (-52, 0, 52):
        knob(desk, top.at(a - 9, -4), 3.6)
        knob(desk, top.at(a + 9, -4), 3.6)
    desk.tube([(-wide / 2 + 4, -20, 1), (-wide / 2 + 4, -20, 5), (wide / 2 - 4, -20, 5), (wide / 2 - 4, -20, 1)], 1.3, "Steel", top, 12, bend=3, wear=0.5)
    return [bank, desk]


def services():
    """Тръби, скари, кутии и предупреждения в контролната зала. Само за гледане."""
    x0, x1, half = WINDOW["x"], ROOM[1], ROOM[2]
    m = Model("SM_Reactor_Services")
    tray(m, x0 + 4, x1 - 6, 205, 219, 30, 238, 9)
    tray(m, x0 + 4, x1 - 6, -196, 219, 24, 238, 7)
    for y, z, r, mat in ((-282, 218, 8, "PipeBlue"), (-262, 224, 5, "PipeGreen"), (-286, 196, 4.5, "Red"), (285, 226, 5, "PipeBrown")):
        m.tube([(x0 - 1, y, z), (x1 + 1, y, z)], r, mat, sides=26)
        for x in (x0 + 60, x0 + 215, x1 - 60):
            flange(m, ALONG_X.at(y, z, x), r, mat)
    valve(m, (-1985, -282, 218), 8, "PipeBlue", (0, 0.75, -0.66))
    valve(m, (-1840, -286, 196), 4.5, "Red", (0, 0.9, -0.44))
    # Захранването на пулта влиза през пода от двете му страни.
    for side in (-1, 1):
        wall = aft(x0)
        for k in range(3):
            a = side * (100 + k * 7)
            m.tube([(a, 0, 3), (a, 112, 3), (a + side * 10, 124, 3), (side * (166 + k * 5), 128 + k * 4, 3), (side * (166 + k * 5), 240, 3)], 1.5, ("Galvanized", "Rubber", "Galvanized")[k], wall, 10, bend=8, wear=0.2)
        clips(m, wall, [(side * (100 + k * 7), b) for k in range(3) for b in (30, 80)], 1.5)
        junction(m, wall.at(side * 205, 150), 34, 44, 11, 60)
        plaque(m, "radiation", wall.at(side * 246, 160, 0.4), 34)
        swag(m, (x0 + 13, side * 92, 60), (x0 + 8, side * 190, 128), 14, 1.2)
    plaque(m, "glass", aft(x0).at(0, 233.5, 0.2), 44)
    bow = forward(x1)
    plaque(m, "rules", bow.at(-100, 150, 0.4), 36)
    plaque(m, "radiation", bow.at(196, 156, 0.4), 34)
    extinguisher(m, bow.at(110, 96, 0.4))
    junction(m, bow.at(-195, 150), 40, 50, 12, 62, lambda f: plaque(m, "dose", f.at(b=8), 28, 0.3))
    # Закачалка с кабел за проверка до вратата.
    rail(m, starboard(half), -1772, -1712, 96, 7)
    return m


# ------------------------------------------------------------------ Реакторът

def vessel():
    m = Model("SM_Reactor_Vessel")
    x, y, r = VESSEL
    base = FLOOR.at(x, y)
    m.lathe([(r + 30, 0), (r + 30, 20), (r + 8, 26)], "PaintDoor", base, 72, 0.6)
    # Топлоизолация на пояси, стегнати с ленти.
    for k in range(4):
        low = 26 + k * 25
        m.lathe([(r, low), (r + 3, low + 1.2), (r + 3, low + 23), (r, low + 24.2)], ("PaintGrey", "Galvanized")[k % 2], base, 72, 0.4)
        m.lathe([(r + 3, low + 11), (r + 4, low + 11.4), (r + 4, low + 13.6), (r + 3, low + 14)], "Steel", base, 72, 0.7)
    for k in range(24):
        a = 2 * math.pi * k / 24
        out = V((math.cos(a), math.sin(a), 0))
        spin = Frame(V((x, y, 76)) + out * (r + 3), V((-out.y, out.x, 0)), (0, 0, 1), out)
        m.box((0, 0, 0.5), (1.6, 98, 1.6), "Steel", spin, bevel=0.3, wear=0.7)
    for k in range(18):
        a = 2 * math.pi * k / 18
        out = V((math.cos(a), math.sin(a), 0))
        m.lathe([(6.2, 0), (6.2, 2), (5.4, 2.8), (4.3, 2.8), (4.2, 1)], "Steel", Frame(V((x, y, 117)) + out * (r + 2.6), V((-out.y, out.x, 0)), (0, 0, 1), out), 24, 0.7)
    # Главният фланец: два пръстена с дебели шпилки, а в процепа между тях свети сърцевината.
    m.lathe([(r, 126), (r + 20, 127), (r + 20, 140), (r + 9, 141)], "PaintGrey", base, 72, 0.8)
    m.lathe([(r + 9, 147), (r + 20, 148), (r + 20, 163), (r + 6, 165)], "PaintGrey", base, 72, 0.8)
    for k in range(36):
        a = 2 * math.pi * (k + 0.5) / 36
        at = FLOOR.at(x + math.cos(a) * (r + 14), y + math.sin(a) * (r + 14))
        m.lathe([(1.9, 122), (1.9, 172), (1.3, 173), (0, 173)], "Steel", at, 12, 0.5)
        m.lathe([(3.6, 163), (3.6, 168), (0, 168)], "Steel", at, 6, 0.9, smooth=1)
    # Куполът и задвижванията на прътите.
    m.lathe([(r + 6, 164), (r + 2, 172), (r * 0.86, 187), (r * 0.62, 197), (r * 0.34, 203), (0, 205)], "PaintGrey", base, 72, 0.3, smooth=60)
    for ring, count in ((0, 1), (30, 6), (60, 12)):
        for k in range(count):
            a = 2 * math.pi * (k + 0.25 * (ring > 30)) / count
            px, py = x + math.cos(a) * ring, y + math.sin(a) * ring
            low = 203 - ring * 0.12
            at = FLOOR.at(px, py)
            m.lathe([(6.4, low - 4), (6.4, low + 4), (4.4, low + 5), (4.4, 222), (5.4, 222.5), (5.4, 230), (3, 231), (0, 231)], "Stainless", at, 22, 0.3)
            if ring:
                m.tube([(px, py, 230), (px, py, 235), (px + math.cos(a) * 26, py + math.sin(a) * 26, 236), (px + math.cos(a) * (150 - ring), py + math.sin(a) * (150 - ring), 231)], 1.1, ("Rubber", "CableGrey", "Red")[k % 3], sides=8, bend=6, wear=0)
    # Пръстен, по който се събират кабелите.
    m.tube([(x + math.cos(2 * math.pi * k / 48) * 152, y + math.sin(2 * math.pi * k / 48) * 152, 230) for k in range(48)], 2.6, "Galvanized", sides=12, closed=True, wear=0.4)

    for side in (-1, 1):
        px, py = x - 70, side * 238
        # Главна помпа: спирала, мотор с ребра, съединител.
        pump = FLOOR.at(px, py)
        m.lathe([(44, 0), (44, 12), (34, 14)], "PaintDoor", pump, 40, 0.6)
        m.lathe([(24, 14), (38, 24), (42, 40), (38, 56), (24, 64)], "PipeGreen", pump, 44, 0.5, smooth=60)
        m.lathe([(17, 64), (17, 84), (23, 85), (23, 90)], "Steel", pump, 32, 0.6)
        m.lathe([(25, 90), (25, 170), (20, 178), (0, 181)], "PaintGrey", pump, 40, 0.4, smooth=40)
        for k in range(20):
            a = 2 * math.pi * k / 20
            m.box((26.5, 0, 130), (6, 1, 68), "PaintGrey", pump.at(spin=math.degrees(a)), bevel=0.2, wear=0.7)
        # Горещият тръбопровод е червен, студеният син. И двата са дебели и на фланци.
        for z, radius, mat, dx in ((104, 17, "Red", 74), (56, 15, "PipeBlue", 0)):
            sx = x + dx
            start = side * (math.sqrt(max(0, r * r - dx * dx)) - 4)
            path = [(sx, start, z), (sx, py - side * 8, z), (px, py - side * 8, z)] if dx else [(sx, start, z), (sx, py, z), (px, py, z)]
            m.tube(path, radius, mat, sides=36, bend=30, wear=0.1)
            flange(m, Frame((sx, start + side * 22, z), (1, 0, 0), (0, 0, 1), (0, side, 0)), radius, mat)
            flange(m, ALONG_X.at(path[-1][1], z, (sx + px) / 2 - 4), radius, mat)
        m.tube([(px, py - side * 8, 104), (px, py - side * 8, 60)], 17, "Red", sides=36)
        # Паропровод нагоре към тавана.
        m.tube([(x + 96, side * 118, 150), (x + 96, side * 176, 150), (x + 96, side * 176, 246)], 9, "Stainless", sides=26, bend=22, wear=0.1)
        flange(m, Frame((x + 96, side * 176, 205), (1, 0, 0), (0, 1, 0), (0, 0, 1)), 9, "Stainless")
        # Мостче с перило около реактора.
        edge = side * (r + 34)
        m.box((x + 110, edge + side * 34, 88), (180, 66, 3), "Floor", bevel=0.4)
        for z in (118, 146):
            m.tube([(x + 22, edge + side * 2, z), (x + 198, edge + side * 2, z)], 1.6, "PaintStripe", sides=12, wear=0.6)
        for k in range(5):
            m.tube([(x + 22 + k * 44, edge + side * 2, 88), (x + 22 + k * 44, edge + side * 2, 146)], 1.6, "PaintStripe", sides=12, wear=0.6)
    return m


def back_services():
    """Стената зад реактора: тръби, скари, стълба и предупреждение."""
    m = Model("SM_Reactor_Hall")
    x0, x1, half = ROOM[0], WINDOW["x"] - WINDOW["thick"], ROOM[2]
    stern = aft(x0)
    for b, r, mat in ((214, 10, "PipeBlue"), (190, 6, "PipeGreen"), (174, 4, "PipeBrown")):
        m.tube([(-half, b, 14), (half, b, 14)], r, mat, stern, 26)
        for a in (-210, -70, 70, 210):
            flange(m, Frame(stern.point((a, b, 14)), stern.c, stern.b, stern.a), r, mat)
    for a in (-250, -180, 180, 250):
        m.tube([(a, 0, 12), (a, 206, 12)], 7, ("Stainless", "Red")[a % 20 == 0], stern, 24)
        for b in (50, 130):
            m.box((a, b, 6), (17, 4, 12), "Steel", stern, bevel=0.4)
    plaque(m, "keep_out", stern.at(0, 228, 1), 120)
    for side, wall in ((-1, port(-half)), (1, starboard(half))):
        tray(m, x0 + 6, x1 - 4, side * 276, 216, 34, 238, 9)
        for z, r, mat in ((190, 7, "PipeGreen"), (172, 4.5, "Copper")):
            m.tube([(x0, side * 286, z), (x1, side * 286, z)], r, mat, sides=22)
            for x in (x0 + 90, x0 + 250, x0 + 400):
                flange(m, ALONG_X.at(side * 286, z, x), r, mat)
        plaque(m, "radiation", wall.at(-2200, 136, 0.3), 42)
        junction(m, wall.at(-2330, 122), 44, 56, 14, 60)
    return m


def core():
    """Това, което свети синьо: процепът под капака и кръглите прозорчета под него. Силата му идва от мощността (ReactorConsole.cpp)."""
    m = Model("SM_Reactor_Core")
    x, y, r = VESSEL
    at = FLOOR.at(x - WINDOW["x"], y)
    m.lathe([(r + 8, 140), (r + 8, 148)], "Core", at, 72, 0)
    for k in range(18):
        a = 2 * math.pi * k / 18
        out = V((math.cos(a), math.sin(a), 0))
        m.lathe([(4.2, 0), (4.2, 0.4), (0, 0.5)], "Core", Frame(at.o + out * (r + 4.8) + V((0, 0, 117)), V((-out.y, out.x, 0)), (0, 0, 1), out), 20, 0)
    return m


# ------------------------------------------------------------------ Пултът

LEVER_Y, GAUGE_Y = (69, 17, -35), (61, 32, 3)
ARM = 6.7                       # рамото е отстрани на дръжката, за да има място за ръката


def console():
    """Стар стоманен пулт: плот, наклонен панел с уредите, гнезда на лостовете, лампички на гъша шия."""
    body = Model("SM_Reactor_Console")
    front = FACE.at(c=74)
    body.box((37, 0, 41), (74, 176, 82), "PaintGrey", bevel=1.4)
    body.box((38, 0, 4), (70, 172, 9), "DarkSteel", bevel=0.4)
    for k in range(3):
        cell = front.at((k - 1) * 57, 44)
        body.plate(rounded(53, 62, 2), 1.4, "PaintGrey", cell, bevel=0.5)
        louvers(body, cell.at(b=14, c=1.6), 38, 20)
        for a in (-23.5, 23.5):
            for b in (-28, 28):
                body.bolt(cell.at(a, b, 1.4), 0.8)
    plaque(body, "drive", front.at(0, 26, 1.5), 30)
    # Плот от черен линолеум с метален кант и перило отпред.
    body.box((38, 0, 82.8), (75, 178, 2), "Steel", bevel=0.5, wear=0.8)
    body.box((38, 0, 83.6), (71, 174, 1), "Rubber", bevel=0.3, wear=0)
    body.tube([(75, 80, 74), (79, 80, 74), (79, -80, 74), (75, -80, 74)], 1.3, "Steel", sides=14, bend=3, wear=0.6)

    tilt = math.radians(16)
    sheet = Frame((15, 0, 108), (0, -1, 0), (-math.sin(tilt), 0, math.cos(tilt)), (math.cos(tilt), 0, math.sin(tilt)))
    body.box((0, 0, -6), (176, 46, 12), "PaintGrey", sheet, bevel=1.2)
    body.plate(rounded(100, 41, 2), 0.7, "PaintDoor", sheet.at(-34.5), bevel=0.25)
    for a in (-82, 13):
        for b in (-18, 18):
            body.bolt(sheet.at(a, b, 0.7), 0.6)
    for y in GAUGE_Y:
        body.lathe([(3.0, 0.6), (3.0, 1.3), (1.9, 1.7)], "Chrome", sheet.at(-y, -15.5), 26, 0)
    # Екранът е хлътнал в дебела рамка.
    body.plate(rounded(70, 34, 4, (46, 0)), 3.8, "DarkSteel", sheet, rounded(63.4, 27.4, 1.6, (46, 0)), bevel=0.6, margin=0.8)
    body.box((46, 0, 1), (64, 28, 2), "Rubber", sheet, bevel=0.1, wear=0)
    for a in (13, 79):
        for b in (-15, 15):
            body.bolt(sheet.at(a, b, 3.8), 0.45)

    for name, y in zip(LEVERS, LEVER_Y):
        for c in (4.7, 8.7):
            # Две бузи със зъби, а рамото минава между тях.
            cheek = Frame((40, y + c, 83.5), (-1, 0, 0), (0, 0, 1), (0, 1, 0))
            body.lathe([(9.6, -0.55), (10, -0.35), (10, 0.35), (9.6, 0.55), (0, 0.55)], "Steel", cheek, 48, 0.6)
            body.lathe([(9.6, -0.55), (0, -0.55)][::-1], "Steel", cheek, 48, 0.2)
            for k in range(6):
                a = math.radians(38 - 13.6 * k)
                body.box((-math.sin(a) * 10.1, math.cos(a) * 10.1, 0), (1.1, 1.1, 1.3), "DarkSteel", cheek, bevel=0.15, wear=0.8)
        body.lathe([(3, -3.4), (3, 3.4), (0, 3.6)], "Brass", Frame((40, y + ARM, 84.5), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 20, 0.5)
        # Табелата е наклонена към очите.
        lean = math.radians(28)
        rest = Frame((40, y - 25, 92), (0, -1, 0), (-math.cos(lean), 0, math.sin(lean)), (math.sin(lean), 0, math.cos(lean)))
        body.box((0, 0, -1.2), (35, 28.6, 2), "Steel", rest, bevel=0.35, wear=0.7)
        body.box((0, 6, -5), (24, 3, 8), "DarkSteel", rest, bevel=0.3)
        body.picture(33.4, 26.6, spot(name), "Reactor", rest.at(c=0.1))
        for a in (-16.4, 16.4):
            for b in (-13.2, 13.2):
                body.bolt(rest.at(a, b, -0.25), 0.35)
        low = math.radians(35)
        rest = Frame((67.5, y, 87), (0, -1, 0), (-math.cos(low), 0, math.sin(low)), (math.sin(low), 0, math.cos(low)))
        body.box((0, -0.4, -3), (13, 12.6, 5.6), "PaintDoor", rest, bevel=0.7)
        body.plate(rounded(12, 12, 1.2), 1.1, "DarkSteel", rest.at(c=-0.4), rounded(9.2, 9.2, 0.6), bevel=0.25, margin=0.3)
    # Лампичките: гъша шия и емайлиран абажур. Светлините са в ReactorConsole.cpp.
    for y in LAMPS:
        side = math.copysign(1, y)
        body.lathe([(3.4, 0), (3.4, 1), (1.6, 2.4), (0, 2.4)], "DarkSteel", Frame((9, side * 84, 129.5), (1, 0, 0), (0, 1, 0), (0, 0, 1)), 24, 0.5)
        body.tube([(9, side * 84, 130), (10, side * 84, 146), (24, side * 80, 157), (42, y + side * 2, 153)], 0.75, "Chrome", sides=12, bend=10, wear=0)
        shade = Frame((46, y, 149), (1, 0, 0), (0, 1, 0), (0, 0, 1))
        body.lathe([(7.2, -4), (7.4, -3.8), (3.2, 3.2), (1.6, 5), (0, 5)], "PipeGreen", shade, 36, 0.5, smooth=30)
        body.lathe([(7.2, -4), (3.0, 2.8), (0, 3)][::-1], "Enamel", shade, 36, 0, smooth=30)
        body.lathe([(0, -2.6), (2.0, -1.6), (2.1, 0.4), (1.2, 2)], "WarmGlow", shade, 20, 0, smooth=80)

    # Лостът: плоско рамо отстрани, напречна дръжка с нарези. Нулата е оста му.
    lever = Model("SM_Reactor_Lever")
    lever.box((0, ARM, 11.5), (3.2, 1.3, 25), "Steel", bevel=0.4, wear=0.9)
    lever.lathe([(2.6, -1.1), (2.6, 1.1), (0, 1.2)], "Steel", Frame((0, ARM, 23), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 24, 0.8)
    grip = Frame((0, ARM - 0.6, 23), (1, 0, 0), (0, 0, 1), (0, -1, 0))
    long = ARM - 0.6 + 4.4
    lever.lathe([(1.2, 0), (HANDLE - 0.1, 0.4), *[(HANDLE - (0.12 if k % 2 else 0), 0.6 + (long - 1.8) * k / 22) for k in range(23)], (HANDLE - 0.1, long - 1)], "Bakelite", grip, 28, 0.1, smooth=20)
    lever.lathe([(HANDLE - 0.1, long - 1), (HANDLE + 0.15, long - 0.9), (HANDLE + 0.15, long - 0.2), (1.2, long), (0, long)], "Red", grip, 28, 0.5)

    needle = Model("SM_Reactor_Needle")
    needle.plate(lambda s: [(-0.7 + s, -4 + s), (0.7 - s, -4 + s), (0.5 - s, 6), (0.12, 11.6 - s), (-0.12, 11.6 - s), (-0.5 + s, 6)], 0.2, "Red", FACE.at(c=-0.7), bevel=0.05, margin=0.1, wear=0)
    needle.lathe([(1.2, -0.7), (1.2, -0.3), (0.8, -0.1), (0, 0)], "Brass", FACE, 24, 0.2)
    dials = []
    for name in DIALS:
        m = Model(f"SM_Reactor_Dial_{name.title()}")
        dial(m, FACE.at(c=-0.6), 12.0, spot(name), "Reactor", None, glass=True)
        dials.append(m)
    return [body, lever, needle, *dials]


def build_reactor():
    return [*room(), *side_banks(), services(), vessel(), back_services(), core(), *console()]
