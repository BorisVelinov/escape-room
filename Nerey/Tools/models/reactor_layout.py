"""Мерките на реактора (по docs/LAYOUT.md) и къде е всяка картинка в T_Reactor. Ползват го Blender, картинките и Unreal."""

ROOM = (-2590, -1690, 300)      # X от, X до, половин ширина
WINDOW = {"x": -2100, "thick": 30, "half": 150, "low": 132, "high": 222}   # преградата с дебелото стъкло
VESSEL = (-2370, 0, 118)        # средата и радиусът на реактора

# Скалите са същите като в ReactorConsole.cpp: от 0 до 120, 270 градуса.
DIAL_MAXIMUM = 120
DIALS = {"power": ("МОЩНОСТ", 60, 70), "heat": ("ТЕМПЕРАТУРА", 50, 65), "pressure": ("НАЛЯГАНЕ", 35, 45)}

SIZE = 2048
# име: (ляво, горе, ширина, височина) в пиксели
LAYOUT = {name: (1024 * (i % 2), 1024 * (i // 2), 1024, 1024) for i, name in enumerate(DIALS)}


def spot(name):
    """UV: (ляво, горе, дясно, долу)."""
    x, y, w, h = LAYOUT[name]
    return x / SIZE, y / SIZE, (x + w) / SIZE, (y + h) / SIZE
