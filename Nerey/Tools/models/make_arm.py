"""Прави лявата ръка с униформения ръкав, часовника и текстурите на кожата.

Китката е от Human Base Meshes на Blender Studio (CC0, по сканирана истинска ръка). Тук тя се обръща в лява, пръстите се отпускат,
а цветът, порите, бръчките, вените и ноктите се рисуват върху нея.
Гънките на ръкава са от симулация на плат. Камуфлажът, драскотините и каишката са от arm_textures.py: пусни го първо.
Координатите са на Unreal: екранът на часовника е на x = 0 и гледа към -X, дланта сочи към +Y, а палецът надолу.

Пускане: blender -b --factory-startup -P Tools/models/make_arm.py [-- --preview папка]
Само ръката, която стиска лостовете на реактора: добави -- --grip. Одобрената ръка и текстурите ѝ не се пипат.
Само дясната ръка, която държи телефона: -- --hold. Тя стои в координатите на самия предмет.
"""
import math
import sys
import time
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector, noise

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True

from cabin import surface  # noqa: E402
from cabin_layout import spot  # noqa: E402
from shapes import V, Frame, Model, chamfered, rounded  # noqa: E402

ASSETS = HERE.parents[1] / "SourceAssets"
BUNDLE = ASSETS / "Downloads" / "hand" / "human-base-meshes-bundle-v1.4.1" / "human_base_meshes_bundle.blend"
SIZE = 2048
SCALE = 0.95
GRIP = "--grip" in sys.argv
HOLD = "--hold" in sys.argv
WRIST = 0.030      # височина в модела, на която стои часовникът
# Пръстите: номера на частите в модела от основата към върха и колко се сгъва всяка става в градуси, и колко се прибира пръстът към средния.
FINGERS = {
    "index": ((19,), (16,), (3,), (15, 27, 14), 3), "middle": ((18,), (15, 10), (4,), (21, 32, 17), 0),
    "ring": ((17,), (14,), (5,), (26, 36, 19), -3), "pinky": ((13,), (12,), (11,), (29, 34, 19), -8),
    "thumb": ((23,), (22,), (21,), (6, 15, 20), 13),
}


# ------------------------------------------------------------------ Китката

def load_hand():
    with bpy.data.libraries.load(str(BUNDLE)) as (source, wanted):
        wanted.objects = ["Hand  - Realistic"]
    hand = wanted.objects[0]
    bpy.context.collection.objects.link(hand)
    hand.matrix_world = Matrix.Identity(4)
    sets = [d.value for d in hand.data.attributes[".sculpt_face_set"].data]
    parts = {}
    for polygon in hand.data.polygons:
        parts.setdefault(sets[polygon.index], set()).update(polygon.vertices)
    where = [v.co.copy() for v in hand.data.vertices]
    middle = lambda points: sum((where[i] for i in points), Vector()) / len(points)
    chains = {}
    for name, (base, mid, tip, angles, gather) in FINGERS.items():
        base, mid, tip = [set().union(*(parts[k] for k in group)) for group in (base, mid, tip)]
        root, first, second = middle(base & parts[24]), middle(base & mid), middle(mid & tip)
        end = max((where[i] for i in tip), key=lambda p: (p - second).length)
        # Ставата на кокалчето е по-навътре от мястото, където пръстите се разделят.
        knuckle = root + (root - first).normalized() * (0.018 if name != "thumb" else 0.006)
        chains[name] = [knuckle, first, second, end, angles, gather]
    return hand, chains


def skin_weights(hand, chains, detail=2):
    """Плавни тежести от разстоянието до костите, по пръсти."""
    armature = bpy.data.objects.new("Rig", bpy.data.armatures.new("Rig"))
    bpy.context.collection.objects.link(armature)
    bpy.context.view_layer.objects.active = armature
    bpy.ops.object.mode_set(mode="EDIT")
    bones = armature.data.edit_bones
    palm = bones.new("palm")
    palm.head, palm.tail = (0, 0, 0.07), (0, 0, -0.03)
    for name, chain in chains.items():
        parent = palm
        meta = bones.new(f"{name}_meta")
        meta.head, meta.tail, meta.parent = Vector((chain[0].x * 0.35, 0.002, -0.015)), chain[0], palm
        for k in range(3):
            bone = bones.new(f"{name}_{k}")
            bone.head, bone.tail, bone.parent = chain[k], chain[k + 1], parent if k else meta
            parent = bone
    bpy.ops.object.mode_set(mode="OBJECT")
    bpy.ops.object.select_all(action="DESELECT")
    hand.select_set(True)
    armature.select_set(True)
    bpy.context.view_layer.objects.active = armature
    bpy.ops.object.parent_set(type="ARMATURE_AUTO")
    bpy.context.view_layer.objects.active = hand
    for modifier in list(hand.modifiers):
        if modifier.type == "MULTIRES":
            modifier.levels = modifier.total_levels
            bpy.ops.object.modifier_apply(modifier=modifier.name)
        else:
            hand.modifiers.remove(modifier)
    smooth = hand.modifiers.new("smooth", "SUBSURF")
    smooth.levels = detail
    bpy.ops.object.modifier_apply(modifier=smooth.name)
    names = [g.name for g in hand.vertex_groups]
    weights = np.zeros((len(hand.data.vertices), len(names)))
    for v in hand.data.vertices:
        for g in v.groups:
            weights[v.index, g.group] = g.weight
    weights /= np.maximum(weights.sum(1, keepdims=True), 1e-6)
    return names, weights


def curl(points, names, weights, chains, angles=None, roots=None):
    """Сгъва пръстите към дланта (+Y в модела). angles: други ъгли вместо отпуснатите. roots: завъртане на целия пръст в основата му."""
    result = np.zeros_like(points)
    homogeneous = np.c_[points, np.ones(len(points))]
    moves = {}
    for name, chain in chains.items():
        axis = Vector((0, 1, 0)).cross(chain[1] - chain[0]).normalized()
        if name == "thumb":
            axis = (axis + Vector((0, 0.9, 0))).normalized()
        root = (roots or {}).get(name) or Matrix.Rotation(math.radians(chain[5]), 4, "Y")
        total = Matrix.Translation(chain[0]) @ root @ Matrix.Translation(-chain[0])
        for k in range(3):
            turn = Matrix.Translation(chain[k]) @ Matrix.Rotation(-math.radians((angles[name] if angles else chain[4])[k]), 4, axis) @ Matrix.Translation(-chain[k])
            total = total @ turn
            moves[f"{name}_{k}"] = np.array(total)
    for g, name in enumerate(names):
        result += (homogeneous @ moves.get(name, np.eye(4)).T)[:, :3] * weights[:, g:g + 1]
    return result


# ------------------------------------------------------------------ Кожата

def value_noise(p, frequency, seed=0):
    """Плавен шум от -1 до 1 за масив от точки (N, 3)."""
    q = p * frequency + seed * 17.31
    base = np.floor(q).astype(np.int64)
    f = q - base
    f = f * f * f * (f * (f * 6 - 15) + 10)
    total = np.zeros(len(p), np.float32)
    for corner in range(8):
        o = np.array([corner & 1, corner >> 1 & 1, corner >> 2 & 1])
        c = base + o
        h = (c[:, 0] * 73856093 ^ c[:, 1] * 19349663 ^ c[:, 2] * 83492791 ^ seed * 2654435761) & 0xFFFFFFFF
        h = ((h ^ h >> 13) * 1274126177) & 0xFFFFFFFF
        value = ((h ^ h >> 16) & 0xFFFF) / 32767.5 - 1
        total += (value * np.prod(np.where(o, f, 1 - f), 1)).astype(np.float32)
    return total


def raster(hand, points, normals):
    """Точка и нормала на модела за всеки пиксел от текстурата."""
    mesh = hand.data
    mesh.calc_loop_triangles()
    uv = np.array([d.uv for d in mesh.uv_layers[0].data])
    print("UV range", uv.min(0), uv.max(0))
    where, facing = np.zeros((SIZE, SIZE, 3), np.float32), np.zeros((SIZE, SIZE, 3), np.float32)
    filled = np.zeros((SIZE, SIZE), bool)
    for triangle in mesh.loop_triangles:
        t = uv[list(triangle.loops)] * SIZE
        lo, hi = np.floor(t.min(0)).astype(int) - 1, np.ceil(t.max(0)).astype(int) + 1
        x, y = np.meshgrid(np.arange(lo[0], hi[0] + 1), np.arange(lo[1], hi[1] + 1))
        a, b, c = t
        area = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if abs(area) < 1e-9:
            continue
        px, py = x + 0.5, y + 0.5
        w1 = ((px - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (py - a[1])) / area
        w2 = ((b[0] - a[0]) * (py - a[1]) - (px - a[0]) * (b[1] - a[1])) / area
        w0 = 1 - w1 - w2
        inside = (w0 > -0.02) & (w1 > -0.02) & (w2 > -0.02) & (x >= 0) & (y >= 0) & (x < SIZE) & (y < SIZE)
        if not inside.any():
            continue
        w = np.stack([w0[inside], w1[inside], w2[inside]], 1)
        index = list(triangle.vertices)
        rows, columns = SIZE - 1 - y[inside], x[inside]
        where[rows, columns] = w @ points[index]
        facing[rows, columns] = w @ normals[index]
        filled[rows, columns] = True
    return where, facing, filled


def paint_skin(hand, points, normals, chains):
    where, facing, filled = raster(hand, points, normals)
    p = where[filled] * 100                       # сантиметри
    n = facing[filled]
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-6)
    back = np.clip(-n[:, 1] * 1.6 + 0.1, 0, 1)    # гръб на ръката
    height = np.zeros(len(p), np.float32)         # милиметри
    red, nail, nail_rim, moon, nail_end = (np.zeros(len(p), np.float32) for _ in range(5))
    finger_zone = np.zeros(len(p), np.float32)
    for name, chain in chains.items():
        joints = [np.array(c) * 100 for c in chain[:4]]
        for k in range(3):
            a, b = joints[k], joints[k + 1]
            along = (b - a) / np.linalg.norm(b - a)
            t = (p - a) @ along
            off = np.linalg.norm(p - a - t[:, None] * along, axis=1)
            near = off < 1.5
            wobble = value_noise(p, 2.2, 3 + k) * 0.12
            # Бръчки върху ставата: успоредни гънки, по-гъсти в средата.
            if k:
                fade = np.exp(-(t / 0.55) ** 2) * near
                lines = np.abs(np.sin((t + wobble) * 11.0)) ** 0.5
                height -= fade * (1 - lines) * (0.32 * back + 0.22 * (1 - back))
                red += fade * back * 0.55
            else:
                spread = np.exp(-((p - a - np.array([0, -0.7, 0])) ** 2).sum(1) / 1.0)
                red += spread * back * 0.7
                height -= spread * back * 0.10 * np.abs(value_noise(p * [1, 1, 2.6], 5.0, 9))
            finger_zone = np.maximum(finger_zone, near * (t > 0))
        # Нокътят е отгоре на последната става.
        a, b = joints[2], joints[3]
        length = np.linalg.norm(b - a)
        along = (b - a) / length
        up = np.array([0, -1.0, 0]) if name != "thumb" else np.array([-0.35, -0.94, 0.0])
        up -= along * (up @ along)
        up /= np.linalg.norm(up)
        side = np.cross(along, up)
        q = p - a
        t, s, h = q @ along, q @ side, q @ up
        wide = 0.62 if name == "thumb" else 0.40 if name == "pinky" else 0.50
        start, stop = length - (1.35 if name == "thumb" else 1.05 if name == "pinky" else 1.22), length - 0.06
        center = (start + stop) / 2
        shape = (np.abs(s / wide) ** 3.2 + np.abs((t - center) / ((stop - start) / 2)) ** 3.2)
        on = (h > 0) & (n @ up > 0.05)
        nail = np.maximum(nail, np.clip((1.0 - shape) * 9, 0, 1) * on)
        nail_rim = np.maximum(nail_rim, np.exp(-((shape - 1.12) / 0.16) ** 2) * on)
        moon = np.maximum(moon, np.clip(1.4 - np.hypot(s / (wide * 0.7), (t - start) / 0.30) * 1.4, 0, 1) * on)
        nail_end = np.maximum(nail_end, np.clip((1.0 - shape) * 9, 0, 1) * on * np.clip((t - stop + 0.16 + (s / wide) ** 2 * 0.1) / 0.03, 0, 1))
        tip = np.clip((t - length + 0.9) / 0.7, 0, 1) * (np.linalg.norm(q - t[:, None] * along, axis=1) < 1.3)
        red += tip * 0.35

    # Вени по гърба на дланта: разклонени линии от изкривен шум.
    warped = p + np.stack([value_noise(p, 0.45, 21), value_noise(p, 0.45, 22), value_noise(p, 0.45, 23)], 1) * 0.9
    vein = np.exp(-(np.abs(value_noise(warped * [1, 0.4, 0.42], 0.62, 5)) / 0.055) ** 2)
    vein *= back * (1 - np.clip(finger_zone, 0, 1)) * np.clip(0.75 + value_noise(p, 0.4, 8), 0, 1)
    height += vein * 0.62
    # Сухожилията тръгват от китката и се разтварят към кокалчетата.
    root = np.array([0.0, -1.2, 2.4])
    for name in ("index", "middle", "ring", "pinky"):
        knuckle = np.array(chains[name][0]) * 100
        along = (knuckle - root) / np.linalg.norm(knuckle - root)
        t = (p - root) @ along
        aside = np.abs((p - root - t[:, None] * along)[:, 0])
        share = t / np.linalg.norm(knuckle - root)
        height += 0.55 * np.exp(-(aside / 0.24) ** 2) * back * np.clip((share - 0.3) * 2.2, 0, 1) * np.clip((1.02 - share) * 6, 0, 1)
    # Сухожилия, пори и фини кръстосани линии.
    height += 0.05 * value_noise(p, 3.0, 31) + 0.030 * value_noise(p, 9.0, 32)
    for k, stretch in enumerate(((1, 1, 0.45), (0.5, 1, 1.0))):
        ridge = 1 - np.abs(value_noise(p * stretch, 15.0, 40 + k)) * 2.4
        height -= np.clip(ridge, 0, 1) ** 2 * 0.08 * (0.45 + 0.55 * back)
    pores = np.clip(value_noise(p, 22.0, 50) - 0.45, 0, 1) * 2
    height -= pores * 0.085
    # Китката откъм дланта има две дълбоки гънки.
    for z, depth in ((0.6, 0.3), (0.1, 0.22)):
        height -= depth * np.exp(-((p[:, 2] - z - value_noise(p, 1.2, 60) * 0.12) / 0.05) ** 2) * (1 - back)
    height = height * (1 - nail) + nail * (0.10 + 0.012 * np.sin(p[:, 0] * 60))
    height -= nail_rim * 0.22

    large, medium = value_noise(p, 0.8, 70), value_noise(p, 2.6, 71)
    tone = np.array([0.50, 0.295, 0.215]) * (1 + 0.11 * large + 0.08 * medium)[:, None]
    # Някъде кожата е по-жълта, другаде по-розова.
    tone *= 1 + (value_noise(p, 0.55, 75) * 0.10)[:, None] * np.array([0.2, 0.9, -0.6])
    tone = tone * (1 - 0.10 * (1 - back)[:, None] * np.array([-0.6, 0.6, 0.9]))
    blush = np.clip(red, 0, 1)[:, None]
    tone = tone * (1 - blush) + tone * np.array([1.04, 0.62, 0.60]) * blush
    mottled = np.clip(value_noise(p, 5.0, 72), 0, 1)[:, None]
    tone *= 1 - mottled * np.array([0.0, 0.10, 0.10])
    tone = tone * (1 - vein[:, None] * 0.5) + np.array([0.25, 0.245, 0.27]) * vein[:, None] * 0.5
    spots = np.clip(value_noise(p, 4.6, 73) * 0.7 + value_noise(p, 11.0, 74) * 0.4 - 0.52, 0, 1)[:, None] * 2.6 * back[:, None]
    tone = tone * (1 - np.clip(spots, 0, 0.5)) + np.array([0.27, 0.135, 0.08]) * np.clip(spots, 0, 0.5)
    crease = np.clip(-height * 1.7, 0, 0.6)[:, None]
    tone *= 1 - crease * np.array([0.42, 0.62, 0.66])
    # Машинно масло и прах от ремонта, най-много в гънките и по пръстите.
    dirt = np.clip(value_noise(p, 1.1, 80) * 0.9 + value_noise(p, 4.0, 81) * 0.5 - 0.22, 0, 1) * (0.35 + 0.65 * finger_zone)
    dirt = np.clip(dirt * 0.36 + crease[:, 0] * 0.35 * (0.4 + finger_zone), 0, 0.55)[:, None]
    tone = tone * (1 - dirt) + np.array([0.075, 0.062, 0.05]) * dirt
    plate = np.array([0.63, 0.40, 0.33]) * (1 + 0.04 * medium)[:, None]
    plate = plate * (1 - moon[:, None] * 0.35) + np.array([0.74, 0.58, 0.52]) * moon[:, None] * 0.35
    tone = tone * (1 - nail[:, None]) + plate * nail[:, None]
    # Свободният край на нокътя е по-светъл, а под него има мръсотия.
    tone = tone * (1 - nail_end[:, None] * 0.75) + np.array([0.42, 0.37, 0.29]) * nail_end[:, None] * 0.75
    tone *= 1 - (np.clip(nail_rim, 0, 1) * 0.55)[:, None] * np.array([0.7, 1, 1])
    rough = 0.50 + 0.06 * medium + 0.10 * dirt[:, 0] - 0.05 * blush[:, 0] + pores * 0.1
    # Пот: лъскави места по гърба на дланта и дребни капчици.
    sweat = np.clip(value_noise(p, 0.9, 90) * 0.9 + value_noise(p, 3.4, 91) * 0.35 + 0.12, 0, 1)
    beads = np.clip(value_noise(p, 11.0, 92) - 0.66, 0, 1) * 4 * np.clip(sweat * 2 - 0.5, 0, 1) * (1 - nail)
    height += np.clip(beads, 0, 1) * 0.10
    rough = rough - 0.15 * sweat - 0.2 * np.clip(beads, 0, 1)
    rough = rough * (1 - nail) + 0.30 * nail

    def image(values, empty):
        full = np.full((SIZE, SIZE) + values.shape[1:], empty, np.float32)
        full[filled] = values
        # Ръбовете на парчетата се разливат навън, за да няма шевове.
        known = filled.copy()
        for _ in range(12):
            for shift, axis in ((1, 0), (-1, 0), (1, 1), (-1, 1)):
                other = np.roll(known, shift, axis)
                fill = other & ~known
                full[fill] = np.roll(full, shift, axis)[fill]
                known |= fill
        return full
    color, rough_map, height_map = image(tone.astype(np.float32), 0.4), image(rough.astype(np.float32), 0.5), image(height.astype(np.float32), 0.0)
    draw_hair(color, height_map, where * 100, facing, filled)
    # Колко сантиметра е един пиксел: от картата с точките.
    step = np.linalg.norm(np.diff(where * 100, axis=1), axis=2)
    ok = filled[:, 1:] & filled[:, :-1] & (step < 0.1)
    pixel = float(np.median(step[ok])) * 10       # милиметри
    print(f"skin pixel {pixel:.3f} mm")
    dx, dy = (np.roll(height_map, -1, 1) - np.roll(height_map, 1, 1)) / (2 * pixel), (np.roll(height_map, -1, 0) - np.roll(height_map, 1, 0)) / (2 * pixel)
    # Зелен канал надолу: както го очаква Unreal (DirectX).
    normal = np.stack([-dx * 0.8, -dy * 0.8, np.ones_like(dx)], -1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
    srgb = np.where(color <= 0.0031308, color * 12.92, 1.055 * np.clip(color, 0.0031308, 1) ** (1 / 2.4) - 0.055)
    occlusion = np.clip(1 + np.minimum(height_map, 0) * 1.1, 0.35, 1)
    np.save(Path(bpy.app.tempdir) / "relief.npy", height_map)
    save("T_Skin_diffuse", srgb)
    save("T_Skin_nor_dx", normal * 0.5 + 0.5)
    save("T_Skin_arm", np.stack([occlusion, np.clip(rough_map, 0, 1), np.zeros_like(occlusion)], -1))


def draw_hair(color, height, where, facing, filled):
    """Къси тъмни косъмчета по предмишницата и гърба на дланта."""
    rng = np.random.default_rng(12)
    rows, columns = np.nonzero(filled)
    pick = rng.integers(0, len(rows), 30000)
    for r, c in zip(rows[pick], columns[pick]):
        p, n = where[r, c], facing[r, c]
        if n[1] > -0.15 or p[2] < -9.5 or rng.random() > np.clip(0.25 + (p[2] + 7) * 0.09, 0.05, 1):
            continue
        # Посоката „към пръстите“ в текстурата идва от съседните пиксели.
        r2, c2 = min(r + 4, SIZE - 1), min(c + 4, SIZE - 1)
        gradient = np.array([where[r, c2][2] - p[2], where[r2, c][2] - p[2]])
        if not (filled[r, c2] and filled[r2, c]) or np.abs(gradient).max() > 0.4 or np.linalg.norm(gradient) < 1e-4:
            continue
        direction = -gradient / np.linalg.norm(gradient)
        angle = rng.normal(0.35, 0.3)
        direction = np.array([direction[0] * math.cos(angle) - direction[1] * math.sin(angle), direction[0] * math.sin(angle) + direction[1] * math.cos(angle)])
        length, bend, dark = rng.uniform(16, 58), rng.normal(0, 0.014), rng.uniform(0.28, 0.7)
        x, y = float(c), float(r)
        for k in range(int(length)):
            i, j = int(y), int(x)
            if not (0 <= i < SIZE and 0 <= j < SIZE) or not filled[i, j]:
                break
            a = dark * (1 - k / length) ** 0.6
            color[i, j] = color[i, j] * (1 - a) + np.array([0.055, 0.032, 0.02]) * a
            height[i, j] += 0.03 * a
            x, y = x + direction[0], y + direction[1]
            direction = np.array([direction[0] - bend * direction[1], direction[1] + bend * direction[0]])


def save(name, data):
    if GRIP or HOLD:
        return                                    # текстурите са на одобрената ръка
    image = bpy.data.images.new(name, SIZE, SIZE, alpha=False)
    image.colorspace_settings.name = "Non-Color"
    flat = np.ones((SIZE, SIZE, 4), np.float32)
    flat[..., :3] = np.clip(data, 0, 1)
    image.pixels.foreach_set(flat[::-1].ravel())
    image.filepath_raw = str(ASSETS / "Textures" / f"{name}.png")
    image.file_format = "PNG"
    image.save()


def raise_relief(hand, points, normals):
    """Вените, сухожилията и ноктите са истинска форма, а не само светлина: точките се вдигат по същия релеф."""
    height = np.load(Path(bpy.app.tempdir) / "relief.npy")
    for _ in range(3):
        for axis in (0, 1):
            height = (np.roll(height, 2, axis) + 2 * height + np.roll(height, -2, axis)) / 4
    mesh = hand.data
    corner = np.zeros(len(mesh.loops), np.int32)
    mesh.loops.foreach_get("vertex_index", corner)
    uv = np.zeros(len(mesh.loops) * 2, np.float32)
    mesh.uv_layers[0].data.foreach_get("uv", uv)
    uv = np.clip(uv.reshape(-1, 2) * SIZE, 0, SIZE - 1).astype(int)
    total, count = np.zeros(len(points)), np.zeros(len(points))
    np.add.at(total, corner, height[SIZE - 1 - uv[:, 1], uv[:, 0]])
    np.add.at(count, corner, 1)
    return points + normals * (total / np.maximum(count, 1))[:, None] * 0.001


# ------------------------------------------------------------------ Ръкавът и часовникът

CUFF, SEAM, ELBOW = -4.7, -10.2, -44.0      # ръб на маншета, шевът му с ръкава и докъде стига ръкавът


def sleeve_axis(y):
    """Предмишницата леко слиза към лакътя."""
    return 0.02 * -y, -0.10 * (-y + CUFF)


def draped(center):
    """Ръкавът е по-дълъг и по-широк от ръката и е набран в маншета. Излишният плат сам пада на гънки."""
    cx, cz = center
    around, rows = 88, 100
    unit = 0.1                                  # симулацията е в дециметри, за да е стабилна
    slack = 1.42                                # с толкова е по-дълъг платът от мястото му
    start, pushed = [], []
    for k in range(rows + 1):
        v = k / rows
        y = SEAM + (ELBOW - SEAM) * v
        ax, az = sleeve_axis(y)
        # Плисетата се отпускат бързо след маншета.
        open_ = 1 - math.exp(-v * 7)
        for i in range(around):
            a = 2 * math.pi * i / around
            wave = 0.10 * math.sin(a * 17 + 2.1 * math.sin(a * 3)) * math.exp(-v * 9) + 0.12 * noise.noise(V((math.cos(a) * 2, math.sin(a) * 2, v * 14)))
            rx, rz = 3.95 + 1.75 * open_ + 0.7 * v + wave, 4.25 + 1.7 * open_ + 0.6 * v + wave
            place = V((cx + ax + math.cos(a) * rx, -y, cz + az + math.sin(a) * rz))
            pushed.append(place * unit)
            start.append(V((place.x, -(SEAM + (ELBOW - SEAM) * slack * v), place.z)) * unit)
    faces = [[k * around + i, k * around + (i + 1) % around, (k + 1) * around + (i + 1) % around, (k + 1) * around + i] for k in range(rows) for i in range(around)]
    mesh = bpy.data.meshes.new("cloth")
    mesh.from_pydata(start, [], faces)
    cloth = bpy.data.objects.new("cloth", mesh)
    bpy.context.collection.objects.link(cloth)
    cloth.shape_key_add(name="Basis")
    key = cloth.shape_key_add(name="Pushed")
    for i, q in enumerate(pushed):
        key.data[i].co = q
    # Горният край се избутва към китката и ръкавът се набира.
    for frame, value in ((1, 0.0), (34, 1.0)):
        key.value = value
        key.keyframe_insert("value", frame=frame)
    pin = cloth.vertex_groups.new(name="pin")
    pin.add(list(range(around)) + list(range(rows * around, (rows + 1) * around)), 1.0, "REPLACE")

    # Ръката отвътре.
    arm = Model("arm_inside")
    path = []
    for k in range(30):
        y = SEAM + 3 + (ELBOW * slack - SEAM - 8) * k / 29
        ax, az = sleeve_axis(y)
        path.append((y, cx + ax, cz + az, 2.9 + 1.0 * min(1, k / 10)))
    points = [V((x + math.cos(a) * size * 0.95, -y, z + math.sin(a) * size)) * unit for y, x, z, size in path for a in (2 * math.pi * i / 40 for i in range(40))]
    inside = bpy.data.meshes.new("inside")
    inside.from_pydata(points, [], [[k * 40 + i, k * 40 + (i + 1) % 40, (k + 1) * 40 + (i + 1) % 40, (k + 1) * 40 + i] for k in range(29) for i in range(40)])
    inside.update()
    middle = sum((V(q) for q in points[:40]), V()) / 40
    if inside.polygons[0].normal.dot(inside.polygons[0].center - middle) < 0:
        # Стените трябва да гледат навън, иначе платът пропада през ръката.
        inside.flip_normals()
    body = bpy.data.objects.new("inside", inside)
    bpy.context.collection.objects.link(body)
    body.modifiers.new("hit", "COLLISION")
    body.collision.thickness_outer = 0.02
    body.collision.cloth_friction = 6

    settings = cloth.modifiers.new("cloth", "CLOTH")
    settings.settings.quality = 6
    settings.settings.mass = 0.25
    settings.settings.tension_stiffness = settings.settings.compression_stiffness = 30
    settings.settings.shear_stiffness = 12
    settings.settings.bending_stiffness = 3.0
    settings.settings.air_damping = 2
    settings.settings.vertex_group_mass = "pin"
    settings.settings.rest_shape_key = cloth.data.shape_keys.key_blocks["Basis"]
    settings.collision_settings.distance_min = 0.03
    settings.collision_settings.use_self_collision = True
    settings.collision_settings.self_distance_min = 0.02
    last = 48
    scene = bpy.context.scene
    scene.frame_start, scene.frame_end = 1, last
    settings.point_cache.frame_start, settings.point_cache.frame_end = 1, last
    began = time.time()
    for frame in range(1, last + 1):
        scene.frame_set(frame)
    smooth = cloth.modifiers.new("smooth", "SUBSURF")
    smooth.levels = 1
    done = cloth.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    P = [V((q.co.x, -q.co.y, q.co.z)) / unit for q in done.vertices]
    N = [V((q.normal.x, -q.normal.y, q.normal.z)) for q in done.vertices]
    print("sleeve", round(time.time() - began, 1), "s", len(P), "points, x", round(min(q.x for q in P), 1), round(max(q.x for q in P), 1), "z", round(min(q.z for q in P), 1), round(max(q.z for q in P), 1))
    # UV от плоския плат: шарката се гъне заедно с него. Шевът е отзад, където играчът не гледа.
    F, U, points, normals, seen = [], [], [], [], {}
    count = rows + 1
    base = len(cloth.data.vertices)
    flat = {}
    for i in range(base):
        flat[i] = ((i % around) / around, (i // around) / rows)
    for face in done.polygons:
        corners = list(face.vertices)
        # Първият връх на всяко парче е от началната мрежа, останалите са средни точки между съседи.
        F.append(corners)
    owners = [[] for _ in P]
    edges = [e.vertices[:] for e in cloth.data.edges]
    for e, (a, b) in enumerate(edges):
        ua, ub = flat[a], flat[b]
        du = ub[0] - ua[0]
        du -= round(du)
        flat[base + e] = ((ua[0] + du / 2) % 1, (ua[1] + ub[1]) / 2)
    for f, face in enumerate(cloth.data.polygons):
        ring = [flat[v] for v in face.vertices]
        us = [ring[0][0] + ((q[0] - ring[0][0]) - round(q[0] - ring[0][0])) for q in ring]
        flat[base + len(edges) + f] = (sum(us) / 4 % 1, sum(q[1] for q in ring) / 4)
    result = []
    for corners in F:
        first = flat[corners[0]][0]
        face = []
        for v in corners:
            u = first + (flat[v][0] - first) - round(flat[v][0] - first)
            tag = (v, round(u, 4))
            if tag not in seen:
                seen[tag] = len(points)
                points.append(P[v])
                normals.append(N[v])
                U.append((u * 0.335, 0.055 + flat[v][1] * 0.453))
            face.append(seen[tag])
        result.append(face)
    bpy.data.objects.remove(cloth)
    bpy.data.objects.remove(body)
    scene.frame_set(1)
    return points, normals, result, U


def sleeve(center):
    """Униформен ръкав: набран плат, маншет от два пласта с припокриване, шевове и копче."""
    m = Model("Sleeve")
    cx, cz = center
    P, N, F, U = draped(center)
    middle = V((cx, 0, cz))
    if sum(n.dot(V((q.x - cx, 0, q.z - cz))) for q, n in zip(P[::50], N[::50])) < 0:
        N = [-n for n in N]
    # Изпъкналото е леко протрито: червеният канал е колко е избеляло.
    reach = [math.hypot(q.x - cx - sleeve_axis(q.y)[0], q.z - cz - sleeve_axis(q.y)[1]) for q in P]
    order = sorted(reach)
    low, high = order[len(order) // 3], order[int(len(order) * 0.97)]
    m.add(P, N, F, U, "Camo", [min(1, max(0, (q - low) / (high - low))) ** 2 * 0.7 for q in reach])

    # Маншетът се застъпва под копчето: горният край е крачка над долния.
    turn, begin = 1.13, math.radians(236)
    def ring(u, y, lift=0.0):
        a = begin - 2 * math.pi * turn * u
        ax, az = sleeve_axis(y)
        soft = 0.10 * noise.noise(V((math.cos(a) * 1.4, math.sin(a) * 1.4, y * 0.5 + 4))) + 0.05 * noise.noise(V((math.cos(a) * 4, math.sin(a) * 4, y * 1.6)))
        # Горният пласт (u около 0) е отвън.
        layer = 0.20 * max(0.0, 1 - u / 0.16) ** 0.7 if u < 0.16 else 0.0
        grow = 3.72 + 0.18 * (CUFF - y) / 5.5 + soft + layer + lift
        slant = 0.16 * math.sin(a + 0.6)
        return V((cx + ax + math.cos(a) * grow, y + slant, cz + az + math.sin(a) * (grow + 0.3)))
    def band(u, v):
        # Ръбът е закръглен: платът се обръща навътре.
        edge = min(v, 1 - v) / 0.035
        return ring(u, CUFF + (SEAM - 0.25 - CUFF) * v, -0.14 * (1 - min(1, edge)) ** 2)
    hint = lambda q: V((q.x - cx, 0, q.z - cz))
    surface(m, "Camo", 260, 60, band, hint, (27, 5.7))
    surface(m, "Camo", 160, 12, lambda u, v: ring(u, CUFF - 4.6 * v, -0.30 - 0.05 * math.sin(math.pi * v)), lambda q: -hint(q), (27, 4.6))
    surface(m, "Camo", 160, 4, lambda u, v: ring(u, CUFF + 0.02 * math.sin(v * math.pi), -0.14 - 0.16 * v), lambda q: V((0, 1, 0)), (27, 0.3))
    # Свободният край на горния пласт.
    surface(m, "Camo", 4, 60, lambda u, v: band(0.0, v) - hint(band(0.0, v)).normalized() * 0.2 * u, lambda q: V((math.sin(begin), 0, -math.cos(begin))), (0.3, 5.7))

    def stitch(points, size=0.024):
        """Бод през бод, малко хлътнал в плата."""
        length, last = 0.0, points[0]
        for a, b in zip(points, points[1:]):
            m.tube([a.lerp(b, 0.14), (a + b) / 2 + (a - middle).normalized() * 0.006, a.lerp(b, 0.86)], size, "SleeveThread", sides=5, wear=0)
    steps = 150
    for y in (CUFF - 0.42, CUFF - 0.72, SEAM + 0.42, SEAM + 0.12):
        stitch([ring(u / steps, y, 0.012) for u in range(steps + 1)])
    for u in (0.013, 0.024):
        stitch([ring(u, CUFF - 0.75 - k * 0.19, 0.012) for k in range(24)])
    # Копче с илик в горния пласт.
    spot_u = 0.062
    at = ring(spot_u, (CUFF + SEAM) / 2 + 0.2, 0.0)
    out = hint(at).normalized()
    button = Frame(at + out * 0.02, (0, 1, 0), out.cross(V((0, 1, 0))), out)
    m.lathe([(0.60, 0), (0.64, 0.07), (0.62, 0.17), (0.54, 0.21), (0.44, 0.15), (0, 0.14)], "ButtonPlastic", button, 36, 0)
    for x, y in ((-0.12, -0.12), (0.12, -0.12), (-0.12, 0.12), (0.12, 0.12)):
        m.lathe([(0.055, 0.145), (0, 0.15)], "SleeveThread", button.at(x, y), 8, 0)
    for a, b in (((-0.12, -0.12), (0.12, 0.12)), ((0.12, -0.12), (-0.12, 0.12))):
        m.tube([button.point((*a, 0.15)), button.point((0, 0, 0.19)), button.point((*b, 0.15))], 0.035, "SleeveThread", sides=6, wear=0)
    for side in (-1, 1):
        stitch([button.point((side * 0.09, -0.95 + 0.11 * k, 0.03)) for k in range(18)], 0.03)
    return m


def watch(center, section):
    """Служебен часовник, собствен модел: матов черен корпус, четири болта, бутони с предпазители, стъкло и тъкана каишка."""
    m = Model("SM_Watch")
    face = Frame((0, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    m.plate(chamfered(6.1, 4.8, 0.95), 1.2, "WatchCase", face.at(c=-2.0), bevel=0.25, margin=0.2, wear=0.35)
    m.plate(chamfered(6.75, 5.5, 1.15), 1.05, "WatchCase", face.at(c=-1.3), bevel=0.3, margin=0.25, wear=0.8)
    # Горната част: широка рамка, после по-тясна с наклон към стъклото.
    hole = rounded(5.42, 3.40, 0.36)
    m.plate(chamfered(6.45, 5.2, 1.05), 0.30, "WatchCase", face.at(c=-0.27), hole, bevel=0.11, margin=0.06, wear=1.0)
    m.plate(chamfered(6.05, 4.8, 0.95), 0.50, "WatchCase", face.at(c=-0.27), rounded(5.30, 3.28, 0.32), bevel=0.15, margin=0.05, wear=1.0)
    m.plate(rounded(5.42, 3.44, 0.36), 0.24, "WatchBody", face.at(c=-0.22), rounded(4.94, 2.86, 0.12), bevel=0.1, margin=0.03, wear=0)
    # Насечки за хващане отгоре и отдолу по рамката.
    for b in (-1, 1):
        for k in range(-3, 4):
            m.box((k * 0.42, b * 2.56, -0.12), (0.22, 0.12, 0.26), "WatchCase", face, bevel=0.04, wear=0.9)
    # Болтове с вътрешен шестостен, всеки завит различно.
    for a in (-2.58, 2.58):
        for b in (-1.98, 1.98):
            screw = face.at(a, b, 0.21, spin=a * 31 + b * 17)
            m.lathe([(0.30, -0.02), (0.30, 0.03), (0.27, 0.035)], "WatchCase", screw, 28, 0.3)
            m.lathe([(0.245, -0.05), (0.245, 0.06), (0.205, 0.10), (0.13, 0.10)], "WatchBolt", screw, 28, 0.7)
            m.lathe([(0.13, 0.10), (0.12, 0.0), (0, 0.0)], "WatchBolt", screw, 6, 0.0, smooth=1)
    # Бутоните са между предпазни зъби.
    for a in (-1, 1):
        for b in (-1.52, 0.0, 1.52):
            m.box((a * 3.22, b, -0.80), (0.86, 0.46 if b else 0.40, 0.86), "WatchCase", face, bevel=0.15, wear=0.9)
        for b in (-0.76, 0.76):
            m.box((a * 3.28, b, -0.78), (0.80, 0.86, 0.58), "WatchBody", face, bevel=0.14, wear=0)
            for k in range(-3, 4):
                m.box((a * 3.70, b + k * 0.115, -0.76), (0.07, 0.05, 0.42), "WatchBody", face, bevel=0.015, wear=0)
    m.picture(3.5, 0.33, spot("watch"), "Cabin", face.at(0, 1.99, 0.235))
    m.picture(4.2, 0.26, spot("keys"), "Cabin", face.at(0, -1.99, 0.235))
    m.plate(rounded(5.32, 3.30, 0.32), 0.05, "Watch_glass", face.at(c=0.10), bevel=0.012, margin=0.02, wear=0)

    # Каишката следва истинската форма на китката, затова не виси и не потъва.
    cx, cz = center
    lug = 2.62
    path = [(1.05, lug)]
    begin = math.atan2(lug + 0.1, 1.35 - cx)
    begin = begin if begin > 0 else begin + 2 * math.pi
    for k in range(97):
        t = begin - 2 * begin * k / 96
        radius = section(t) + 0.10
        path.append((cx + math.cos(t) * radius, cz + math.sin(t) * radius))
    path.append((1.05, -lug))

    def strap(path, width, rise, first=0.0):
        P, N, U, F = [], [], [], []
        profile = [(-1, 0), (-0.99, 0.6), (-0.94, 1), (-0.5, 1.06), (0, 1.08), (0.5, 1.06), (0.94, 1), (0.99, 0.6), (1, 0)]
        length = first
        for k, (x, z) in enumerate(path):
            before, after = path[max(k - 1, 0)], path[min(k + 1, len(path) - 1)]
            tangent = V((after[0] - before[0], 0, after[1] - before[1])).normalized()
            out = V((tangent.z, 0, -tangent.x))
            out = out if out.dot(V((x - cx, 0, z - cz))) > 0 else -out
            if k:
                length += math.dist(path[k - 1], path[k])
            for j, (side, h) in enumerate(profile):
                P.append(V((x, side * width / 2, z)) + out * h * rise)
                N.append((V((0, side * max(0, abs(side) - 0.9) * 10, 0)) + out * (0.15 + h)).normalized())
                U.append((side * width / 200, length / 100))
        n = len(profile)
        for k in range(len(path) - 1):
            for j in range(n - 1):
                a = k * n + j
                F.append([a, a + 1, a + n + 1, a + n])
        m.add(P, N, F, U, "Webbing", 0.0)
    strap(path, 2.35, 0.15)
    # Свободният край минава отгоре и влиза в гайките.
    strap([(cx + (x - cx) * 1.045, cz + (z - cz) * 1.045) for x, z in path[34:72]], 2.30, 0.14, 0.4)
    for z in (lug, -lug):
        m.tube([(0.95, -1.5, z), (0.95, 1.5, z)], 0.15, "WatchBolt", sides=14, wear=0.6)
        for y in (-1.42, 1.42):
            m.box((0.95, y, z), (0.95, 0.42, 0.62), "WatchCase", bevel=0.14, wear=0.9)
    for t in (math.radians(-64), math.radians(-40)):
        radius = section(t) + 0.36
        out = V((math.cos(t), 0, math.sin(t)))
        m.box((0, 0, 0.06), (2.62, 0.42, 0.13), "WatchCase", Frame((cx + out.x * radius, 0, cz + out.z * radius), (0, 1, 0), out.cross(V((0, 1, 0))), out), bevel=0.05, wear=0.9)
    return m


def wrist_section(points, center):
    """Колко е далеч кожата от средата на китката под всеки ъгъл. Каишката стяга малко, затова малките вдлъбнатини се прескачат."""
    cx, cz = center
    near = points[np.abs(points[:, 1]) < 1.25]
    x, z = near[:, 0] - cx, near[:, 2] - cz
    bins = np.linspace(-math.pi, math.pi, 181)[:-1]
    support = np.array([(x * math.cos(b) + z * math.sin(b)).max() for b in bins])
    # От допирателните към точка: най-близкото пресичане на лъча с тях.
    radius = np.array([min(support[k] / math.cos(b - c) for k, c in enumerate(bins) if math.cos(b - c) > 0.2) for b in bins])
    return lambda t: float(np.interp((t + math.pi) % (2 * math.pi) - math.pi, np.r_[bins, math.pi], np.r_[radius, radius[0]]))


# ------------------------------------------------------------------ Сглобяване

def export(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(ASSETS / "Models" / f"{obj.name}.fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE",
                             use_tspace=False, colors_type="LINEAR", add_leaf_bones=False, bake_anim=False, path_mode="STRIP")
    print("MODEL", obj.name, [round(d * 100, 1) for d in obj.dimensions], len(obj.data.polygons), [m.name for m in obj.data.materials])


HANDLE = 1.7                                    # радиусът на дръжката в reactor.py, см
LIMITS = {"thumb": (34, 42, 30)}


def grasp(points, names, weights, chains):
    """Колко да се сгъне всяка става, за да опрат пръстите в дръжката. Връща ъглите и средата на дръжката (y, z) в модела.

    Дръжката е напречно на дланта, малко под кокалчетата."""
    radius = HANDLE / 100 / SCALE
    root = np.mean([chains[f][0].z for f in ("index", "middle", "ring", "pinky")])
    z = root + 0.004
    palm = np.array([k for k, name in enumerate(names) if name == "palm" or name.endswith("_meta")])
    on_palm = (weights[:, palm].sum(1) > 0.8) & (np.abs(points[:, 2] - z - 0.012) < 0.012)
    y = np.percentile(points[on_palm, 1], 97) + radius - 0.002
    # Късите пръсти започват по-ниско и опират с основата си: тя се сгъва като на другите.
    angles = {name: [0.0 if name == "thumb" else 48.0, 0.0, 0.0] for name in chains}
    for name in chains:
        for k in range(3):
            own = weights[:, names.index(f"{name}_{k}")] > (0.55 if k < 2 else 0.4)
            limit = LIMITS.get(name, (88, 100, 70))[k]
            while angles[name][k] < limit:
                angles[name][k] += 2
                moved = curl(points[own], names, weights[own], chains, angles)
                if np.hypot(moved[:, 1] - y, moved[:, 2] - z).min() < radius - 0.0008:
                    angles[name][k] -= 2
                    break
    # Кутрето е твърде късо и опира само с основата си: следва безименния пръст.
    angles["pinky"] = [50.0, 60.0, 34.0]
    # Палецът минава пред края на дръжката и се свива към показалеца.
    angles["thumb"] = [30.0, 28.0, 24.0]
    print("grasp", angles, "handle y", round(y, 4), "z", round(z, 4))
    return angles, (y, z)


def long_sleeve(center):
    """Ръкавът продължава нагоре: при протегната ръка се вижда и над лакътя."""
    m = sleeve(center)
    m.name = "SM_Grip_Sleeve"
    cx, cz = center

    def upper(u, v):
        a = 2 * math.pi * u
        y = ELBOW + 0.6 - 40 * v
        ax, az = sleeve_axis(y)
        fold = 0.55 * noise.noise(V((math.cos(a) * 1.3, math.sin(a) * 1.3, y * 0.16))) + 0.25 * noise.noise(V((math.cos(a) * 3, math.sin(a) * 3, y * 0.4)))
        fold *= min(1.0, v * 8)
        return V((cx + ax + math.cos(a) * (6.32 + 0.9 * v + fold), y, cz + az + math.sin(a) * (6.45 + 0.9 * v + fold)))
    surface(m, "Camo", 96, 60, upper, lambda q: V((q.x - cx - sleeve_axis(q.y)[0], 0, q.z - cz - sleeve_axis(q.y)[1])), (33.5, 40))
    return m


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    hand, chains = load_hand()
    names, weights = skin_weights(hand, chains, 1 if GRIP or HOLD else 2)
    mesh = hand.data
    points, normals = np.array([v.co for v in mesh.vertices]), np.array([v.normal for v in mesh.vertices])
    if "--shape-only" not in sys.argv:
        paint_skin(hand, points, normals, chains)
        points = raise_relief(hand, points, normals)
    bent = curl(points, names, weights, chains)
    # Къде е китката под часовника.
    band = np.abs(points[:, 2] - WRIST) < 0.006
    low, high = points[band].min(0), points[band].max(0)
    back_y, center_y, center_x = low[1], (low[1] + high[1]) / 2, (low[0] + high[0]) / 2
    lift = 1.72                                   # толкова е гърбът на корпуса зад екрана
    to_unreal = lambda p: np.stack([(p[:, 1] - back_y) * 100 * SCALE + lift, -(p[:, 2] - WRIST) * 100 * SCALE, -(p[:, 0] - center_x) * 100 * SCALE], 1)
    u = to_unreal(bent)
    center = ((center_y - back_y) * 100 * SCALE + lift, 0.0)
    print("wrist center", center)
    if GRIP:
        return grip(hand, points, names, weights, chains, to_unreal, center)
    if HOLD:
        return hold(hand, points, names, weights, chains, center, (center_x, center_y, back_y))
    # Blender е с десни оси, затова Y се обръща. Огледалото прави ръката лява.
    mesh.vertices.foreach_set("co", (np.stack([u[:, 0], -u[:, 1], u[:, 2]], 1) / 100).astype(np.float32).ravel())
    mesh.flip_normals()
    mesh.materials.clear()
    mesh.materials.append(bpy.data.materials.new("Skin"))
    mesh.uv_layers[0].name = "UV"
    for name in [a.name for a in mesh.color_attributes]:
        mesh.color_attributes.remove(mesh.color_attributes[name])
    wear = mesh.color_attributes.new("Wear", "BYTE_COLOR", "CORNER")
    # Зелено: колко се движи точката, когато пръстите мърдат. Синьо: всеки пръст в свое време.
    flex, phase = np.zeros(len(points)), np.zeros(len(points))
    for g, name in enumerate(names):
        finger, _, joint = name.rpartition("_")
        if joint in "012" and finger in FINGERS:
            flex += weights[:, g] * (0.25, 0.65, 1.0)[int(joint)] * (0.5 if finger == "thumb" else 1)
            phase += weights[:, g] * list(FINGERS).index(finger) / 5
    corner = np.zeros(len(mesh.loops), np.int32)
    mesh.loops.foreach_get("vertex_index", corner)
    values = np.stack([np.zeros(len(corner)), flex[corner], phase[corner], np.ones(len(corner))], 1)
    wear.data.foreach_set("color", values.astype(np.float32).ravel())
    mesh.shade_smooth()
    mesh.update()
    hand.vertex_groups.clear()
    hand.parent = None
    hand.matrix_world = Matrix.Identity(4)
    cloth = sleeve(center).build()
    bpy.ops.object.select_all(action="DESELECT")
    for o in (cloth, hand):
        o.select_set(True)
    bpy.context.view_layer.objects.active = hand
    bpy.ops.object.join()
    hand.name = hand.data.name = "SM_Arm"
    clock = watch(center, wrist_section(u, center)).build()
    export(hand)
    export(clock)
    if "--preview" in sys.argv:
        preview(Path(sys.argv[sys.argv.index("--preview") + 1]), hand, clock)


def grip(hand, points, names, weights, chains, to_unreal, center):
    """Четири положения на пръстите, от протегната до стисната ръка: играта ги сменя бързо едно след друго."""
    angles, (y, z) = grasp(points, names, weights, chains)
    bar = to_unreal(np.array([[0.0, y, z]]))[0]
    print("GRIP handle center in the arm:", np.round(bar, 2))
    mesh = hand.data
    mesh.flip_normals()
    mesh.materials.clear()
    mesh.materials.append(bpy.data.materials.new("Skin"))
    mesh.uv_layers[0].name = "UV"
    for name in [a.name for a in mesh.color_attributes]:
        mesh.color_attributes.remove(mesh.color_attributes[name])
    mesh.color_attributes.new("Wear", "BYTE_COLOR", "CORNER").data.foreach_set("color", np.tile([0, 0, 0, 1], len(mesh.loops)).astype(np.float32))
    mesh.shade_smooth()
    hand.vertex_groups.clear()
    hand.parent = None
    hand.matrix_world = Matrix.Identity(4)
    hands = []
    for step, share in enumerate((0.16, 0.44, 0.72, 1.0)):
        u = to_unreal(curl(points, names, weights, chains, {name: [a * share for a in chain] for name, chain in angles.items()}))
        copy = hand.copy()
        copy.data = mesh.copy()
        bpy.context.collection.objects.link(copy)
        copy.data.vertices.foreach_set("co", (np.stack([u[:, 0], -u[:, 1], u[:, 2]], 1) / 100).astype(np.float32).ravel())
        copy.data.update()
        copy.name = copy.data.name = f"SM_Grip_{step}"
        export(copy)
        hands.append(copy)
    # Протегнат показалец за копчетата, другите пръсти са свити. Върхът му се пише за WristWatchComponent.h (PressTip).
    share = {"index": 0.13, "thumb": 0.75}
    pose = curl(points, names, weights, chains, {name: [a * share.get(name, 1.0) for a in chain] for name, chain in angles.items()})
    u = to_unreal(pose)
    copy = hand.copy()
    copy.data = mesh.copy()
    bpy.context.collection.objects.link(copy)
    copy.data.vertices.foreach_set("co", (np.stack([u[:, 0], -u[:, 1], u[:, 2]], 1) / 100).astype(np.float32).ravel())
    copy.data.update()
    copy.name = copy.data.name = "SM_Grip_Point"
    export(copy)
    hands.insert(0, copy)
    index = [g for g, name in enumerate(names) if name.startswith("index")]
    finger = u[weights[:, index].sum(1) > 0.6]
    print("GRIP finger tip in the arm:", np.round(finger[np.argsort(finger[:, 1])[-12:]].mean(0), 2))
    bpy.data.objects.remove(hand)
    arm = long_sleeve(center).build()
    export(arm)
    if "--preview" in sys.argv:
        stick = Model("Handle")
        stick.tube([(bar[0], bar[1], bar[2] - 4.6), (bar[0], bar[1], bar[2] + 5.6)], HANDLE, "Red", sides=32)
        stick.build()
        for one in hands[:-1]:
            one.hide_render = True
        preview(Path(sys.argv[sys.argv.index("--preview") + 1]), None, None)


# ------------------------------------------------------------------ Дясната ръка с предмет

# Телефонът като заоблена кутия: половин размери и средата му (a надясно, b нагоре, c към очите), в сантиметри.
HELD_BOX, HELD_CENTER, HELD_ROUND = (2.93, 6.0, 1.05), (0.0, 0.0, -0.05), 0.3
LEAN = 60.0                                     # градуси между телефона и пръстите зад него
PALM = (2.0, -2.7)                              # къде е редът на кокалчетата зад телефона: a и b
ELBOW_WAY = (0.60, -0.66, 0.45)                 # накъде е лакътят, гледан от китката
THUMB_PAD = (3.0, 0.9, 0.3)                  # възглавничката на палеца е по ръба, а не върху копчетата


def box_distance(q):
    """Колко е далеч точката от телефона. Отрицателно: вътре е."""
    d = np.abs(q - np.array(HELD_CENTER)) - (np.array(HELD_BOX) - HELD_ROUND)
    return np.linalg.norm(np.maximum(d, 0), axis=1) + np.minimum(d.max(1), 0) - HELD_ROUND


def hold(hand, points, names, weights, chains, center, wrist):
    """Дясната ръка държи телефона отзад. Нулата е средата на телефона, осите са на SM_Phone.

    Моделът на Blender Studio е точно дясна ръка: тук не се обръща."""
    s, c = math.sin(math.radians(LEAN)), math.cos(math.radians(LEAN))
    fingers, thumb_side = np.array((-s, c, 0.0)), np.array((c, s, 0.0))
    axes = np.stack([thumb_side, (0.0, 0.0, 1.0), -fingers])       # накъде сочат x, y и z на модела
    four = ("index", "middle", "ring", "pinky")
    root = np.array(sum((chains[f][0] for f in four), Vector()) / 4)
    group = {name: names.index(name) for name in names}
    place = np.array((*PALM, 0.0))
    to_phone = lambda p: (p - root) @ axes * 100 * SCALE + place

    # Дланта опира в гърба на телефона. Месестото под палеца поддава малко.
    soft = weights[:, [group["thumb_meta"], group["thumb_0"]]].sum(1) > 0.3
    near = (weights[:, [k for n, k in group.items() if n == "palm" or n.endswith("_meta")]].sum(1) > 0.6) & (points[:, 2] < 0.03)
    q, give = to_phone(points[near]), np.where(soft[near], 0.45, 0.1)
    while (box_distance(q + (0, 0, place[2])) + give).min() < 0.0:
        place[2] -= 0.02
    print("palm depth", round(place[2], 2))

    rng = np.random.default_rng(5)
    angles, roots = {name: [0.0, 0.0, 0.0] for name in chains}, {}

    def fit(name, start, target, free, limits, over):
        """Търси как да се сгъне пръстът: възглавничката стига до target, а нищо не влиза в телефона."""
        own = weights[:, [group[f"{name}_{k}"] for k in range(3)]].sum(1) > 0.3
        subset = np.nonzero(own)[0][::3]
        joint, tip = np.array(chains[name][2]), np.array(chains[name][3])
        pad = subset[np.argsort(np.linalg.norm(points[subset] - (joint * 0.35 + tip * 0.65) - np.array((0, 0.006, 0)), axis=1))[:12]]
        marks = np.concatenate([subset, pad])

        def turned(v):
            root = Matrix.Rotation(math.radians(v[2]), 4, "Z") @ Matrix.Rotation(math.radians(v[1]), 4, "Y") @ Matrix.Rotation(math.radians(v[0]), 4, "X")
            return [v[5], v[3], v[4]], root

        def cost(v):
            bend, root = turned(v)
            q = to_phone(curl(points[marks], names, weights[marks], chains, {**angles, name: bend}, {**roots, name: root}))
            body, reach = q[:len(subset)], q[len(subset):].mean(0)
            inside = np.minimum(box_distance(body), 0)
            # Върху лицето с копчетата не бива да има пръсти.
            front = np.maximum(body[:, 2] - 0.8, 0) * np.maximum(over - np.abs(body[:, 0]), 0)
            out = sum(max(0, low - a) ** 2 + max(0, a - high) ** 2 for a, (low, high) in zip(v, limits))
            return (((reach - target) * free) ** 2).sum() + (inside ** 2).sum() * 8 + (front ** 2).sum() * 20 + out * 0.05 + ((v - start) ** 2).sum() * 0.0002
        best, reach = np.array(start, float), 20.0
        score = cost(best)
        for _ in range(900):
            trial = best + rng.normal(0, reach, 6)
            value = cost(trial)
            if value < score:
                best, score = trial, value
            reach = max(0.7, reach * 0.995)
        angles[name], roots[name] = turned(best)
        print(name, np.round(best), "cost", round(score, 3))
    for name in four:
        spread = FINGERS[name][4]
        fit(name, (0, spread, 0, 40, 25, 10), np.array((-2.95, 0, 0.25)), np.array((1, 0, 1)), ((-2, 2), (spread - 7, spread + 7), (-3, 3), (5, 100), (5, 65), (-12, 60)), 2.6)
    fit("thumb", (0, 0, 0, 15, 15, 0), np.array(THUMB_PAD), np.array((1, 1, 1)), ((-40, 40), (-45, 45), (-40, 40), (0, 60), (0, 60), (-1, 1)), 2.6)
    posed = curl(points, names, weights, chains, angles, roots)
    deep = box_distance(to_phone(posed))
    print(f"HOLD pressed skin: {(deep < 0).sum()} points, up to {-deep.min():.2f} cm")

    # Китката се извива плавно, предмишницата и ръкавът тръгват към лакътя.
    pivot = Vector((wrist[0], wrist[1], 0.012))
    way = np.array(ELBOW_WAY) / np.linalg.norm(ELBOW_WAY)
    turn = Vector((0, 0, 1)).rotation_difference(Vector(axes @ way))
    print("wrist bend", round(math.degrees(turn.angle)))
    share = np.clip((points[:, 2] + 0.022) / 0.062, 0, 1)
    share = share * share * (3 - 2 * share)
    axis, whole = np.array(turn.axis), turn.angle
    away = posed - np.array(pivot)
    a = (share * whole)[:, None]
    posed = np.array(pivot) + away * np.cos(a) + np.cross(axis, away) * np.sin(a) + axis * (away @ axis)[:, None] * (1 - np.cos(a))

    # Кожата се притиска в корпуса, вместо да влиза в него.
    q = to_phone(posed)
    for _ in range(3):
        deep = box_distance(q)
        slope = np.stack([box_distance(q + step) - box_distance(q - step) for step in np.eye(3) * 0.01], 1)
        slope /= np.maximum(np.linalg.norm(slope, axis=1, keepdims=True), 1e-6)
        q += slope * np.maximum(0.004 - deep, 0)[:, None]
    print(f"HOLD deepest point after that: {-box_distance(q).min():.3f} cm")

    # a, b, c на телефона в Blender са (c, a, b): X напред, Y обърнат, Z нагоре.
    to_blender = lambda q: q[:, [2, 0, 1]] / 100
    mesh = hand.data
    mesh.vertices.foreach_set("co", to_blender(q).astype(np.float32).ravel())
    mesh.materials.clear()
    mesh.materials.append(bpy.data.materials.new("Skin"))
    mesh.uv_layers[0].name = "UV"
    for name in [m.name for m in mesh.color_attributes]:
        mesh.color_attributes.remove(mesh.color_attributes[name])
    mesh.color_attributes.new("Wear", "BYTE_COLOR", "CORNER").data.foreach_set("color", np.tile([0, 0, 0, 1], len(mesh.loops)).astype(np.float32))
    mesh.shade_smooth()
    mesh.update()
    hand.vertex_groups.clear()
    hand.parent = None
    hand.matrix_world = Matrix.Identity(4)

    # Ръкавът е шит за лявата ръка: в осите на модела той сам става десен.
    back_y = wrist[2]
    m = Model("Sleeve") if "--shape-only" in sys.argv else sleeve(center)
    if m.points:
        P, N = np.array([tuple(p) for p in m.points]), np.array([tuple(n) for n in m.normals])
        rest = np.stack([-P[:, 2] / SCALE / 100 + wrist[0], (P[:, 0] - 1.72) / SCALE / 100 + back_y, WRIST - P[:, 1] / SCALE / 100], 1)
        rotate = np.array(turn.to_matrix())
        rest = (rest - np.array(pivot)) @ rotate.T + np.array(pivot)
        facing = np.stack([-N[:, 2], N[:, 0], -N[:, 1]], 1) @ rotate.T
        # Model работи в осите на Unreal: X е c, Y е -a, Z е b.
        q, n = to_phone(rest), facing @ axes
        m.points, m.normals = [V((v[2], -v[0], v[1])) for v in q], [V((v[2], -v[0], v[1])) for v in n]
        cloth = m.build()
        bpy.ops.object.select_all(action="DESELECT")
        for o in (cloth, hand):
            o.select_set(True)
        bpy.context.view_layer.objects.active = hand
        bpy.ops.object.join()
    hand.name = hand.data.name = "SM_Hold_Phone"
    export(hand)
    print("HOLD twist axis for ItemDefinition:", np.round((way[2], -way[0], way[1]), 3))


def preview(folder, hand, clock):
    """Бърза снимка само за проверка."""
    colors = {"SleeveThread": (0.05, 0.065, 0.09), "WatchBody": (0.012, 0.012, 0.013), "WatchCase": (0.02, 0.02, 0.022), "ButtonPlastic": (0.012, 0.015, 0.025), "Webbing": (0.02, 0.022, 0.024),
              "WatchBolt": (0.2, 0.2, 0.2), "Cabin": (0.2, 0.2, 0.2), "Watch_glass": (0.005, 0.005, 0.005)}
    for material in bpy.data.materials:
        material.use_nodes = True
        nodes, links = material.node_tree.nodes, material.node_tree.links
        shader = next((n for n in nodes if n.type == "BSDF_PRINCIPLED"), None)
        if not shader:
            continue
        if material.name == "Camo":
            node = nodes.new("ShaderNodeTexImage")
            node.image = bpy.data.images.load(str(ASSETS / "Textures" / "T_Camo.png"))
            scale, place = nodes.new("ShaderNodeVectorMath"), nodes.new("ShaderNodeUVMap")
            scale.operation, scale.inputs[1].default_value = "SCALE", (0, 0, 0)
            scale.inputs["Scale"].default_value = 1 / 0.22
            links.new(place.outputs[0], scale.inputs[0])
            links.new(scale.outputs[0], node.inputs[0])
            links.new(node.outputs[0], shader.inputs["Base Color"])
            shader.inputs["Roughness"].default_value = 0.9
        elif material.name == "Skin":
            def picture(name, color):
                node = nodes.new("ShaderNodeTexImage")
                node.image = bpy.data.images.load(str(ASSETS / "Textures" / f"{name}.png"))
                node.image.colorspace_settings.name = color
                return node
            links.new(picture("T_Skin_diffuse", "sRGB").outputs[0], shader.inputs["Base Color"])
            split = nodes.new("ShaderNodeSeparateColor")
            links.new(picture("T_Skin_arm", "Non-Color").outputs[0], split.inputs[0])
            links.new(split.outputs[1], shader.inputs["Roughness"])
            bump = nodes.new("ShaderNodeNormalMap")
            flip = nodes.new("ShaderNodeSeparateColor")
            join = nodes.new("ShaderNodeCombineColor")
            invert = nodes.new("ShaderNodeMath")
            invert.operation, invert.inputs[0].default_value = "SUBTRACT", 1
            links.new(picture("T_Skin_nor_dx", "Non-Color").outputs[0], flip.inputs[0])
            links.new(flip.outputs[0], join.inputs[0])
            links.new(flip.outputs[1], invert.inputs[1])
            links.new(invert.outputs[0], join.inputs[1])
            links.new(flip.outputs[2], join.inputs[2])
            links.new(join.outputs[0], bump.inputs["Color"])
            links.new(bump.outputs[0], shader.inputs["Normal"])
            shader.inputs["Subsurface Weight"].default_value = 0.25
            shader.inputs["Subsurface Radius"].default_value = (0.01, 0.004, 0.002)
            shader.inputs["Subsurface Scale"].default_value = 0.5
        else:
            shader.inputs["Base Color"].default_value = (*colors.get(material.name, (0.5, 0, 0.5)), 1)
            shader.inputs["Metallic"].default_value = 1.0 if material.name == "WatchBolt" else 0
            shader.inputs["Roughness"].default_value = 0.4
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 48
    scene.render.resolution_x, scene.render.resolution_y = 1500, 850
    scene.world = bpy.data.worlds.new("World")
    scene.world.color = (0.03, 0.03, 0.03)
    aim = V((0.02, -0.025, 0))
    for place, power in (((-0.45, 0.25, 0.5), 7), ((-0.2, -0.5, 0.15), 2.5)):
        bpy.ops.object.light_add(type="AREA", location=place)
        lamp = bpy.context.object
        lamp.data.energy, lamp.data.size = power, 0.2
        lamp.rotation_euler = (aim - lamp.location).to_track_quat("-Z", "Y").to_euler()
    bpy.ops.object.camera_add()
    camera = scene.camera = bpy.context.object
    camera.data.clip_start = 0.01
    if GRIP:
        shots = (("grip_back", (-0.30, 0.10, 0.10), 40), ("grip_palm", (0.34, 0.12, 0.06), 40), ("grip_thumb", (0.05, 0.10, -0.36), 40), ("grip_front", (0.05, 0.42, 0.10), 40))
        for x in (0.45, 0.05):
            bpy.ops.object.light_add(type="POINT", location=(x, -0.2, -0.35))
            bpy.context.object.data.energy = 3
        for name, place, lens in shots:
            camera.location = place
            camera.rotation_euler = (V((0.03, -0.06, 0)) - camera.location).to_track_quat("-Z", "Y").to_euler()
            camera.data.lens = lens
            scene.render.filepath = str(folder / f"{name}.png")
            bpy.ops.render.render(write_still=True)
        return
    for name, place, lens in (("arm_full", (-0.34, 0.03, 0.08), 32), ("arm_close", (-0.2, -0.13, 0.05), 42), ("arm_cuff", (-0.2, 0.10, -0.06), 36)):
        camera.location = place
        look = V((0.02, place[1], 0))
        camera.rotation_euler = (look - camera.location).to_track_quat("-Z", "Y").to_euler()
        camera.data.lens = lens
        scene.render.filepath = str(folder / f"{name}.png")
        bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    main()
