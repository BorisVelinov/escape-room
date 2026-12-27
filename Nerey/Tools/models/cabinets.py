"""Всички шкафове и чекмеджета, които се отварят, и какво има в тях. Без Blender и без Unreal: ползват го и двете.

wall показва накъде гледа играчът, който стои пред шкафа. along е мястото по стената в координатите на нивото, z е средата на вратичката.
"""

# накъде гледа играчът: (завъртане на лицето, посока надясно, посока навън)
WALLS = {"+x": (180, (0, 1), (-1, 0)), "-x": (0, (0, -1), (1, 0)), "+y": (-90, (-1, 0), (0, -1)), "-y": (90, (1, 0), (0, 1))}


class Cabinet:
    def __init__(self, name, folder, wall, plane, along, z, width, height, style, opening, depth=0, slide=0, start_open=False, angle=90):
        self.name, self.folder, self.wall, self.plane, self.along, self.z = name, folder, wall, plane, along, z
        self.width, self.height, self.style, self.opening = width, height, style, opening
        self.depth, self.slide, self.start_open, self.angle = depth, slide, start_open, angle

    @property
    def is_drawer(self):
        return self.opening == "drawer"

    @property
    def model(self):
        size = f"{self.width:g}x{self.height:g}".replace(".", "_")
        return f"SM_Drawer_{self.style}_{size}x{self.depth}" if self.is_drawer else f"SM_Leaf_{self.style}_{size}_{self.opening}"

    @property
    def yaw(self):
        return WALLS[self.wall][0]

    def point(self, right=0.0, up=0.0, inside=0.0):
        """Точка спрямо средата на вратичката: надясно за гледащия, нагоре и навътре в шкафа."""
        _, r, out = WALLS[self.wall]
        x, y = (self.plane, self.along) if self.wall.endswith("x") else (self.along, self.plane)
        return x + r[0] * right - out[0] * inside, y + r[1] * right - out[1] * inside, self.z + up

    @property
    def hinge(self):
        # Малко пред корпуса, за да не се трие вратичката в него.
        return self.point(inside=-0.65) if self.is_drawer else self.point(-self.width / 2 if self.opening == "L" else self.width / 2, inside=-0.65)

    @property
    def open_angle(self):
        return 0.0 if self.is_drawer else self.angle if self.opening == "L" else -self.angle


CABINETS = [Cabinet("Control_Cabinet", "Room", "+y", 164, 529, 42, 56, 66, "Vent", "L")]
# Всички са с панта отляво: така две отворени съседни вратички не се удрят.
for k in range(4):
    CABINETS.append(Cabinet(f"Galley_{k + 1}", "Canteen", "+x", 969, -402.75 + 46.5 * k, 46, 44.5, 74, "Metal", "L", start_open=k == 2, angle=90 if k else 84))
for k, y in enumerate((167, 230, 293)):
    CABINETS.append(Cabinet(f"Bunk_Drawer_{k + 1}", "Cabin", "-x", 800, y, 22, 60, 30, "Wood", "drawer", 60, 27))
    CABINETS.append(Cabinet(f"Bunk_Locker_{k + 1}", "Cabin", "-x", 768, y, 198, 61, 45, "Wood", "L"))
for k, (z, height) in enumerate(((60, 17), (41, 17), (18, 25))):
    CABINETS.append(Cabinet(f"Desk_Drawer_{k + 1}", "Cabin", "+x", 948, 306, z, 28, height, "Wood", "drawer", 50, 32))
CABINETS += [
    Cabinet("Safe_Cabinet_L", "Cabin", "+y", 292, 881.2, 46, 29, 76, "Wood", "L"), Cabinet("Safe_Cabinet_R", "Cabin", "+y", 292, 850.8, 46, 29, 76, "Wood", "R"),
    Cabinet("Wardrobe_Low_L", "Cabin", "-y", 152, 950.4, 48, 35, 82, "Wood", "L"), Cabinet("Wardrobe_Low_R", "Cabin", "-y", 152, 987.6, 48, 35, 82, "Wood", "R", angle=84),
    Cabinet("Wardrobe_Top_L", "Cabin", "-y", 152, 950.4, 150, 35, 114, "Wood", "L"), Cabinet("Wardrobe_Top_R", "Cabin", "-y", 152, 987.6, 150, 35, 114, "Wood", "R", angle=84),
]
# Бюрото в радиорубката: същите чекмеджета като на капитана. Лентата е в средното.
RADIO_DESK = {"x": (2186, 2400), "y": (62, 119), "top": 74, "pedestal": 2206}
for k, (z, height) in enumerate(((60, 17), (41, 17), (18, 25))):
    CABINETS.append(Cabinet(f"Radio_Drawer_{k + 1}", "Radio", "+y", 64, RADIO_DESK["pedestal"], z, 28, height, "Wood", "drawer", 50, 32))
# Ракетният отсек: редица от 6 шкафа. Отключва се само четвъртият.
MISSILE_LOCKERS = {"front": -509, "first": -470, "step": 40, "count": 6}
for k in range(MISSILE_LOCKERS["count"]):
    CABINETS.append(Cabinet(f"Missile_Locker_{k + 1}", "Missile", "+x", MISSILE_LOCKERS["front"], MISSILE_LOCKERS["first"] + MISSILE_LOCKERS["step"] * k, 93, 37, 168, "Metal", "L"))
BY_NAME = {c.name: c for c in CABINETS}

# Горният сандък в електроотсека: център, завъртане и височина на ръба, където е капакът.
CRATE = {"center": (610, -149, 30.6), "yaw": 86}

COOK_NOTE = "Вторият котлон прегрява.\nНе го оставяйте включен!\n\nГотвачът"
CHESS_NOTE = "Шах след вечеря: водя 3 на 2.\nДължиш ми един чай."

# Предмети за объркване: не вършат работа никъде.
# име, заглавие, описание, модел, шкаф, (надясно, навътре) за средата на предмета, (pitch, yaw спрямо шкафа, roll), текст за четене
DECOYS = (
    ("DA_Fuse_Burnt", "Изгорял бушон", "Почернял и спукан. Числото по него не се чете.", "SM_Fuse", "Control_Cabinet", (-6, 14), (90, 20, 0), ""),
    ("DA_Cook_Note", "Бележка от готвача", "Листче, откъснато от тефтер.", "SM_Cook_Note", "Galley_1", (4, 12), (90, 12, 0), COOK_NOTE),
    ("DA_Oil_Can", "Маслонка", "Почти празна.", "SM_small_oil_can_01", "Galley_4", (4, 14), (0, 140, 0), ""),
    ("DA_Medical_Tape", "Лейкопласт", "Наполовина използвана ролка.", "SM_medical_tape", "Galley_3", (-8, 12), (0, 20, 0), ""),
    ("DA_Old_Key", "Стар ключ", "Стоманен ключ без етикет. Не личи откъде е.", "SM_Old_Key", "Desk_Drawer_1", (6, 12), (0, 30, 0), ""),
    ("DA_Pocket_Watch", "Джобен часовник", "Спрял е. На капака няма надпис.", "SM_pocket_watch", "Desk_Drawer_1", (-6, 20), (0, 100, -90), ""),
    ("DA_Lighter", "Запалка", "Бензинът е свършил.", "SM_vintage_lighter", "Desk_Drawer_2", (6, 11), (0, 40, 0), ""),
    ("DA_Magnifier", "Лупа", "За дребния шрифт по картите.", "SM_magnifying_glass_01", "Desk_Drawer_2", (-4, 26), (0, 70, -90), ""),
    ("DA_Chess_Note", "Бележка за шаха", "Сгънато листче.", "SM_Chess_Note", "Desk_Drawer_3", (0, 14), (90, -8, 0), CHESS_NOTE),
    ("DA_Light_Bulb", "Крушка", "Жичката е скъсана.", "SM_lightbulb_01", "Bunk_Drawer_2", (8, 14), (80, 30, 0), ""),
    ("DA_Cigarette_Case", "Табакера", "Празна. Мирише на тютюн.", "SM_cigarette_case", "Bunk_Drawer_3", (-10, 14), (0, 25, 0), ""),
    ("DA_Medical_Box", "Аптечка", "Някой вече е взел всичко.", "SM_First_Aid", "Safe_Cabinet_L", (0, 16), (0, 8, 0), ""),
    ("DA_Rubber_Duck", "Гумено пате", "Талисман? На гърба има следи от зъби.", "SM_rubber_duck_toy", "Wardrobe_Top_L", (0, 14), (0, -20, 0), ""),
    ("DA_Old_Card", "Карта за столовата", "Срокът ѝ е изтекъл.", "SM_Old_Card", "Wardrobe_Top_R", (3, 12), (90, 15, 0), ""),
)
# В сандъка: (по дължината, по ширината) спрямо средата му.
CRATE_DECOYS = (
    ("DA_Screwdriver", "Отвертка", "Дръжката е напукана.", "SM_screwdriver", (-17, 5), (0, 70, 0)),
    ("DA_Wrench", "Тръбен ключ", "Нищо тук не му е по мярка.", "SM_pipe_wrench", (14, -5), (0, 25, -90)),
)
