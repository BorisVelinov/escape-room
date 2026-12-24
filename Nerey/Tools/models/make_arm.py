"""Прави лявата ръка с ръкава, часовника и текстурите на кожата.

Китката е от Human Base Meshes на Blender Studio (CC0, по сканирана истинска ръка). Тук тя се обръща в лява, пръстите се отпускат,
а цветът, порите, бръчките, вените и ноктите се рисуват върху нея.
Координатите са на Unreal: екранът на часовника е на x = 0 и гледа към -X, дланта сочи към +Y, а палецът надолу.

Пускане: blender -b --factory-startup -P Tools/models/make_arm.py [-- --preview папка]
"""
import math
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector, noise

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True

from cabin import surface  # noqa: E402
from cabin_layout import spot  # noqa: E402
from shapes import V, Frame, Model, rounded  # noqa: E402

ASSETS = HERE.parents[1] / "SourceAssets"
BUNDLE = ASSETS / "Downloads" / "hand" / "human-base-meshes-bundle-v1.4.1" / "human_base_meshes_bundle.blend"
SIZE = 2048
SCALE = 0.95
WRIST = 0.030      # височина в модела, на която стои часовникът
# Пръстите: номера на частите в модела от основата към върха и колко се сгъва всяка става в градуси, и колко се прибира пръстът към средния.
FINGERS = {
    "index": ((19,), (16,), (3,), (10, 18, 10), 6), "middle": ((18,), (15, 10), (4,), (14, 22, 12), 0),
    "ring": ((17,), (14,), (5,), (18, 25, 14), -5), "pinky": ((13,), (12,), (11,), (20, 24, 14), -12),
    "thumb": ((23,), (22,), (21,), (4, 12, 16), 9),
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


def skin_weights(hand, chains):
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
    smooth.levels = 2
    bpy.ops.object.modifier_apply(modifier=smooth.name)
    names = [g.name for g in hand.vertex_groups]
    weights = np.zeros((len(hand.data.vertices), len(names)))
    for v in hand.data.vertices:
        for g in v.groups:
            weights[v.index, g.group] = g.weight
    weights /= np.maximum(weights.sum(1, keepdims=True), 1e-6)
    return names, weights


def curl(points, names, weights, chains):
    """Сгъва пръстите към дланта (+Y в модела)."""
    result = np.zeros_like(points)
    homogeneous = np.c_[points, np.ones(len(points))]
    moves = {}
    for name, chain in chains.items():
        axis = Vector((0, 1, 0)).cross(chain[1] - chain[0]).normalized()
        if name == "thumb":
            axis = (axis + Vector((0, 0.9, 0))).normalized()
        total = Matrix.Translation(chain[0]) @ Matrix.Rotation(math.radians(chain[5]), 4, "Y") @ Matrix.Translation(-chain[0])
        for k in range(3):
            turn = Matrix.Translation(chain[k]) @ Matrix.Rotation(-math.radians(chain[4][k]), 4, axis) @ Matrix.Translation(-chain[k])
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
    red, nail, nail_rim, moon = (np.zeros(len(p), np.float32) for _ in range(4))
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
        tip = np.clip((t - length + 0.9) / 0.7, 0, 1) * (np.linalg.norm(q - t[:, None] * along, axis=1) < 1.3)
        red += tip * 0.35

    # Вени по гърба на дланта: разклонени линии от изкривен шум.
    warped = p + np.stack([value_noise(p, 0.45, 21), value_noise(p, 0.45, 22), value_noise(p, 0.45, 23)], 1) * 0.9
    vein = np.exp(-(np.abs(value_noise(warped * [1, 0.4, 0.42], 0.62, 5)) / 0.055) ** 2)
    vein *= back * (1 - np.clip(finger_zone, 0, 1)) * np.clip(0.55 + value_noise(p, 0.4, 8), 0, 1)
    height += vein * 0.35
    # Сухожилия, пори и фини кръстосани линии.
    height += 0.05 * value_noise(p, 3.0, 31) + 0.030 * value_noise(p, 9.0, 32)
    for k, stretch in enumerate(((1, 1, 0.45), (0.5, 1, 1.0))):
        ridge = 1 - np.abs(value_noise(p * stretch, 15.0, 40 + k)) * 2.4
        height -= np.clip(ridge, 0, 1) ** 2 * 0.055 * (0.45 + 0.55 * back)
    pores = np.clip(value_noise(p, 24.0, 50) - 0.52, 0, 1) * 2
    height -= pores * 0.05
    # Китката откъм дланта има две дълбоки гънки.
    for z, depth in ((0.6, 0.3), (0.1, 0.22)):
        height -= depth * np.exp(-((p[:, 2] - z - value_noise(p, 1.2, 60) * 0.12) / 0.05) ** 2) * (1 - back)
    height = height * (1 - nail) + nail * (0.10 + 0.012 * np.sin(p[:, 0] * 60))
    height -= nail_rim * 0.22

    large, medium = value_noise(p, 0.8, 70), value_noise(p, 2.6, 71)
    tone = np.array([0.52, 0.29, 0.19]) * (1 + 0.07 * large + 0.06 * medium)[:, None]
    tone = tone * (1 - 0.10 * (1 - back)[:, None] * np.array([-0.6, 0.6, 0.9]))
    blush = np.clip(red, 0, 1)[:, None]
    tone = tone * (1 - blush) + tone * np.array([1.06, 0.72, 0.68]) * blush
    mottled = np.clip(value_noise(p, 5.0, 72), 0, 1)[:, None]
    tone *= 1 - mottled * np.array([0.0, 0.10, 0.10])
    tone = tone * (1 - vein[:, None] * 0.34) + np.array([0.30, 0.27, 0.27]) * vein[:, None] * 0.34
    spots = np.clip(value_noise(p, 4.6, 73) * 0.7 + value_noise(p, 11.0, 74) * 0.4 - 0.52, 0, 1)[:, None] * 2.6 * back[:, None]
    tone = tone * (1 - np.clip(spots, 0, 0.5)) + np.array([0.27, 0.135, 0.08]) * np.clip(spots, 0, 0.5)
    crease = np.clip(-height * 1.7, 0, 0.6)[:, None]
    tone *= 1 - crease * np.array([0.42, 0.62, 0.66])
    # Машинно масло и прах от ремонта, най-много в гънките и по пръстите.
    dirt = np.clip(value_noise(p, 1.1, 80) * 0.9 + value_noise(p, 4.0, 81) * 0.5 - 0.22, 0, 1) * (0.35 + 0.65 * finger_zone)
    dirt = np.clip(dirt * 0.55 + crease[:, 0] * 0.35 * (0.4 + finger_zone), 0, 0.55)[:, None]
    tone = tone * (1 - dirt) + np.array([0.075, 0.062, 0.05]) * dirt
    plate = np.array([0.63, 0.40, 0.33]) * (1 + 0.04 * medium)[:, None]
    plate = plate * (1 - moon[:, None] * 0.35) + np.array([0.74, 0.58, 0.52]) * moon[:, None] * 0.35
    tone = tone * (1 - nail[:, None]) + plate * nail[:, None]
    tone *= 1 - (np.clip(nail_rim, 0, 1) * 0.42)[:, None] * np.array([0.7, 1, 1])
    rough = 0.50 + 0.06 * medium + 0.10 * dirt[:, 0] - 0.05 * blush[:, 0] + pores * 0.1
    rough = rough * (1 - nail) + 0.27 * nail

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
    save("T_Skin_diffuse", srgb)
    save("T_Skin_nor_dx", normal * 0.5 + 0.5)
    save("T_Skin_arm", np.stack([occlusion, np.clip(rough_map, 0, 1), np.zeros_like(occlusion)], -1))


def draw_hair(color, height, where, facing, filled):
    """Къси тъмни косъмчета по предмишницата и гърба на дланта."""
    rng = np.random.default_rng(12)
    rows, columns = np.nonzero(filled)
    pick = rng.integers(0, len(rows), 26000)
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
        length, bend, dark = rng.uniform(14, 44), rng.normal(0, 0.012), rng.uniform(0.25, 0.7)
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
    image = bpy.data.images.new(name, SIZE, SIZE, alpha=False)
    image.colorspace_settings.name = "Non-Color"
    flat = np.ones((SIZE, SIZE, 4), np.float32)
    flat[..., :3] = np.clip(data, 0, 1)
    image.pixels.foreach_set(flat[::-1].ravel())
    image.filepath_raw = str(ASSETS / "Textures" / f"{name}.png")
    image.file_format = "PNG"
    image.save()


# ------------------------------------------------------------------ Ръкавът и часовникът

def sleeve(center):
    """Работно яке: набран ръкав, маншет с два шева и копче."""
    m = Model("Sleeve")
    cx, cz = center

    def cloth(u, v):
        a, y = 2 * math.pi * u, -4.6 - 40 * v
        rx, rz = 3.75 + 1.7 * v, 4.05 + 1.5 * v
        q = V((math.cos(a) * 1.5, math.sin(a) * 1.5, y * 0.34))
        gather = 1 - math.exp(-max(0, -y - 9.4) / 2.2)
        folds = 0.62 * noise.noise(V((q.x * 0.8, q.y * 0.8, q.z * 2.3))) + 0.34 * noise.noise(V((q.x * 1.9 + 7, q.y * 1.9, q.z * 3.6))) + 0.10 * noise.noise(q * 5)
        ridge = 0.55 * (1 - abs(noise.noise(V((q.x * 0.9 + 3, q.y * 0.9, q.z * 1.6)))) * 3.2)
        out = gather * (folds + max(0, ridge) * 0.7 + 0.35) + 0.05 * noise.noise(q * 9)
        return cx + 0.02 * -y + math.cos(a) * (rx + out), y, cz - 0.10 * (-y - 4.6) + math.sin(a) * (rz + out)
    middle = lambda p: V((p.x - cx, 0, p.z - cz))
    surface(m, "Sleeve", 160, 220, cloth, middle, (28, 40))

    def lining(u, v):
        a = 2 * math.pi * u
        y = -4.6 - 4 * v
        return cx + math.cos(a) * (3.55 - 0.25 * v), y, cz + math.sin(a) * (3.85 - 0.25 * v)
    surface(m, "Sleeve", 96, 6, lining, lambda p: -middle(p), (24, 4))
    ring = lambda y, grow: [(cx + 0.02 * -y + math.cos(k * math.pi / 48) * (3.75 + grow + 1.7 * (-y - 4.6) / 40), y,
                             cz - 0.10 * (-y - 4.6) + math.sin(k * math.pi / 48) * (4.05 + grow + 1.5 * (-y - 4.6) / 40)) for k in range(96)]
    m.tube(ring(-4.62, -0.08), 0.17, "Sleeve", sides=10, closed=True)
    m.tube(ring(-9.5, 0.10), 0.13, "Sleeve", sides=8, closed=True)
    for y in (-5.0, -5.35, -9.15):
        points = ring(y, 0.035)
        for k in range(0, 96):
            a, b = V(points[k]), V(points[(k + 1) % 96])
            m.tube([a.lerp(b, 0.12), a.lerp(b, 0.88)], 0.028, "Thread", sides=5, wear=0)
    # Копчето е от страната на палеца, леко към гледащия.
    a = math.radians(222)
    out = V((math.cos(a), 0, math.sin(a)))
    button = Frame(V((cx, -7.2, cz)) + V((math.cos(a) * 3.88, 0, math.sin(a) * 4.18)), (0, 1, 0), out.cross(V((0, 1, 0))), out)
    m.lathe([(0.72, 0), (0.74, 0.12), (0.66, 0.2), (0.5, 0.15), (0, 0.15)], "Bakelite", button, 28, 0)
    for x, y in ((-0.16, -0.16), (0.16, -0.16), (-0.16, 0.16), (0.16, 0.16)):
        m.lathe([(0.07, 0.16), (0, 0.17)], "Thread", button.at(x, y), 8, 0)
    return m


def watch(center, radii):
    """Служебен часовник: гумиран корпус, стоманен безел с болтове, бутони, стъкло и каишка."""
    m = Model("SM_Watch")
    face = Frame((0, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
    outline = rounded(6.9, 5.7, 1.5)
    m.plate(rounded(6.3, 5.0, 1.3), 1.3, "WatchBody", face.at(c=-2.0), bevel=0.3, margin=0.2, wear=0)
    m.plate(outline, 1.25, "WatchBody", face.at(c=-1.45), bevel=0.32, margin=0.3, wear=0)
    # Предпазни ръбове около бутоните.
    for a in (-3.35, 3.35):
        for b in (-2.05, 0, 2.05):
            m.box((a, b, -0.75), (0.75, 0.62, 1.15), "WatchBody", face, bevel=0.22, wear=0)
        for b in (-1.05, 1.05):
            push = Frame(face.point((a * 0.98, b, -0.72)), face.b, face.c, face.a * math.copysign(1, a))
            m.lathe([(0.36, -0.2), (0.36, 0.42), (0.31, 0.5), (0, 0.5)], "Steel", push, 28, 0.35)
            for k in range(14):
                t = 2 * math.pi * k / 14
                m.box((math.cos(t) * 0.36, math.sin(t) * 0.36, 0.2), (0.045, 0.045, 0.34), "Steel", push.at(), bevel=0.012, wear=0.5)
    # Безел от две стъпала с матова и лъскава част.
    m.plate(rounded(6.35, 5.15, 1.25), 0.34, "Steel", face.at(c=-0.22), rounded(5.5, 3.72, 0.42), bevel=0.09, margin=0.06, wear=0.12)
    m.plate(rounded(5.95, 4.75, 1.05), 0.52, "Gunmetal", face.at(c=-0.22), rounded(5.36, 3.36, 0.36), bevel=0.12, margin=0.05, wear=0.18)
    m.plate(rounded(5.42, 3.44, 0.36), 0.24, "WatchBody", face.at(c=-0.22), rounded(4.94, 2.86, 0.12), bevel=0.1, margin=0.03, wear=0)
    for a in (-2.62, 2.62):
        for b in (-1.98, 1.98):
            screw = face.at(a, b, 0.29, spin=a * 31 + b * 17)
            m.lathe([(0.23, -0.05), (0.23, 0.05), (0.19, 0.09), (0.115, 0.09), (0.1, 0.0), (0, 0.0)], "Steel", screw, 24, 0.4)
    m.picture(3.9, 0.36, spot("watch"), "Cabin", face.at(0, 2.02, 0.405))
    m.picture(4.9, 0.30, spot("keys"), "Cabin", face.at(0, -2.03, 0.405))
    m.plate(rounded(5.4, 3.4, 0.34), 0.05, "Watch_glass", face.at(c=0.13), bevel=0.012, margin=0.02, wear=0)

    # Каишка: обхваща китката от горния до долния край на корпуса.
    cx, cz = center
    rx, rz = radii
    path = []
    start = math.radians(118)
    for k in range(73):
        t = start - (2 * start) * k / 72
        path.append((cx + math.cos(t) * (rx + 0.24), cz + math.sin(t) * (rz + 0.24)))
    path = [(-0.75 + 1.45, 2.75)] + path + [(0.7, -2.75)]
    width = lambda k: 2.35 - 0.45 * min(1, min(k, len(path) - 1 - k) / 14)
    P, N, U, F = [], [], [], []
    profile = [(-1, -1), (-1, 0.55), (-0.86, 1), (0.86, 1), (1, 0.55), (1, -1)]
    length = 0
    for k, (x, z) in enumerate(path):
        before, after = path[max(k - 1, 0)], path[min(k + 1, len(path) - 1)]
        tangent = V((after[0] - before[0], 0, after[1] - before[1])).normalized()
        out = V((tangent.z, 0, -tangent.x))
        out = out if out.dot(V((x - cx, 0, z - cz))) > 0 else -out
        if k:
            length += math.dist(path[k - 1], path[k])
        # Напречни ребра по гумата.
        rise = 0.17 + (0.06 if int(length / 0.42) % 2 else 0)
        for j, (s, h) in enumerate(profile):
            P.append(V((x, 0, z)) + V((0, 1, 0)) * s * width(k) / 2 + out * (h * rise if h > 0 else h * 0.12))
            N.append((V((0, s if abs(s) == 1 else 0, 0)) + out * max(h, 0)).normalized())
            U.append((j * 0.006, length / 100))
    for k in range(len(path) - 1):
        for j in range(len(profile) - 1):
            a = k * len(profile) + j
            F.append([a, a + 1, a + len(profile) + 1, a + len(profile)])
    m.add(P, N, F, U, "Strap", 0.0)
    for z in (2.72, -2.72):
        m.tube([(0.72, -1.5, z), (0.72, 1.5, z)], 0.17, "Steel", sides=14, wear=0.3)
    # Гайка на каишката
    for t in (math.radians(-88), math.radians(-72)):
        x, z = cx + math.cos(t) * (rx + 0.36), cz + math.sin(t) * (rz + 0.36)
        out = V((math.cos(t), 0, math.sin(t)))
        m.box((0, 0, 0.05), (2.25, 0.5, 0.26), "Strap", Frame((x, 0, z), (0, 1, 0), out.cross(V((0, 1, 0))), out), bevel=0.09, wear=0)
    return m


# ------------------------------------------------------------------ Сглобяване

def export(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(ASSETS / "Models" / f"{obj.name}.fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE",
                             use_tspace=False, colors_type="LINEAR", add_leaf_bones=False, bake_anim=False, path_mode="STRIP")
    print("MODEL", obj.name, [round(d * 100, 1) for d in obj.dimensions], len(obj.data.polygons), [m.name for m in obj.data.materials])


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    hand, chains = load_hand()
    names, weights = skin_weights(hand, chains)
    mesh = hand.data
    points, normals = np.array([v.co for v in mesh.vertices]), np.array([v.normal for v in mesh.vertices])
    if "--shape-only" not in sys.argv:
        paint_skin(hand, points, normals, chains)
    bent = curl(points, names, weights, chains)
    # Къде е китката под часовника.
    band = np.abs(points[:, 2] - WRIST) < 0.006
    low, high = points[band].min(0), points[band].max(0)
    back_y, center_y, center_x = low[1], (low[1] + high[1]) / 2, (low[0] + high[0]) / 2
    lift = 1.72                                   # толкова е гърбът на корпуса зад екрана
    to_unreal = lambda p: np.stack([(p[:, 1] - back_y) * 100 * SCALE + lift, -(p[:, 2] - WRIST) * 100 * SCALE, -(p[:, 0] - center_x) * 100 * SCALE], 1)
    u = to_unreal(bent)
    center = ((center_y - back_y) * 100 * SCALE + lift, 0.0)
    radii = ((high[1] - low[1]) * 50 * SCALE, (high[0] - low[0]) * 50 * SCALE)
    print("wrist center", center, "radii", radii)
    # Blender е с десни оси, затова Y се обръща. Огледалото прави ръката лява.
    mesh.vertices.foreach_set("co", (np.stack([u[:, 0], -u[:, 1], u[:, 2]], 1) / 100).astype(np.float32).ravel())
    mesh.flip_normals()
    mesh.materials.clear()
    mesh.materials.append(bpy.data.materials.new("Skin"))
    mesh.uv_layers[0].name = "UV"
    for name in [a.name for a in mesh.color_attributes]:
        mesh.color_attributes.remove(mesh.color_attributes[name])
    wear = mesh.color_attributes.new("Wear", "BYTE_COLOR", "CORNER")
    wear.data.foreach_set("color_srgb", np.tile([0, 0, 0, 1], len(mesh.loops)).astype(np.float32))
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
    clock = watch(center, radii).build()
    export(hand)
    export(clock)
    if "--preview" in sys.argv:
        preview(Path(sys.argv[sys.argv.index("--preview") + 1]), hand, clock)


def preview(folder, hand, clock):
    """Бърза снимка само за проверка."""
    colors = {"Sleeve": (0.028, 0.045, 0.075), "Thread": (0.2, 0.17, 0.1), "WatchBody": (0.03, 0.034, 0.03), "Strap": (0.016, 0.016, 0.016), "Bakelite": (0.03, 0.016, 0.011),
              "Steel": (0.5, 0.5, 0.49), "Gunmetal": (0.12, 0.12, 0.125), "Cabin": (0.5, 0.5, 0.5), "Watch_glass": (0.02, 0.0, 0.0)}
    for material in bpy.data.materials:
        material.use_nodes = True
        nodes, links = material.node_tree.nodes, material.node_tree.links
        shader = next((n for n in nodes if n.type == "BSDF_PRINCIPLED"), None)
        if not shader:
            continue
        if material.name == "Skin":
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
            shader.inputs["Metallic"].default_value = 1.0 if material.name in ("Steel", "Gunmetal") else 0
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
    for name, place, lens in (("arm_full", (-0.28, -0.04, 0.06), 36), ("arm_close", (-0.2, -0.13, 0.05), 42)):
        camera.location = place
        look = V((0.02, place[1], 0))
        camera.rotation_euler = (look - camera.location).to_track_quat("-Z", "Y").to_euler()
        camera.data.lens = lens
        scene.render.filepath = str(folder / f"{name}.png")
        bpy.ops.render.render(write_still=True)


main()
