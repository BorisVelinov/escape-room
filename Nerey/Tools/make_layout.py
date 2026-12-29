"""Схемите на подводницата за docs/LAYOUT.md. Проверява и дали всичко се побира в корпуса и дали нещо не влиза в друго.

Размерите са в сантиметри и в координатите на нивото: +X е към носа, +Y е десният борд, Z = 0 е подът на средната палуба.
Пускане от корена: python Nerey/Tools/make_layout.py
"""
import math
import sys
from pathlib import Path

DOCS = Path(__file__).resolve().parents[2] / "docs" / "layout"

RADIUS, SHELL, AXIS = 600, 20, 50   # външен радиус, дебелина на корпуса, височина на оста му
WALL = 12                           # толкова място иска стената около всяко помещение
NOSE, STERN = 3700, -4700

DONE, NEW, LATER, CLOSED = "готово", "готово, прости форми", "по-късен етап", "запечатано"
COLORS = {DONE: "#bfe3c4", NEW: "#a9cdf5", LATER: "#e6e0f3", CLOSED: "#d3d3d3"}

# Отсеци: (име, от X, до X). Между тях са дебелите прегради.
SECTIONS = (("ТУРБИНЕН", -4100, -2620), ("РЕАКТОРЕН", -2590, -1690), ("РАКЕТЕН", -1660, -464), ("ЖИЛИЩЕН", -434, 1008),
            ("ПАРА", 1034, 2070), ("КОМАНДЕН", 2100, 2740), ("ТОРПЕДЕН", 2770, 3500))

# Помещения: (име, състояние, X, Y, Z)
ROOMS = (
    ("Турбинен", CLOSED, (-4100, -2620), (-300, 300), (-300, 240)),
    ("5 Реактор", NEW, (-2590, -1690), (-300, 300), (0, 240)),
    ("6 Ракетен", NEW, (-1660, -464), (-500, 500), (0, 240)),
    ("7 Баласт", DONE, (-1660, -464), (-400, 400), (-300, -60)),
    ("1 Електроотсек", DONE, (-420, 280), (-200, 200), (-300, -60)),
    ("Стълбище", NEW, (294, 700), (-100, 100), (-300, 240)),
    ("Коридор", DONE, (714, 1008), (-100, 100), (0, 240)),
    ("2 Столова", DONE, (725, 1008), (-430, -112), (0, 240)),
    ("2 Каюта", DONE, (725, 1008), (112, 330), (0, 240)),
    ("3 Коридор с пара", DONE, (1034, 2086), (-80, 80), (0, 240)),
    ("4 Радиорубка", DONE, (2100, 2426), (-120, 120), (0, 240)),
    ("Тамбур", NEW, (2440, 2740), (-160, 160), (0, 240)),
    ("Обходен проход", NEW, (-450, 2640), (360, 500), (0, 225)),
    ("Завой", NEW, (2500, 2640), (172, 348), (0, 225)),
    ("8 Мостик", DONE, (2100, 2740), (-250, 250), (300, 520)),
    ("Торпеден", CLOSED, (2770, 3500), (-300, 300), (-300, 240)),
)
LANDING = ("9 Люкове", DONE, (2210, 2480), (-110, 110), (532, 750))
CAPSULE = ("9 Капсула", DONE, (2495, 2745), (-110, 110), (535, 750))
TOWER = (2200, 2800, 1050)
SHAFTS = [(x, y) for x in (-800, -1200) for y in (-170, 170)]
SHAFT = 105
GRILLE = ((-1450, -850), (-500, -300))


def half_width(z):
    r = RADIUS - SHELL
    return math.sqrt(max(0, r * r - (z - AXIS) ** 2))


def check():
    problems = []
    for name, _, _, y, z in ROOMS:
        for level in (z[0] - 15, z[1] + 15):
            need, have = max(abs(v) for v in y) + WALL, half_width(level)
            if need > have:
                problems.append(f"{name}: иска {need:.0f} см встрани на височина {level}, а корпусът дава {have:.0f}")
    for i, a in enumerate(ROOMS):
        for b in ROOMS[i + 1:]:
            if all(min(p[1], q[1]) - max(p[0], q[0]) > 0 for p, q in zip(a[2:], b[2:])):
                problems.append(f"{a[0]} влиза в {b[0]}")
    for x, y in SHAFTS:
        if math.hypot(abs(y) + SHAFT, 0) > half_width(AXIS + 480):
            problems.append(f"Шахта ({x}, {y}) не се побира")
    return problems


class Drawing:
    """Носът е вдясно. down е посоката на втората ос надолу по листа."""

    def __init__(self, width, height):
        self.size, self.parts = (width, height), []

    def rect(self, x, y, w, h, fill, stroke="#333", extra=""):
        self.parts.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="{fill}" stroke="{stroke}" {extra}/>')

    def line(self, points, stroke="#333", width=1.5, extra=""):
        self.parts.append(f'<polyline points="{" ".join(f"{x:.1f},{y:.1f}" for x, y in points)}" fill="none" stroke="{stroke}" stroke-width="{width}" {extra}/>')

    def text(self, x, y, value, size=13, anchor="middle", extra=""):
        self.parts.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" text-anchor="{anchor}" fill="#111" {extra}>{value}</text>')

    def raw(self, value):
        self.parts.append(value)

    def save(self, name):
        w, h = self.size
        DOCS.mkdir(parents=True, exist_ok=True)
        body = "\n".join(self.parts)
        (DOCS / name).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" font-family="Segoe UI, Arial, sans-serif">\n'
                                 f'<rect width="{w}" height="{h}" fill="#fff"/>\n{body}\n</svg>\n', encoding="utf-8", newline="\n")


SCALE = 0.16
LEFT = 40


def sx(x):
    return LEFT + (x - STERN) * SCALE


def compass(d, y):
    d.text(LEFT, y, "◄ КЪРМА", 16, "start", 'font-weight="bold"')
    d.text(sx(NOSE), y, "НОС ►", 16, "end", 'font-weight="bold"')


def ruler(d, y):
    d.line([(sx(-4000), y), (sx(-3000), y)], width=3)
    d.text(sx(-3500), y - 6, "10 м")


def room_label(d, name, x0, x1, y0, y1):
    width, height = x1 - x0, y1 - y0
    words = name.split(" ")
    lines = [name] if len(name) * 6.6 < width else words
    longest = max(len(w) for w in lines)
    size = min(12, max(7.5, width / longest / 0.6))
    if len(lines) * size * 1.15 > height:
        lines, size = [words[0]], min(12, height * 0.8)
    for i, one in enumerate(lines):
        d.text((x0 + x1) / 2, (y0 + y1) / 2 + size * 0.36 + (i - (len(lines) - 1) / 2) * size * 1.15, one, round(size, 1))


def hull_path(middle, scale):
    """Корпусът отстрани или отгоре: цилиндър със заоблен нос и стесняваща се кърма."""
    r = RADIUS * scale
    return (f'<path d="M {sx(-3900):.1f} {middle - r:.1f} L {sx(3100):.1f} {middle - r:.1f} C {sx(3500):.1f} {middle - r:.1f} {sx(NOSE):.1f} {middle - r * 0.5:.1f} {sx(NOSE):.1f} {middle:.1f} '
            f'C {sx(NOSE):.1f} {middle + r * 0.5:.1f} {sx(3500):.1f} {middle + r:.1f} {sx(3100):.1f} {middle + r:.1f} L {sx(-3900):.1f} {middle + r:.1f} '
            f'C {sx(-4300):.1f} {middle + r:.1f} {sx(STERN):.1f} {middle + r * 0.3:.1f} {sx(STERN):.1f} {middle:.1f} C {sx(STERN):.1f} {middle - r * 0.3:.1f} {sx(-4300):.1f} {middle - r:.1f} {sx(-3900):.1f} {middle - r:.1f} Z" '
            f'fill="#f4f6f8" stroke="#222" stroke-width="3"/>')


def bulkheads(d, middle):
    for (_, _, a), (_, b, _) in zip(SECTIONS, SECTIONS[1:]):
        d.rect(sx(a), middle - RADIUS * SCALE + 1, max(3, (b - a) * SCALE), 2 * RADIUS * SCALE - 2, "#555", "none")


def side_view():
    d = Drawing(1424, 400)
    middle = 240
    sz = lambda z: middle - (z - AXIS) * SCALE
    d.text(712, 24, "Отстрани (поглед от десния борд)", 17, extra='font-weight="bold"')
    d.raw(f'<path d="M {sx(TOWER[0]):.1f} {sz(640):.1f} L {sx(TOWER[0] + 40):.1f} {sz(TOWER[2]):.1f} L {sx(TOWER[1] - 60):.1f} {sz(TOWER[2]):.1f} L {sx(TOWER[1]):.1f} {sz(640):.1f} Z" fill="#f4f6f8" stroke="#222" stroke-width="3"/>')
    d.raw(hull_path(middle, SCALE))
    bulkheads(d, middle)
    for name, state, x, y, z in (*ROOMS, LANDING, CAPSULE):
        # Проходът минава пред жилищния отсек: само очертание.
        if name in ("Обходен проход", "Завой", "2 Столова"):
            continue
        name = {"Коридор": "2 Каюта и столова", "2 Каюта": ""}.get(name, name)
        if not name:
            continue
        d.rect(sx(x[0]), sz(z[1]), (x[1] - x[0]) * SCALE, (z[1] - z[0]) * SCALE, COLORS[state])
        if "Ракетен" not in name and "Баласт" not in name:
            room_label(d, name, sx(x[0]), sx(x[1]), sz(z[1]), sz(z[0]))
    for x in sorted({x for x, _ in SHAFTS}):
        d.rect(sx(x - SHAFT), sz(550), 2 * SHAFT * SCALE, 1010 * SCALE, "#ffffff", "#333", 'fill-opacity="0.75"')
    d.text(sx(-1000), sz(120) + 4, "6", 14, extra='font-weight="bold"')
    d.text(sx(-1000), sz(-180) + 4, "7", 14, extra='font-weight="bold"')
    d.line([(sx(-450), sz(225)), (sx(2640), sz(225))], "#1f5fae", 1.6, 'stroke-dasharray="6 4"')
    d.line([(sx(-450), sz(0)), (sx(2640), sz(0))], "#1f5fae", 1.6, 'stroke-dasharray="6 4"')
    d.line([(sx(410), sz(-300)), (sx(630), sz(0))], "#a33", 3)
    d.line([(sx(2690), sz(0)), (sx(2690), sz(300))], "#a33", 3)
    d.line([(sx(-1362), sz(0)), (sx(-1362), sz(-300))], "#a33", 3)
    d.line([(sx(2372), sz(300)), (sx(2372), sz(532))], "#a33", 3)
    for name, a, b in SECTIONS:
        d.text(sx((a + b) / 2), middle + RADIUS * SCALE + 18, name, 12, extra='font-weight="bold"')
    compass(d, 60)
    ruler(d, 80)
    d.text(LEFT, 384, "Червено: стълби. Синьо прекъснато: обходният проход, който минава по десния борд пред жилищния отсек.", 12, "start")
    d.save("side.svg")


def plan(d, middle, title, level, route=()):
    sy = lambda y: middle + y * SCALE
    d.raw(hull_path(middle, SCALE))
    bulkheads(d, middle)
    d.text(LEFT, middle - RADIUS * SCALE - 8, title, 15, "start", 'font-weight="bold"')
    for name, state, x, y, z in ROOMS:
        if not (z[0] <= level < z[1]):
            continue
        d.rect(sx(x[0]), sy(y[0]), (x[1] - x[0]) * SCALE, (y[1] - y[0]) * SCALE, COLORS[state])
    if route:
        d.line([(sx(x), sy(y)) for x, y in route], "#c22", 2.2, 'marker-end="url(#a)"')
    for name, state, x, y, z in ROOMS:
        if name == "Завой" or not (z[0] <= level < z[1]):
            continue
        # Надписът стои над червената линия.
        y = (y[0] - 70, y[1] - 70) if route and name in ("3 Коридор с пара", "Обходен проход", "Стълбище", "Коридор", "1 Електроотсек") else y
        if name == "6 Ракетен":
            d.text(sx(-600), sy(-420), "6", 13, extra='font-weight="bold"')
        elif name == "Обходен проход":
            room_label(d, name, sx(1100), sx(2300), sy(y[0]), sy(y[1]))
        else:
            room_label(d, name, sx(x[0]), sx(x[1]), sy(y[0]), sy(y[1]))
    return sy


def top_view():
    d = Drawing(1424, 860)
    d.text(712, 24, "Отгоре, по палуби", 17, extra='font-weight="bold"')
    compass(d, 40)
    plan(d, 170, "ГОРНА ПАЛУБА (под на +3.00 м)", 400)
    d.raw('<defs><marker id="a" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="5" markerHeight="5" orient="auto"><path d="M0,0 L10,5 L0,10 z" fill="#c22"/></marker></defs>')
    route = [(620, 0), (2570, 0), (2570, 430), (-1560, 430), (-1560, 0), (-1960, 0)]
    sy = plan(d, 420, "СРЕДНА ПАЛУБА (под на 0.00 м)", 100, route)
    for x, y in SHAFTS:
        d.raw(f'<circle cx="{sx(x):.1f}" cy="{sy(y):.1f}" r="{SHAFT * SCALE:.1f}" fill="#fff" stroke="#333"/>')
    (x0, x1), (y0, y1) = GRILLE
    d.rect(sx(x0), sy(y0), (x1 - x0) * SCALE, (y1 - y0) * SCALE, COLORS[LATER], "#a33", 'stroke-width="2.5" stroke-dasharray="3 2"')
    d.text(sx((x0 + x1) / 2), sy((y0 + y1) / 2) + 4, "пулт, решетка", 10)
    d.rect(sx(-1362) - 7, sy(-400) - 3, 14, 6, "#c22", "none")
    sy = plan(d, 670, "ДОЛНА ПАЛУБА (под на -3.00 м)", -200, [(-250, 0), (560, 0)])
    for x, y in SHAFTS:
        d.raw(f'<circle cx="{sx(x):.1f}" cy="{sy(y):.1f}" r="{SHAFT * SCALE:.1f}" fill="#fff" stroke="#333"/>')
    d.text(LEFT, 800, "Червена линия: пътят 1 > 2 > 3 > 4 > обратно към кърмата > 5. Оттам обратно до пулта зад решетката и през люка до него (червената чертичка): под него е екранът „Край на прототипа“. Горе на листа е левият борд, долу десният.", 12, "start")
    ruler(d, 836)
    x = sx(-2700)
    for name, fill in COLORS.items():
        d.rect(x, 824, 18, 14, fill)
        d.text(x + 24, 836, name, 13, "start")
        x += 50 + 7.6 * len(name)
    d.save("top.svg")


def sections():
    d = Drawing(1424, 560)
    scale, y0 = 0.3, 340
    d.text(712, 24, "Напречни разрези (поглед към носа: ляв борд вляво, десен вдясно)", 17, extra='font-weight="bold"')
    for i, (title, at, extra) in enumerate((("Жилищен: каюта и столова", 860, None), ("Командният отсек", 2400, LANDING), ("Ракетният отсек", -1000, None))):
        cx = 240 + i * 470
        py = lambda z: y0 - (z - AXIS) * scale
        if extra:
            d.raw(f'<path d="M {cx - 50} {py(620):.1f} L {cx - 42} {py(TOWER[2] - 60):.1f} L {cx + 42} {py(TOWER[2] - 60):.1f} L {cx + 50} {py(620):.1f} Z" fill="#f4f6f8" stroke="#222" stroke-width="3"/>')
        d.raw(f'<circle cx="{cx}" cy="{y0}" r="{RADIUS * scale}" fill="#f4f6f8" stroke="#222" stroke-width="6"/>')
        rooms = [r for r in ROOMS if r[2][0] <= at <= r[2][1]]
        if i == 0:
            rooms += [r for r in ROOMS if r[0] == "1 Електроотсек"]
        for name, state, _, y, z in rooms + ([extra] if extra else []):
            d.rect(cx + y[0] * scale, py(z[1]), (y[1] - y[0]) * scale, (z[1] - z[0]) * scale, COLORS[state])
            if at == -1000:
                d.text(cx, py((z[0] + z[1]) / 2) + 5, name[0], 16, extra='font-weight="bold"')
                continue
            room_label(d, "Проход" if name == "Обходен проход" else name, cx + y[0] * scale, cx + y[1] * scale, py(z[1]), py(z[0]))
        if at == -1000:
            for y in sorted({y for _, y in SHAFTS}):
                d.rect(cx + (y - SHAFT) * scale, py(550), 2 * SHAFT * scale, 1010 * scale, "#fff", "#333", 'fill-opacity="0.8"')
                d.text(cx + y * scale, py(400), "шахта", 11)
        d.text(cx, 548, title, 14, extra='font-weight="bold"')
    d.save("sections.svg")


sys.stdout.reconfigure(encoding="utf-8")
found = check()
print(f"СХЕМА: {len(ROOMS)} помещения, {len(found)} проблема")
for p in found:
    print("СХЕМА:", p)
side_view()
top_view()
sections()
