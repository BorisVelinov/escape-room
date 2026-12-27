"""Рисува снимките, бележката, графика и табелите за загадка 2 в една картинка. Нужни са Pillow и numpy.

Пускане: uv run --with pillow --with numpy python Tools/models/cabin_signs.py <път до Roboto-Bold.ttf>
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from cabin_layout import LAYOUT, SIZE

Image.MAX_IMAGE_PIXELS = None
ASSETS = Path(__file__).resolve().parents[2] / "SourceAssets"
OUT = ASSETS / "Textures"
RNG = np.random.default_rng(9)
PAPER, INK, BLACK, WHITE = (212, 203, 178), (28, 36, 78), (26, 25, 24), (224, 221, 210)


def cloud(w, h, cells):
    small = Image.fromarray((RNG.random((cells, cells)) * 255).astype(np.uint8))
    return np.asarray(small.resize((w, h), Image.BICUBIC)).astype(np.float32) / 255


def aged(tile, amount=0.2):
    """Петна, пожълтели ръбове и леко зърно."""
    w, h = tile.size
    data = np.asarray(tile).astype(np.float32) / 255
    y, x = np.mgrid[0:h, 0:w]
    edge = np.minimum(np.minimum(x, w - 1 - x), np.minimum(y, h - 1 - y)) / (0.12 * min(w, h))
    dark = 1 - amount * (0.6 * cloud(w, h, 5) + 0.4 * cloud(w, h, 24)) - amount * 0.7 * np.clip(1 - edge, 0, 1) ** 2
    data = data * dark[..., None] * np.array([1, 1 - amount * 0.1, 1 - amount * 0.35]) + RNG.normal(0, 0.008, (h, w, 1))
    return Image.fromarray((np.clip(data, 0, 1) * 255).astype(np.uint8))


def view(name, yaw, pitch, fov, w, h):
    """Обикновена снимка, изрязана от панорама."""
    pano = np.asarray(Image.open(ASSETS / "Downloads/panoramas" / f"{name}.jpg").convert("RGB"))
    H, W = pano.shape[:2]
    f = 0.5 * w / np.tan(np.radians(fov) / 2)
    x, y = np.meshgrid(np.arange(w) - w / 2, h / 2 - np.arange(h))
    p = np.radians(pitch)
    up, forward = y * np.cos(p) + f * np.sin(p), f * np.cos(p) - y * np.sin(p)
    lon, lat = np.arctan2(x, forward) + np.radians(yaw), np.arctan2(up, np.hypot(x, forward))
    return Image.fromarray(pano[np.clip((0.5 - lat / np.pi) * H, 0, H - 1).astype(int), ((lon / (2 * np.pi) + 0.5) * W).astype(int) % W])


def old_photo(image, warm=0.45):
    """Избледняла хартиена снимка."""
    data = np.asarray(image).astype(np.float32) / 255
    grey = data @ np.array([0.3, 0.59, 0.11])
    sepia = grey[..., None] * np.array([1.05, 0.93, 0.76])
    data = 0.07 + 0.84 * (data * (1 - warm) + sepia * warm)
    return Image.fromarray((np.clip(data, 0, 1) * 255).astype(np.uint8))


def main(font_path):
    sheet = Image.new("RGB", (SIZE, SIZE), PAPER)
    arm = np.zeros((SIZE, SIZE, 3), np.float32)
    arm[..., 0], arm[..., 1] = 1, 0.8
    bold = lambda size: ImageFont.truetype(font_path, size)
    hand = lambda size: ImageFont.truetype(str(ASSETS / "Downloads/fonts/BadScript-Regular.ttf"), size)

    def new(name, back):
        return Image.new("RGB", LAYOUT[name][2:], back)

    def put(name, tile, rough=0.8, metal=0.0):
        x, y, w, h = LAYOUT[name]
        sheet.paste(tile, (x, y))
        arm[y:y + h, x:x + w, 1], arm[y:y + h, x:x + w, 2] = rough, metal

    def line(tile, at, text, font, fill, anchor="mm", limit=0.92, stroke=0):
        d = ImageDraw.Draw(tile)
        while d.textlength(text, font=font) > tile.size[0] * limit:
            font = font.font_variant(size=font.size - 2)
        d.text(at, text, fill=fill, font=font, anchor=anchor, stroke_width=stroke, stroke_fill=fill)

    # Месингова табела с гравирани букви.
    w, h = LAYOUT["plate"][2:]
    brushed = RNG.random((h, 1)) * 0.1 + RNG.random((h, w)) * 0.05 + 0.25 * cloud(w, h, 7)
    base = np.clip((0.62 + brushed)[..., None] * np.array([0.86, 0.68, 0.36]), 0, 1)
    ink = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(ink)
    d.rounded_rectangle((26, 26, w - 27, h - 27), 14, outline=255, width=5)
    for text, size, y in (("НЕРЕЙ", 170, 150), ("Спусната на вода 14.09.2019", 66, 300), ("Екипаж 84", 66, 400)):
        d.text((w / 2, y), text, fill=255, font=bold(size), anchor="mm")
    cut = np.asarray(ink).astype(np.float32)[..., None] / 255
    shine = np.asarray(ink.transform((w, h), Image.AFFINE, (1, 0, -2, 0, 1, -2))).astype(np.float32)[..., None] / 255
    base = np.clip(base + 0.2 * np.clip(shine - cut, 0, 1), 0, 1) * (1 - cut) + np.array([0.05, 0.035, 0.02]) * cut
    put("plate", Image.fromarray((base * 255).astype(np.uint8)), 0.42, 1.0)
    x, y = LAYOUT["plate"][:2]
    arm[y:y + h, x:x + w, 1] += 0.3 * cut[..., 0] + 0.15 * cloud(w, h, 16)
    arm[y:y + h, x:x + w, 2] *= 1 - cut[..., 0]

    # График на вахтите: само началото на патрула е четливо, останалото са драскулки в таблица.
    tile = new("schedule", (226, 220, 200))
    d = ImageDraw.Draw(tile)
    line(tile, (256, 62), "ГРАФИК", bold(64), BLACK)
    line(tile, (256, 128), "Начало на патрула:", bold(44), BLACK)
    line(tile, (256, 204), "15.10", bold(92), (140, 26, 20))
    for row in range(10):
        y = 268 + row * 41
        d.line((34, y, 478, y), fill=(90, 90, 90), width=2)
        if row < 9:
            for x0, x1 in ((46, 150), (180, 300), (330, 460)):
                end = x0 + int(RNG.integers(50, x1 - x0))
                d.line([(x, y + 22 + 5 * np.sin(x * 0.45 + row) + RNG.normal(0, 1.5)) for x in range(x0, end, 4)], fill=INK, width=3)
    for x in (34, 164, 314, 478):
        d.line((x, 268, x, 268 + 9 * 41), fill=(90, 90, 90), width=2)
    put("schedule", aged(tile))

    tile = new("note", (222, 212, 178))
    for y, text in ((74, "Кодът е денят, в който"), (184, "„Нерей“ за пръв път"), (278, "докосна водата.")):
        line(tile, (256, y), text, hand(56), INK, stroke=1)
    put("note", aged(tile, 0.28))

    # Снимката с тортата: бяла рамка и надпис на ръка.
    tile = new("cake", (226, 220, 204))
    cake = Image.open(OUT / "Cake.png").convert("RGB")
    tile.paste(old_photo(cake.resize((592, 370), Image.LANCZOS), 0.35), (24, 22))
    # Цифрите се пишат една по една, за да не се слеят.
    d, x = ImageDraw.Draw(tile), 34
    for piece in ("Рожден ден на капитана,", " ", "2", "2", ".", "0", "3"):
        for shift in (0, 1):
            d.text((x + shift, 434), piece, fill=(14, 20, 58), font=hand(44), anchor="lm")
        x += d.textlength(piece, font=hand(44)) + 4
    put("cake", aged(tile, 0.18), 0.35)
    for name, source, yaw, pitch, fov in (("coast", "white_cliff_top", -118, -4, 62), ("lake", "gray_pier", -52, 2, 66)):
        w, h = LAYOUT[name][2:]
        tile = new(name, (226, 220, 204))
        tile.paste(old_photo(view(source, yaw, pitch, fov, w - 44, h - 44)), (22, 22))
        put(name, aged(tile, 0.18), 0.35)

    tile = new("card", (196, 200, 196))
    d = ImageDraw.Draw(tile)
    d.rectangle((0, 0, 384, 64), fill=(22, 52, 84))
    line(tile, (192, 32), "НЕРЕЙ", bold(48), WHITE)
    line(tile, (236, 112), "КАРТА", bold(46), BLACK)
    line(tile, (236, 158), "ЗА ДОСТЪП", bold(40), BLACK)
    d.rounded_rectangle((26, 98, 86, 144), 6, fill=(190, 150, 60), outline=(90, 70, 30), width=2)
    d.line((26, 121, 86, 121), fill=(90, 70, 30), width=2)
    d.line((56, 98, 56, 144), fill=(90, 70, 30), width=2)
    d.rectangle((0, 196, 384, 240), fill=(170, 34, 26))
    put("card", tile, 0.35)

    tile = new("logbook", (206, 194, 158))
    ImageDraw.Draw(tile).rectangle((12, 12, 371, 275), outline=BLACK, width=5)
    line(tile, (192, 104), "ДНЕВНИК", bold(62), BLACK)
    line(tile, (192, 190), "на капитана", hand(54), INK, stroke=1)
    put("logbook", aged(tile, 0.3))

    tile = new("scribble", (224, 220, 204))
    d = ImageDraw.Draw(tile)
    for row in range(9):
        y, end = 40 + row * 30, int(RNG.integers(200, 350))
        d.line([(x, y + 6 * np.sin(x * 0.4 + row * 2) + RNG.normal(0, 1.8)) for x in range(28, end, 4)], fill=INK, width=3)
    put("scribble", aged(tile))

    for name, text in (("cabin", "КАПИТАН"), ("canteen", "СТОЛОВА")):
        tile = new(name, (24, 26, 28))
        ImageDraw.Draw(tile).rounded_rectangle((8, 8, 503, 151), 12, outline=WHITE, width=5)
        line(tile, (256, 80), text, bold(92), WHITE, limit=0.86)
        put(name, aged(tile, 0.25), 0.45)
    tile = new("steam", (140, 24, 18))
    ImageDraw.Draw(tile).rounded_rectangle((10, 10, 629, 341), 16, outline=WHITE, width=7)
    line(tile, (320, 124), "КОРИДОР С ПАРА", bold(76), WHITE, limit=0.86)
    line(tile, (320, 236), "Достъп с карта", bold(62), WHITE, limit=0.86)
    put("steam", aged(tile, 0.3), 0.5)

    tile = new("reader", (20, 21, 23))
    d = ImageDraw.Draw(tile)
    line(tile, (128, 330), "КАРТА", bold(58), WHITE)
    for r in (34, 62, 90):
        d.arc((128 - r, 190 - r, 128 + r, 190 + r), 215, 325, fill=WHITE, width=9)
    d.rounded_rectangle((84, 196, 172, 252), 8, outline=WHITE, width=8)
    put("reader", tile, 0.4)

    # Морска карта: дълбочини, бряг и курс. Без имена на места.
    w, h = LAYOUT["chart"][2:]
    land = 0.65 * cloud(w, h, 5) + 0.25 * cloud(w, h, 12) + 0.1 * cloud(w, h, 40)
    data = np.where(land[..., None] > 0.62, np.array([0.76, 0.68, 0.46]), np.array([0.72, 0.79, 0.8]))
    for level in np.arange(0.3, 0.63, 0.045):
        data = np.where((np.abs(land - level) < 0.0024)[..., None], np.array([0.36, 0.5, 0.58]), data)
    data = np.where((np.abs(land - 0.62) < 0.004)[..., None], np.array([0.15, 0.13, 0.1]), data)
    tile = Image.fromarray((data * 255).astype(np.uint8))
    d = ImageDraw.Draw(tile)
    for k in range(1, 8):
        d.line((k * w / 8, 0, k * w / 8, h), fill=(130, 140, 140), width=1)
    for k in range(1, 5):
        d.line((0, k * h / 5, w, k * h / 5), fill=(130, 140, 140), width=1)
    # Курсът се държи далеч от сушата: във всяка колона избира най-дълбокото място близо до предишното.
    course = [(60, 60 + int(np.argmin(land[60:h - 60, 60])))]
    for x in range(260, w - 40, 175):
        low, high = max(50, course[-1][1] - 110), min(h - 50, course[-1][1] + 110)
        course.append((x, low + int(np.argmin(land[low:high, x]))))
    d.line(course, fill=(160, 30, 24), width=5)
    for x, y in course:
        d.ellipse((x - 9, y - 9, x + 9, y + 9), outline=(160, 30, 24), width=4)
    d.rectangle((6, 6, w - 7, h - 7), outline=(60, 56, 50), width=5)
    put("chart", aged(tile, 0.3))

    tile = new("old_card", (176, 172, 150))
    d = ImageDraw.Draw(tile)
    d.rectangle((0, 0, 384, 64), fill=(92, 72, 34))
    line(tile, (192, 32), "СТОЛОВА", bold(44), WHITE)
    line(tile, (192, 116), "КАРТА ЗА ХРАНА", bold(38), BLACK)
    stamp = Image.new("L", (384, 240), 0)
    ImageDraw.Draw(stamp).text((192, 170), "ИЗТЕКЛА", fill=230, font=bold(66), anchor="mm")
    tile.paste((170, 30, 24), (0, 0), stamp.rotate(9, center=(192, 170)))
    put("old_card", aged(tile, 0.35), 0.45)

    tile = new("cook", (222, 214, 186))
    for y, text in ((84, "Вторият котлон"), (150, "прегрява. Не го"), (216, "оставяйте включен!"), (320, "Готвачът")):
        line(tile, (192, y), text, hand(44), INK, stroke=1)
    put("cook", aged(tile, 0.35))

    tile = new("aid", (28, 78, 48))
    d = ImageDraw.Draw(tile)
    d.ellipse((112, 10, 208, 106), fill=WHITE)
    for box in ((150, 26, 170, 90), (128, 48, 192, 68)):
        d.rectangle(box, fill=(28, 78, 48))
    line(tile, (160, 148), "АПТЕЧКА", bold(54), WHITE)
    put("aid", aged(tile, 0.3), 0.45)

    # Надписите по безела на часовника.
    tile = new("watch", (17, 17, 18))
    line(tile, (128, 12), "НЕРЕЙ    ЕКИПАЖ", bold(20), (190, 188, 178))
    put("watch", tile, 0.5)
    tile = new("keys", (17, 17, 18))
    line(tile, (44, 8), "СВЕТЛ.", bold(13), (190, 150, 60), limit=0.3)
    line(tile, (212, 8), "РЕЖИМ", bold(13), (190, 150, 60), limit=0.3)
    put("keys", tile, 0.5)

    # Гърбове на книги, една до друга.
    titles = ("НАВИГАЦИЯ", "МОРСКО ДЕЛО", "ОКЕАНОГРАФИЯ", "АСТРОНОМИЯ", "ЗВЕЗДЕН АТЛАС", "РЕЧНИК", "ФИЗИКА", "РАДИОТЕХНИКА",
              "МЕТЕОРОЛОГИЯ", "ИСТОРИЯ", "ШАХМАТ", "СТИХОВЕ", "РАЗКАЗИ")
    colors = ((52, 24, 18), (22, 38, 58), (24, 50, 44), (62, 44, 20), (28, 28, 34), (84, 26, 22), (40, 44, 30), (70, 56, 36))
    tile, (w, h) = new("books", BLACK), LAYOUT["books"][2:]
    wide = w / len(titles)
    for k, title in enumerate(titles):
        spine = Image.new("RGB", (h, round(wide)), colors[(k * 5 + 1) % len(colors)])
        d, gold = ImageDraw.Draw(spine), (196, 154, 74)
        for x in (18, 26, h - 27, h - 19):
            d.line((x, 0, x, wide), fill=gold, width=3)
        line(spine, (h / 2, wide / 2), title, bold(40), gold, limit=0.74)
        tile.paste(aged(spine, 0.35).rotate(90, expand=True), (round(k * wide), 0))
    put("books", tile, 0.55)

    tile = new("one", (222, 218, 204))
    line(tile, (64, 62), "1", bold(110), BLACK)
    put("one", tile, 0.6)
    # Загадка 6. Най-отдолу: така шумът по другите картинки не се сменя.
    tile = new("two", (222, 218, 204))
    line(tile, (56, 54), "2", bold(96), BLACK)
    put("two", tile, 0.6)
    tile = new("locker_tag", (222, 218, 204))
    line(tile, (128, 31), "ШКАФ 4", bold(50), BLACK)
    put("locker_tag", tile, 0.6)
    tile = new("officer_note", (212, 203, 178))
    line(tile, (128, 32), "Затова винаги сме двама.", hand(24), INK)
    put("officer_note", tile)

    sheet.filter(ImageFilter.GaussianBlur(0.4)).save(OUT / "T_Cabin.png")
    Image.fromarray((np.clip(arm, 0, 1) * 255).astype(np.uint8)).save(OUT / "T_Cabin_ARM.png")


if __name__ == "__main__":
    main(sys.argv[1])
