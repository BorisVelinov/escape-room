"""Реакторният отсек с прости форми: контролната зала, прозорецът, реакторът зад него и пултът. Мерките са от docs/LAYOUT.md.

Стаята е направо в координатите на нивото. Частите на пулта са в осите на ReactorConsole.cpp: лицето е към +X, нулата е на пода до стената.
"""
import math

from passage import aft, deck, door_face, forward, panel, port, roof, starboard
from reactor_layout import DIALS, ROOM, VESSEL, WINDOW, spot
from room import flange
from shapes import FLOOR, Frame, Model, rounded

HOLE = rounded(2 * WINDOW["half"], WINDOW["high"] - WINDOW["low"], 12, (0, (WINDOW["high"] + WINDOW["low"]) / 2))
# Рамката на вратата е по-широка от отвора: отвореното крило минава до ръба му.
DOOR_GAP = rounded(112, 216, 22, (0, 102.2))
# Лице към гледащия: a е надясно за него.
FACE = Frame((0, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0))


def room():
    x0, x1, half = ROOM
    walls, floors, glass = Model("SM_Reactor_Walls"), Model("SM_Reactor_Floor"), Model("SM_Reactor_Glass")
    panel(walls, port(-half), x0, x1, 0, 240, 200)
    panel(walls, starboard(half), x0, x1, 0, 240, 200)
    panel(walls, aft(x0), -half, half, 0, 240, 150)
    # Преградата към ракетния отсек е от passage.py, тук е само боята откъм залата.
    door_face(walls, forward(x1), -half, half, thin=True, hole=DOOR_GAP)
    roof(walls, x0, x1, -half, half, 240)
    deck(floors, x0, x1, -half, half)

    front, thick = aft(WINDOW["x"]), WINDOW["thick"]
    walls.plate(lambda s: [(-half - 8, -8), (half + 8, -8), (half + 8, 248), (-half - 8, 248)], thick, "PaintUpper", front.at(c=-thick), HOLE, bevel=0.2, wear=0)
    walls.box((0, 52, 0.2), (2 * half, 104, 0.4), "PaintLower", front, bevel=0.05, wear=0)
    walls.box((0, 105.5, 0.25), (2 * half, 3, 0.5), "PaintStripe", front, bevel=0.05, wear=0.3)
    middle = (WINDOW["high"] + WINDOW["low"]) / 2
    outer = rounded(2 * WINDOW["half"] + 16, WINDOW["high"] - WINDOW["low"] + 16, 18, (0, middle))
    walls.plate(outer, 3, "PaintDoor", front, HOLE, bevel=0.6, margin=1.2)
    for k in range(13):
        a = -WINDOW["half"] + 2 * WINDOW["half"] * k / 12
        for b in (WINDOW["low"] - 4, WINDOW["high"] + 4):
            walls.bolt(front.at(a, b, 3), 1.2)
    glass.box((WINDOW["x"] - thick / 2, 0, middle), (8, 2 * WINDOW["half"] + 2, WINDOW["high"] - WINDOW["low"] + 2), "Clear_glass", bevel=0.2, wear=0)
    return [walls, floors, glass]


def vessel():
    m = Model("SM_Reactor_Vessel")
    x, y, r = VESSEL
    base = FLOOR.at(x, y)
    m.lathe([(r + 22, 0), (r + 22, 16), (r, 18)], "PaintDoor", base, 64, 0.5)
    m.lathe([(r, 16), (r, 142)], "PaintGrey", base, 64, 0.2)
    m.lathe([(r, 142), (r + 14, 143), (r + 14, 157), (r, 158)], "Steel", base, 64, 0.6)
    m.lathe([(r, 157), (r * 0.94, 176), (r * 0.74, 194), (r * 0.4, 205), (0, 208)], "PaintGrey", base, 64, 0.2, smooth=60)
    for k in range(24):
        a = 2 * math.pi * k / 24
        m.bolt(FLOOR.at(x + math.cos(a) * (r + 7), y + math.sin(a) * (r + 7), 157), 2.2)
    for k in range(6):
        a = 2 * math.pi * k / 6
        m.tube([(x + math.cos(a) * 45, y + math.sin(a) * 45, 190), (x + math.cos(a) * 45, y + math.sin(a) * 45, 244)], 5, "Steel", sides=16)
    for side in (-1, 1):
        # Помпа и двете ѝ тръби.
        px, py = x - 60, side * 225
        m.lathe([(38, 0), (38, 10), (30, 12), (30, 96), (24, 108), (0, 112)], "PipeGreen", FLOOR.at(px, py), 36, 0.4)
        for z, radius, mat in ((60, 13, "PipeBlue"), (122, 11, "Red")):
            m.tube([(x, side * (r - 6), z), (x, py, z), (px, py, z)], radius, mat, sides=24, bend=24)
            flange(m, Frame((x, side * (r + 26), z), (1, 0, 0), (0, 0, 1), (0, side, 0)), radius, mat)
    return m


def console():
    """Плотът, наклонената плоскост с уредите и основите на лостовете."""
    body, lever, needle = Model("SM_Reactor_Console"), Model("SM_Reactor_Lever"), Model("SM_Reactor_Needle")
    body.box((37, 0, 41), (74, 176, 82), "PaintGrey", bevel=1)
    body.box((38, 0, 83), (76, 180, 2), "Rubber", bevel=0.4, wear=0)
    tilt = math.radians(16)
    sheet = Frame((15, 0, 108), (0, -1, 0), (-math.sin(tilt), 0, math.cos(tilt)), (math.cos(tilt), 0, math.sin(tilt)))
    body.box((0, 0, -5), (176, 44, 10), "PaintGrey", sheet, bevel=1)
    body.box((46, 0, 1), (67, 32, 2), "Rubber", sheet, bevel=0.4, wear=0)
    for y in (69, 17, -35):
        for side in (-1, 1):
            # Двете бузи, между които се движи лостът.
            body.lathe([(9, -1), (9, 1), (0, 1)], "Steel", Frame((40, y + side * 3.4, 84), (1, 0, 0), (0, 0, 1), (0, side, 0)), 32, 0.4)
        # Поставката на табелата, наклонена като нея.
        lean = math.radians(28)
        rest = Frame((40, y - 25, 92), (0, -1, 0), (-math.cos(lean), 0, math.sin(lean)), (math.sin(lean), 0, math.cos(lean)))
        body.box((0, 0, -1.2), (34.6, 27.6, 2), "Steel", rest, bevel=0.3)
        low = math.radians(35)
        rest = Frame((67.5, y, 87), (0, -1, 0), (-math.cos(low), 0, math.sin(low)), (math.sin(low), 0, math.cos(low)))
        body.box((0, 0, -1.2), (11, 11, 2), "PaintGrey", rest, bevel=0.3)

    lever.box((0, 0, 11), (2.4, 2.2, 22), "Steel", bevel=0.4)
    lever.tube([(0, -6.5, 23), (0, 6.5, 23)], 2.3, "Red", sides=20, wear=0.3)
    needle.plate(lambda s: [(-0.8 + s, -4 + s), (0.8 - s, -4 + s), (0.6 - s, 6), (0.14, 11.6 - s), (-0.14, 11.6 - s), (-0.6 + s, 6)], 0.25, "Red", FACE, bevel=0.05, margin=0.1, wear=0)
    needle.lathe([(1.5, 0), (1.5, 0.5), (1, 0.7), (0, 0.8)], "Brass", FACE, 24, 0.2)
    dials = []
    for name in DIALS:
        m = Model(f"SM_Reactor_Dial_{name.title()}")
        m.box((0, 0, -0.6), (28, 28, 1.6), "Rubber", FACE, bevel=0.4, wear=0)
        m.picture(26.4, 26.4, spot(name), "Reactor", FACE.at(c=0.35))
        dials.append(m)
    return [body, lever, needle, *dials]


def build_reactor():
    return [*room(), vessel(), *console()]
