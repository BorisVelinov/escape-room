"""Мерките на реактора (по docs/LAYOUT.md) и къде е всяка картинка в T_Reactor. Ползват го Blender, картинките и Unreal."""

ROOM = (-2590, -1690, 300)      # X от, X до, половин ширина
WINDOW = {"x": -2100, "thick": 30, "half": 150, "low": 132, "high": 222}   # преградата с дебелото стъкло
VESSEL = (-2370, 0, 126)        # средата и радиусът на реактора
LAMPS = (-64, 64)               # лампичките на гъша шия над пулта, по Y

# Скалите са същите като в ReactorConsole.cpp: от 0 до 120, 270 градуса.
DIAL_MAXIMUM = 120
DIALS = {"power": ("МОЩНОСТ", 60, 70), "heat": ("ТЕМПЕРАТУРА", 50, 65), "pressure": ("НАЛЯГАНЕ", 35, 45)}
# Табелите до лостовете: същите текстове като в ReactorConsole.cpp.
LEVERS = {
    "lever_a": ("А", "ПРЪТИ", ("МОЩНОСТ +20", "ТЕМПЕРАТУРА +20", "НАЛЯГАНЕ +15")),
    "lever_b": ("Б", "ОХЛАЖДАНЕ", ("МОЩНОСТ −5", "ТЕМПЕРАТУРА −10")),
    "lever_v": ("В", "ПАРА", ("НАЛЯГАНЕ −10",)),
}
# Черни табелки по апаратите в залата.
PLATES = {"pump_1": "ПОМПА 1", "pump_2": "ПОМПА 2", "turbine": "ТУРБИНА", "vent": "ВЕНТИЛАЦИЯ", "feed": "ПОДХРАНВАНЕ", "battery": "БАТЕРИЯ", "drive": "ЗАДВИЖВАНЕ", "dose": "ДОЗИМЕТРИЯ"}
SMALL = {"volts": "V", "flow": "л/сек", "level": "%", "speed": "об/мин"}

SIZE = 2048
# име: (ляво, горе, ширина, височина) в пиксели
LAYOUT = {name: (680 * i, 0, 680, 680) for i, name in enumerate(DIALS)}
LAYOUT |= {name: (680 * i, 684, 672, 536) for i, name in enumerate(LEVERS)}
LAYOUT |= {name: (256 * i, 1224, 256, 256) for i, name in enumerate(SMALL)}
LAYOUT |= {name: (1024 + 512 * (i % 2), 1224 + 104 * (i // 2), 512, 104) for i, name in enumerate(PLATES)}
LAYOUT |= {"radiation": (0, 1480, 448, 560), "rules": (452, 1480, 420, 560), "keep_out": (1024, 1644, 1024, 200), "glass": (1024, 1848, 1024, 196)}


def spot(name):
    """UV: (ляво, горе, дясно, долу)."""
    x, y, w, h = LAYOUT[name]
    return x / SIZE, y / SIZE, (x + w) / SIZE, (y + h) / SIZE
