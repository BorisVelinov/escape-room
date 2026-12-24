"""Предмети, с които се играе, лампите, ръката с часовника и моделите от Poly Haven."""
import math
from pathlib import Path

import bpy
from mathutils import Matrix, Vector, noise

from room import handwheel
from shapes import FACE_X, RNG, V, Frame, Model, rounded
from sign_layout import rect

DOWNLOADS = Path(__file__).resolve().parents[2] / "SourceAssets" / "Downloads" / "models"


# ------------------------------------------------------------------ Главното табло

def fuse():
    """Ножов предпазител: керамично тяло, метални капачки и ножове горе и долу. Надписът е отпред, по +X."""
    m = Model("SM_Fuse")
    m.box((0, 0, 0), (4, 6, 7.6), "Ceramic", bevel=0.35, wear=0.5, inset=0.6)
    for s in (-1, 1):
        m.box((0, 0, s * 3.7), (4.3, 6.3, 0.7), "Steel", bevel=0.15)
        m.box((0, 0, s * 5), (0.6, 2.4, 2.4), "Copper", bevel=0.12)
        for y in (-2.2, 2.2):
            m.lathe([(0.35, 0), (0.33, 0.14), (0, 0.16)], "Steel", Frame((2.15, y, s * 3.7), (0, 1, 0), (0, 0, 1), (1, 0, 0)), 8, 0.4)
    return m


def fuse_socket():
    """Гнездо: керамична основа с пружинни челюсти за ножовете."""
    m = Model("SM_Fuse_Socket")
    m.box((-2, 0, 0), (4.5, 13, 24), "Ceramic", bevel=0.7, wear=0.4)
    m.box((0.4, 0, 0), (0.6, 8.4, 6.6), "Rubber", bevel=0.2, wear=0.1)
    for s in (-1, 1):
        m.box((0.6, 0, s * 8.2), (0.8, 5, 6), "Copper", bevel=0.2)
        for x in (2.3, 3.7):
            m.box((x, 0, s * 5.2), (0.35, 3.6, 2.6), "Copper", bevel=0.1)
        m.box((1.5, 0, s * 6.8), (2.2, 3.6, 0.5), "Copper", bevel=0.12)
        m.bolt(FACE_X.at(0, s * 9.4, 1.0), 0.75)
    return m


def fuse_panel():
    """Шкафът на таблото. Нулата е средата на гърба, лицето е по +X."""
    m = Model("SM_Fuse_Panel")
    m.plate(rounded(90, 80, 2), 4, "PaintGrey", FACE_X, bevel=0.4)
    m.plate(rounded(90, 80, 2), 15, "PaintGrey", FACE_X, rounded(85, 75, 1), bevel=0.6, margin=0.6)
    m.plate(rounded(84, 50, 1, (0, -11)), 11, "Bakelite", FACE_X, bevel=0.4)
    m.box((0, 27, 7), (84, 19, 13.8), "PaintGrey", FACE_X, bevel=0.5)
    m.box((-30, -32, 7), (23.4, 6.2, 13.8), "DarkSteel", FACE_X, bevel=0.3)
    # Медни шини, които водят към трите гнезда и лоста.
    for b in (12.4, -20.4):
        m.box((12, b, 12), (66, 3, 0.9), "Copper", FACE_X, bevel=0.15, wear=0.2)
        for a in (32, 14, -4):
            m.bolt(FACE_X.at(a, b, 12.4), 0.9)
    m.box((-30, 9, 12), (3, 12, 0.9), "Copper", FACE_X, bevel=0.15, wear=0.2)
    m.box((-24, 12.4, 12), (14, 3, 0.9), "Copper", FACE_X, bevel=0.15, wear=0.2)
    # Стойка на лоста с две челюсти.
    m.box((-30, -4, 11.4), (13, 34, 2), "Bakelite", FACE_X, bevel=0.4)
    for a in (-33.6, -26.4):
        m.box((a, -4, 15), (1, 7, 7), "Steel", FACE_X, bevel=0.3)
        for b in (9, -17):
            m.box((a, b, 14), (0.5, 3.4, 5), "Copper", FACE_X, bevel=0.12)
            m.box((a + 1, b, 14), (0.5, 3.4, 5), "Copper", FACE_X, bevel=0.12)
    for a in (-42, 42):
        for b in (-37, 37):
            m.bolt(FACE_X.at(a * 1.0, b * 1.0, 13.4), 0.01 + 0.8)
    return m


def fuse_lever():
    """Лостът. Нулата е оста, ръкохватката е по +X."""
    m = Model("SM_Fuse_Lever")
    m.cylinder(1.5, 11, "Steel", Frame((0, -5.5, 0), (1, 0, 0), (0, 0, 1), (0, 1, 0)), 20, 0.3)
    for y in (-3.4, 3.4):
        m.box((6.5, y, 0), (14, 0.7, 2.6), "Copper", bevel=0.15, wear=0.3)
    m.box((13, 0, 0), (2.2, 9, 2.8), "Steel", bevel=0.4)
    grip = Frame((13.5, 0, 0), (0, 1, 0), (0, 0, 1), (1, 0, 0))
    m.lathe([(0, 0), (1.3, 0), (1.3, 1.4), (1.9, 2), (2.2, 4), (2.05, 6), (2.35, 8.4), (2.1, 10), (1.2, 10.9), (0, 11.1)], "Red", grip, 24, 0.5, smooth=50)
    return m


# ------------------------------------------------------------------ Лампи

def ceiling_lamp():
    """Луминесцентна лампа с решетка. Нулата е на тавана, лампата виси надолу. Дължината е по X."""
    body, glass = Model("SM_Ceiling_Lamp"), Model("SM_Ceiling_Lamp_Glass")
    body.box((0, 0, -3), (126, 20, 5), "PaintGrey", bevel=0.8)
    for x in (-45, 45):
        body.box((x, 0, 0), (5, 14, 2), "Steel", bevel=0.2)
    for x in (-60, 60):
        body.box((x, 0, -8), (5, 18, 6), "PaintGrey", bevel=0.8)
    for y in (-4.5, 4.5):
        glass.tube([(-57, y, -8.6), (57, y, -8.6)], 1.9, "Glow", sides=18, wear=0)
        for x in (-57, 57):
            body.tube([(x - 1.5, y, -8.6), (x + 1.5, y, -8.6)], 2.05, "Steel", sides=18)
    for x in range(-50, 51, 20):
        body.tube([(x, -9.4, -5), (x, -9.4, -12.4), (x, 9.4, -12.4), (x, 9.4, -5)], 0.22, "Steel", bend=3, sides=8)
    for y in (-6, 0, 6):
        body.tube([(-60, y, -10.4), (-56, y, -12.4), (56, y, -12.4), (60, y, -10.4)], 0.2, "Steel", bend=2, sides=8)
    return [body, glass]


def beacon():
    """Аварийна лампа: основа, стъклен купол и въртящ се отражател. Виси от тавана."""
    base, dome, mirror = Model("SM_Beacon"), Model("SM_Beacon_Dome"), Model("SM_Beacon_Rotor")
    down = Frame((0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, -1))
    base.lathe([(11, 0), (11, 1.2), (9.6, 1.8), (9.2, 5), (8.6, 5.6), (0, 5.6)], "DarkSteel", down, 40, 0.8)
    for k in range(4):
        a = math.pi / 4 + k * math.pi / 2
        base.bolt(down.at(math.cos(a) * 10.2, math.sin(a) * 10.2, 1.3), 0.6)
        base.tube([(math.cos(a) * 8.9, math.sin(a) * 8.9, 4), (math.cos(a) * 9.3, math.sin(a) * 9.3, 15), (math.cos(a) * 6.5, math.sin(a) * 6.5, 21), (0, 0, 22.4)],
                  0.3, "Steel", down, 8, bend=5, wear=0.5)
    base.tube([(9.1 * math.cos(k * math.pi / 16), 9.1 * math.sin(k * math.pi / 16), 11.5) for k in range(32)], 0.3, "Steel", down, 8, closed=True, wear=0.5)
    dome.lathe([(7.9, 5.4), (7.9, 13), (7.5, 16), (6.2, 18.6), (3.6, 20.4), (0, 21)], "RedGlass", down, 40, 0.0, smooth=60)
    # Полуцилиндричен отражател зад крушката, отворен към +X.
    count = 16
    P, N, F = [], [], []
    for side in (1, -1):
        start = len(P)
        for k in range(count + 1):
            a = math.radians(95 + 170 * k / count)
            for z in (6.5, 15.5):
                P.append((math.cos(a) * 4.6, math.sin(a) * 4.6, -z))
                N.append((-math.cos(a) * side, -math.sin(a) * side, 0))
        F += [[start + 2 * k, start + 2 * k + 1, start + 2 * k + 3, start + 2 * k + 2] for k in range(count)]
    mirror.add(P, N, F, [(0, 0)] * len(P), "Chrome", 0.0)
    mirror.cylinder(4.7, 0.6, "Chrome", down.at(c=5.8), 28, 0.1)
    mirror.lathe([(1.2, 6), (1.2, 8), (1.9, 10.5), (1.9, 12), (1.2, 13.6), (0, 14)], "Glow", down, 20, 0.0, smooth=60)
    return [base, dome, mirror]


def pilot():
    m = Model("SM_Pilot_Glass")
    m.lathe([(1.7, 0), (1.7, 0.8), (1.3, 1.5), (0.7, 1.9), (0, 2.0)], "Glow", FACE_X, 20, 0.0, smooth=60)
    return m


# ------------------------------------------------------------------ Часовник и ръка

def watch():
    """Служебен компютър за китка. Екранът е на x = 0 и гледа към -X, като в кода."""
    m = Model("SM_Watch")
    face = Frame((0, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    m.plate(rounded(15.6, 9.6, 1.6), 1.7, "WatchBody", face.at(c=-2.0), bevel=0.4, margin=0.5)
    m.plate(rounded(15.6, 9.6, 1.6), 2.6, "WatchBody", face.at(c=-2.0), rounded(12.6, 6.95, 0.3), bevel=0.45, margin=0.35)
    for a in (-7.05, 7.05):
        for b in (-3.9, 3.9):
            m.lathe([(0.42, 0), (0.42, 0.12), (0.3, 0.2), (0, 0.12)], "Steel", face.at(a, b, 0.6), 6, 0.7, smooth=1)
    for b in (-2, 0, 2):
        m.box((7.9, b, -0.8), (0.9, 1.3, 1.1), "Rubber", face, bevel=0.25)
    m.box((0, 5.0, -0.9), (5, 0.8, 1.2), "Rubber", face, bevel=0.25)
    # Каишка около ръката
    for y in (-4.6, 4.6):
        ring = [(4.6 + 4.05 * math.cos(math.pi * k / 16), y, -0.6 + 4.45 * math.sin(math.pi * k / 16)) for k in range(32)]
        for dy in (-0.9, -0.3, 0.3, 0.9):
            m.tube([(p[0], p[1] + dy, p[2]) for p in ring], 0.42, "Strap", sides=8, closed=True)
    return m


def arm():
    """Лявата предмишница с ръкав и ръкавица. Ръката идва отляво, дланта е свита."""
    parts = []

    def ball(center, size, rotation=(0, 0, 0)):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=16)
        o = bpy.context.object
        o.scale = [s / 100 for s in size]
        o.location = (center[0] / 100, -center[1] / 100, center[2] / 100)
        o.rotation_euler = [math.radians(r) for r in rotation]
        parts.append(o)

    def limb(points):
        """Верига от сфери с менящ се радиус."""
        for (a, ra), (b, rb) in zip(points, points[1:]):
            steps = max(2, int((V(b) - V(a)).length / 0.35))
            for k in range(steps + 1):
                t = k / steps
                c, r = V(a).lerp(V(b), t), ra + (rb - ra) * t
                ball(c, (r, r, r))

    def join(name, voxel, smooth):
        bpy.ops.object.select_all(action="DESELECT")
        for o in parts:
            o.select_set(True)
        bpy.context.view_layer.objects.active = parts[0]
        bpy.ops.object.join()
        o = bpy.context.object
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        remesh = o.modifiers.new("remesh", "REMESH")
        remesh.mode, remesh.voxel_size = "VOXEL", voxel
        blur = o.modifiers.new("smooth", "SMOOTH")
        blur.factor, blur.iterations = 0.5, smooth
        for modifier in list(o.modifiers):
            bpy.ops.object.modifier_apply(modifier=modifier.name)
        o.name = o.data.name = name
        parts.clear()
        return o

    # Ръкавица: длан и свити пръсти. Ръката сочи към +Y.
    ball((5.6, 14.6, 0.2), (2.3, 4.4, 4.3))
    ball((5.2, 17.2, 0.4), (2.2, 2.6, 4.2))
    limb([((5.6, 7.6, 0), 3.0), ((5.6, 11.5, 0), 3.0)])
    for k, z in enumerate((3.4, 1.2, -1.0, -3.0)):
        long = (0.95, 1.05, 1.0, 0.85)[k]
        limb([((4.6, 18.4, z), 1.15), ((5.0, 18.4 + 3.4 * long, z * 1.02), 1.05), ((7.6, 18.6 + 3.6 * long, z), 1.0), ((8.8, 17.8 + 1.4 * long, z), 0.95), ((8.4, 16.6, z), 0.85)])
    limb([((4.6, 12.0, 3.2), 1.5), ((4.4, 15.0, 5.4), 1.25), ((5.6, 18.6, 5.2), 1.1), ((7.0, 20.4, 3.9), 0.95)])
    glove = join("SM_Glove", 0.0016, 6)

    # Ръкав с гънки
    for k in range(60):
        t = k / 59
        y = -46 + t * 53
        r = 5.1 - 1.15 * t
        ball((5.4, y, -0.2 - 2.4 * (1 - t)), (r, 1.4, r))
    sleeve = join("SM_Sleeve", 0.0022, 10)
    for vertex in sleeve.data.vertices:
        p = vertex.co * 100
        toward = (vertex.co.x * 100 - 5.4, vertex.co.z * 100)
        length = math.hypot(*toward) or 1
        fold = noise.noise(V((p.y * 0.32 + p.z * 0.16, p.x * 0.1, p.z * 0.13))) * 0.55 + noise.noise(p * 0.45) * 0.22
        # Под каишката ръкавът е притиснат.
        near = min(1.0, max(0.0, (abs(p.y) - 6.5) / 4))
        vertex.co.x += toward[0] / length * fold * near / 100
        vertex.co.z += toward[1] / length * fold * near / 100
    for o, material in ((glove, "Glove"), (sleeve, "Sleeve")):
        finish_sculpt(o, material)
    cuff = Model("SM_Cuff")
    cuff.tube([(5.6 + 3.75 * math.cos(k * math.pi / 16), 8.0, 3.75 * math.sin(k * math.pi / 16)) for k in range(32)], 0.55, "Glove", sides=10, closed=True)
    return join_as("SM_Arm", [glove, sleeve, cuff.build()])


def finish_sculpt(o, material):
    """UV около оста Y, гладки нормали и еднакъв формат на цвета."""
    mesh = o.data
    mesh.materials.clear()
    mesh.materials.append(bpy.data.materials.get(material) or bpy.data.materials.new(material))
    for layer in list(mesh.uv_layers):
        mesh.uv_layers.remove(layer)
    uv = mesh.uv_layers.new(name="UV")
    mesh.color_attributes.new("Wear", "BYTE_COLOR", "CORNER")
    for loop in mesh.loops:
        p = mesh.vertices[loop.vertex_index].co
        n = loop.normal if hasattr(loop, "normal") else mesh.vertices[loop.vertex_index].normal
        uv.data[loop.index].uv = (p.y, p.z) if abs(n.x) > 0.6 else ((p.y, p.x) if abs(n.z) > 0.6 else (p.x, p.z))
    for data in mesh.color_attributes["Wear"].data:
        data.color_srgb = (0, 0, 0, 1)
    mesh.shade_smooth()


def join_as(name, objects):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objects:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    if len(objects) > 1:
        bpy.ops.object.join()
    o = bpy.context.object
    o.name = o.data.name = name
    return o


# ------------------------------------------------------------------ Poly Haven

# име: (кои части, None = всички; завъртане в градуси; мащаб). Нулата отива в средата на дъното.
LIBRARY = {
    "small_plastic_torch": (None, (90, 0, 0), 1.0), "metal_toolbox": (None, (0, 0, 0), 1.0), "old_gas_mask": (None, (0, 0, 0), 1.0),
    "retro_multimeter": (None, (0, 0, 0), 1.0), "clipboard": (None, (0, 0, 0), 1.0), "metal_stool_02": (None, (0, 0, 0), 1.0),
    "pipe_wrench": (None, (0, 0, 0), 1.0), "combination_wrench": (None, (90, 0, 0), 1.0), "flathead_screwdriver": (None, (0, 0, 0), 1.0),
    "life_jacket": (None, (0, 0, 0), 1.0), "metal_jerrycan": (None, (0, 0, 0), 1.0),
    "binder_notebook": (("binder_notebook",), (0, 0, 0), 1.0), "vintage_spacecraft_instrument": (None, (0, 0, 0), 1.0),
    # Каютата и столовата
    "desk_lamp_arm_01": (None, (0, 0, 0), 0.62), "alarm_clock_01": (None, (0, 0, 0), 0.7), "round_spectacles": (None, (0, 0, 0), 1.0),
    "seadogs_compass": (None, (0, 0, 0), 1.0), "painted_wooden_chair_01": (None, (0, 0, 0), 0.94), "modified_thermos": (None, (0, 0, 0), 1.0),
    "vintage_binocular": (None, (0, 0, 0), 1.0), "bronze_whale_statue": (None, (0, 0, 0), 0.17), "pot_enamel_01": (None, (0, 0, 0), 1.0),
    "vintage_electric_kettle": (None, (0, 0, 0), 0.85), "wooden_spoon": (None, (0, 0, 0), 1.0), "wooden_cutting_board": (None, (0, 0, 0), 0.8),
    "chess_set": (None, (0, 0, 0), 0.62), "lemon": (None, (0, 0, 0), 1.0), "metal_jug": (None, (0, 0, 0), 1.0),
}


def slot_name(asset, name):
    """Името на материала в Unreal. Модел с няколко картинки пази имената им."""
    name = name.split(".")[0]
    if name.lower().endswith("_glass"):
        return f"PH_{asset}_glass"
    if name.endswith("_light"):
        return "WarmGlow"
    if name.endswith("_paper"):
        return "Paper"
    textures = DOWNLOADS / asset / "textures"
    return f"PH_{name}" if any(textures.glob(f"{name}_diff_*")) else f"PH_{asset}"


# Партия, прекъсната по средата: фигура -> (полета по X, полета по Y, паднала).
CHESS = {"piece_pawn_white_04": (0, 2, False), "piece_pawn_black_05": (0, -2, False), "piece_knight_white_01": (1, 2, False), "piece_pawn_black_03": (0, -1, False),
         "piece_bishop_white_02": (-1, 3, False), "piece_king_black": (0.4, -2.6, True), "piece_pawn_white_07": (0, 1, False)}


def library_model(asset):
    keep, rotation, scale = LIBRARY[asset]
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(DOWNLOADS / asset / f"{asset}.gltf"))
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == "MESH"]
    if keep:
        meshes = [o for o in meshes if o.name in keep]
    square = None
    if asset == "chess_set":
        spot = lambda name: next(o for o in meshes if o.name == name).matrix_world.translation
        step = abs(spot("piece_rook_white_01").y - spot("piece_rook_black_01").y) / 7 or abs(spot("piece_rook_white_01").x - spot("piece_rook_black_01").x) / 7
        forward = 1 if spot("piece_rook_black_01").y > spot("piece_rook_white_01").y else -1
        square = step, forward
    for o in meshes:
        matrix = o.matrix_world.copy()
        if square and o.name in CHESS:
            dx, dy, fallen = CHESS[o.name]
            place = Matrix.Translation(((dx * square[0]), dy * square[0] * square[1], 0.012 if fallen else 0)) @ Matrix.Translation(matrix.translation)
            turn = Matrix.Rotation(math.radians(86), 4, "X") @ Matrix.Rotation(0.6, 4, "Z") if fallen else Matrix.Identity(4)
            matrix = place @ turn @ Matrix.Translation(-matrix.translation) @ matrix
        o.parent = None
        o.data = o.data.copy()
        o.data.transform(matrix)
        o.matrix_world = Matrix.Identity(4)
        for layer in o.data.uv_layers:
            layer.name = "UV"
            break
    # Празните обекти от файла не трябват. Имената се взимат преди обединяването, защото то ги трие.
    empties = [o.name for o in new if o.type != "MESH" or o not in meshes]
    model = join_as("SM_" + asset, meshes)
    turn = Matrix.Diagonal((scale, scale, scale, 1))
    for axis, angle in zip("XYZ", rotation):
        turn = Matrix.Rotation(math.radians(angle), 4, axis) @ turn
    model.data.transform(turn)
    low = Vector([min(v.co[i] for v in model.data.vertices) for i in range(3)])
    high = Vector([max(v.co[i] for v in model.data.vertices) for i in range(3)])
    middle = (low + high) / 2
    # Фенерът се върти около средата си, както го слага кодът.
    model.data.transform(Matrix.Translation(-V((middle.x, middle.y, middle.z if asset == "small_plastic_torch" else low.z))))
    for slot in model.material_slots:
        wanted = slot_name(asset, slot.material.name)
        slot.material = bpy.data.materials.get(wanted) or slot.material
        slot.material.name = wanted
    for name in empties:
        bpy.data.objects.remove(bpy.data.objects[name])
    return model


def build_props():
    simple = [fuse(), fuse_socket(), fuse_panel(), fuse_lever(), *ceiling_lamp(), *beacon(), pilot(), watch()]
    return [m.build() for m in simple] + [arm()] + [library_model(name) for name in LIBRARY]
