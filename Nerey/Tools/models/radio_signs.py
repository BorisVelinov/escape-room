"""Рисува лицата на апаратите, морзовата таблица, телеграмата и табелите на загадка 4 (T_Radio). Нужни са Pillow и numpy.

Пускане: uv run --with pillow --with numpy python Tools/models/radio_signs.py <път до Roboto-Bold.ttf>
"""
import math
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from cabin_signs import ASSETS, OUT, aged
from radio_layout import LAYOUT, SIZE

PAPER, INK, BLACK, WHITE, PANEL = (214, 205, 178), (30, 38, 82), (26, 25, 24), (214, 210, 196), (30, 32, 32)
RNG = np.random.default_rng(21)


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), PAPER)
    arm = np.zeros((SIZE, SIZE, 3), np.float32)
    arm[..., 0], arm[..., 1] = 1, 0.8
    bold = lambda size: ImageFont.truetype(font_path, size)
    hand = lambda size: ImageFont.truetype(str(ASSETS / "Downloads/fonts/BadScript-Regular.ttf"), size)

    def new(name, back):
        tile = Image.new("RGB", LAYOUT[name][2:], back)
        return tile, ImageDraw.Draw(tile)

    def put(name, tile, rough=0.8):
        x, y, w, h = LAYOUT[name]
        sheet.paste(tile, (x, y))
        arm[y:y + h, x:x + w, 1] = rough

    def screws(d, w, h):
        for x in (22, w - 23):
            for y in (22, h - 23):
                d.ellipse((x - 10, y - 10, x + 10, y + 10), fill=(120, 118, 110))
                d.line((x - 7, y - 4, x + 7, y + 4), fill=(40, 40, 40), width=4)

    # Долният панел на магнетофона: 44 x 16 см, 32 точки на сантиметър. Местата са като в TapeRecorder.cpp.
    tile, d = new("recorder", PANEL)
    w, h = tile.size
    at = lambda a, b: (w / 2 + a * 32, h / 2 - (b - 9.5) * 32)
    d.rounded_rectangle((8, 8, w - 9, h - 9), 14, outline=(150, 146, 134), width=4)
    screws(d, w, h)
    d.text(at(-16, 14.4), "ПУСК / СТОП", fill=WHITE, font=bold(46), anchor="mm")
    d.text(at(11, 2.9), "ФИЛТЪР", fill=WHITE, font=bold(50), anchor="mm")
    d.text(at(-4.5, 14.4), "СИГНАЛ", fill=WHITE, font=bold(40), anchor="mm")
    d.arc((*at(11 - 4.5, 9.5 + 4.5), *at(11 + 4.5, 9.5 - 4.5)), 170, 370, fill=WHITE, width=5)
    for k in range(1, 6):
        turn = math.radians((k - 3) * 50)
        ray = lambda r: at(11 + math.sin(turn) * r, 9.5 + math.cos(turn) * r)
        d.line((ray(4.0), ray(5.0)), fill=WHITE, width=8)
        d.text(ray(6.2), str(k), fill=WHITE, font=bold(62), anchor="mm")
    put("recorder", aged(tile, 0.22), 0.5)

    # Долният панел на радиостанцията: 52 x 19.5 см, 27 точки на сантиметър. Долният ръб е на 1.8 см.
    tile, d = new("set", PANEL)
    w, h = tile.size
    at = lambda a, b: (w / 2 + a * 27, h - (b - 1.8) * 27)
    screws(d, w, h)
    x0, y0 = at(-10, 20.4)
    x1, y1 = at(18, 15.4)
    d.rectangle((x0, y0, x1, y1), fill=(226, 196, 120))
    for k in range(61):
        x = x0 + 24 + (x1 - x0 - 48) * k / 60
        d.line((x, y1 - 8, x, y1 - (46 if k % 10 == 0 else 32 if k % 5 == 0 else 22)), fill=BLACK, width=4 if k % 10 == 0 else 2)
        if k % 10 == 0:
            d.text((x, y0 + 50), str(2 + k // 5), fill=BLACK, font=bold(40), anchor="mm")
    d.text((x0 + 60, y0 + 16), "МХц", fill=(120, 30, 20), font=bold(24), anchor="mm")
    d.line((x0 + (x1 - x0) * 0.63, y0 + 4, x0 + (x1 - x0) * 0.63, y1 - 4), fill=(170, 24, 16), width=6)
    for a, text in ((-6, "СИЛА"), (2, "ОБХВАТ"), (13, "НАСТРОЙКА"), (22, "МРЕЖА")):
        d.text(at(a, 3.1), text, fill=WHITE, font=bold(32), anchor="mm")
    for a in (-6, 2):
        for k in range(9):
            t = math.radians(-120 + 30 * k)
            d.line((at(a + math.sin(t) * 2.4, 8.5 + math.cos(t) * 2.4), at(a + math.sin(t) * 3.1, 8.5 + math.cos(t) * 3.1)), fill=WHITE, width=4)
    put("set", aged(tile, 0.22), 0.5)

    # Таблицата: дебели тирета и едри точки, за да се чете от магнетофона.
    tile, d = new("morse", PAPER)
    w, h = tile.size
    d.rectangle((18, 18, w - 19, h - 19), outline=BLACK, width=5)
    d.text((w / 2, 74), "МОРЗОВ КОД", fill=BLACK, font=bold(66), anchor="mm")
    d.line((50, 122, w - 50, 122), fill=BLACK, width=4)
    for digit in range(10):
        y = 166 + digit * 67
        d.text((100, y), str(digit), fill=(140, 26, 18), font=bold(66), anchor="mm")
        for k in range(5):
            x = 210 + k * 88
            if digit == 0 or (k >= digit if digit <= 5 else k < digit - 5):
                d.rectangle((x - 30, y - 7, x + 30, y + 7), fill=BLACK)
            else:
                d.ellipse((x - 11, y - 11, x + 11, y + 11), fill=BLACK)
    put("morse", aged(tile, 0.3))

    # Телеграмата: лепени ленти върху бланка.
    tile, d = new("telegram", (206, 190, 150))
    w, h = tile.size
    d.rectangle((14, 14, w - 15, h - 15), outline=(150, 40, 30), width=4)
    d.text((w / 2, 58), "ТЕЛЕГРАМА", fill=(150, 40, 30), font=bold(54), anchor="mm")
    d.line((30, 98, w - 30, 98), fill=(150, 40, 30), width=3)
    for k, text in enumerate(("ДЕФЕКТЪТ Е ИЗВЕСТЕН.", "ИЗКЛЮЧВАНЕТО СЕ ЗАБРАНЯВА.", "ЦЕРБЕР ОСТАВА АКТИВЕН.")):
        font = bold(33)
        strip = Image.new("RGBA", (int(d.textlength(text, font=font)) + 30, 56), (228, 222, 204, 255))
        ImageDraw.Draw(strip).text((15, 28), text, fill=(20, 20, 26), font=font, anchor="lm")
        strip = strip.rotate(float(RNG.uniform(-0.8, 0.8)), expand=True, resample=Image.BICUBIC)
        tile.paste(strip, (34 + int(RNG.integers(0, 10)), 140 + k * 82), strip)
    put("telegram", aged(tile, 0.3))

    def plate(name, text, size, back=BLACK, ink=WHITE, rough=0.5):
        tile, d = new(name, back)
        w, h = tile.size
        edge = max(4, h // 24)
        d.rounded_rectangle((edge, edge, w - edge - 1, h - edge - 1), h // 10, outline=ink, width=max(2, h // 36))
        d.text((w / 2, h / 2), text, fill=ink, font=bold(size), anchor="mm")
        put(name, aged(tile, 0.25), rough)
    plate("reactor", "РЕАКТОР", 140, (206, 158, 28), BLACK)
    plate("cerberus", "ЦЕРБЕР", 84, (24, 24, 25), (206, 60, 34))
    plate("recorder_name", "МАГНЕТОФОН", 38)
    plate("set_name", "РАДИОСТАНЦИЯ", 38)
    tile, d = new("tape", (222, 216, 196))
    d.text((192, 64), "Ден 70. Капитанът", fill=INK, font=hand(42), anchor="mm")
    put("tape", aged(tile, 0.25))

    # Предпазители и надписи по шкафа с апаратура
    tile, d = new("rack", PANEL)
    for k, text in enumerate(("УСИЛВАТЕЛ", "ПРИЕМНИК", "ПРЕДАВАТЕЛ", "ЗАХРАНВАНЕ")):
        d.text((128 + k * 256, 80), text, fill=WHITE, font=bold(36), anchor="mm")
    put("rack", aged(tile, 0.2), 0.5)

    def scribbles(d, x0, x1, y):
        """Неразчетен почерк: думи от дребни вълнички."""
        x = x0
        while x < x1 - 30:
            wide = int(RNG.integers(24, 90))
            points = [(x + t, y + 7 * math.sin(t * 0.55 + RNG.uniform(0, 1)) * RNG.uniform(0.4, 1)) for t in range(0, min(wide, x1 - x), 3)]
            d.line(points, fill=INK, width=2)
            x += wide + int(RNG.integers(10, 20))
    tile, d = new("journal", PAPER)
    d.text((232, 48), "РАДИОЖУРНАЛ", fill=BLACK, font=bold(42), anchor="mm")
    for y in range(90, 640, 40):
        d.line((24, y, 440, y), fill=(130, 128, 116), width=2)
    d.line((120, 90, 120, 640), fill=(130, 128, 116), width=2)
    for k in range(11):
        d.text((72, 110 + k * 40), f"{(8 + k * 2) % 24:02d}:00", fill=INK, font=hand(26), anchor="mm")
        scribbles(d, 136, 430, 112 + k * 40)
    put("journal", aged(tile, 0.3))
    tile, d = new("frequencies", (222, 214, 160))
    for k in range(6):
        scribbles(d, 30, int(RNG.integers(260, 420)), 50 + k * 46)
    put("frequencies", aged(tile, 0.3))

    sheet.filter(ImageFilter.GaussianBlur(0.4)).save(OUT / "T_Radio.png")
    Image.fromarray((np.clip(arm, 0, 1) * 255).astype(np.uint8)).save(OUT / "T_Radio_arm.png")


if __name__ == "__main__":
    main(sys.argv[1])
