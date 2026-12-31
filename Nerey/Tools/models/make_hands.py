"""Прави новите ръце на героя: ръкавица с кости, кожата на китката, ръкав от симулация на плат и часовника с нова каишка.

Ръкавицата е „military glove“ от alixor22 (CC BY 4.0, ASSETS.md). Тук тя се изглажда, уголемява се до мъжка ръка и получава кости.
Всичко друго е собствена работа. Мерките са в hands_layout.py.

Ред:
  blender -b --factory-startup -P make_hands.py -- --prepare      формата на ръкавицата за hand_textures.py
  uv run --with pillow --with numpy --with scipy python hand_textures.py
  blender -b --factory-startup -P make_hands.py -- --sleeve       симулацията на ръкава, около минута
  blender -b --factory-startup -P make_hands.py                   моделите SK_Arm и SM_Watch и позите
Само за проверка: добави --preview папка
"""
import collections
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

import hands_layout as L  # noqa: E402
from cabin import surface  # noqa: E402
from cabin_layout import spot  # noqa: E402
from shapes import V, Frame, Model, chamfered, rounded  # noqa: E402

ASSETS = HERE.parents[1] / "SourceAssets"
GLOVE = ASSETS / "Downloads" / "glove" / "fbx" / "source" / "military glove.fbx"
WORK = ASSETS / "Downloads" / "glove" / "work"
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []


# ------------------------------------------------------------------ Ръкавицата

def islands(mesh):
    """Парчетата на развивката, от най-голямото."""
    uv = np.array([d.uv for d in mesh.uv_layers[0].data])
    parent = list(range(len(mesh.polygons)))

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a
    edges = {}
    for face in mesh.polygons:
        loops = list(face.loop_indices)
        for i, a in enumerate(loops):
            b = loops[(i + 1) % len(loops)]
            key = frozenset((mesh.loops[k].vertex_index, *uv[k].round(4)) for k in (a, b))
            if key in edges:
                parent[find(face.index)] = find(edges[key])
            else:
                edges[key] = face.index
    groups = collections.defaultdict(list)
    for k in range(len(parent)):
        groups[find(k)].append(k)
    number = np.zeros(len(parent), np.int32)
    for k, faces in enumerate(sorted(groups.values(), key=len, reverse=True)):
        number[faces] = k
    return number


# Парчетата по ред: гръб, плочка с кокалчетата, длан, лента, четирите подложки по пръстите, край на лентата.
BACK, PLATE, PALM, STRAP = 0, 1, 2, 3
RUBBER = (1, 3, 4, 5, 6, 7, 8)


def load_glove():
    bpy.ops.import_scene.fbx(filepath=str(GLOVE))
    glove = next(o for o in bpy.data.objects if o.type == "MESH")
    mesh = glove.data
    g = np.array([glove.matrix_world @ v.co for v in mesh.vertices]) * 100
    model = np.stack([-g[:, 2], g[:, 0], g[:, 1]], 1)
    glove.parent = None
    glove.matrix_world = Matrix.Identity(4)
    part = islands(mesh)
    # Протекторите се смекчават: острите им ръбове се заоблят, както при мека гума.
    soft = np.zeros(len(model))
    for face in mesh.polygons:
        if part[face.index] in RUBBER:
            soft[list(face.vertices)] = 0.5 if part[face.index] == STRAP else 1.0
    near = [[] for _ in model]
    for e in mesh.edges:
        a, b = e.vertices
        near[a].append(b)
        near[b].append(a)
    for step in range(5):
        # Едно свиване и едно разпускане: ръбовете се заоблят, без частта да се стопи.
        for rate in (0.42, -0.36):
            mean = np.array([model[n].mean(0) if n else model[k] for k, n in enumerate(near)])
            model = model + (mean - model) * (soft * rate)[:, None]
    points = np.array([L.place(p) for p in model])
    put(mesh, points)
    while len(mesh.uv_layers) > 1:
        mesh.uv_layers.remove(mesh.uv_layers[1])
    mesh.uv_layers[0].name = "UV"
    return glove, points, part


def put(mesh, points):
    """Blender е с десни оси, Unreal с леви: Y се обръща при записа."""
    mesh.vertices.foreach_set("co", (points * (1, -1, 1) / 100).astype(np.float32).ravel())
    mesh.update()


def take(mesh):
    out = np.zeros(len(mesh.vertices) * 3, np.float32)
    mesh.vertices.foreach_get("co", out)
    return out.reshape(-1, 3).astype(float) * (100, -100, 100)


def prepare():
    glove, points, part = load_glove()
    mesh = glove.data
    mesh.shade_smooth()
    mesh.calc_loop_triangles()
    uv = np.array([d.uv for d in mesh.uv_layers[0].data])
    normal = np.array([v.normal for v in mesh.vertices]) * (1, -1, 1)
    loops = np.array([t.loops[:] for t in mesh.loop_triangles])
    corners = np.array([t.vertices[:] for t in mesh.loop_triangles])
    WORK.mkdir(exist_ok=True)
    np.savez(WORK / "glove.npz", uv=uv[loops], points=points[corners], normals=normal[corners], part=part[[t.polygon_index for t in mesh.loop_triangles]])
    print("PREPARED", len(corners), "triangles", points.min(0).round(1), points.max(0).round(1))

# ------------------------------------------------------------------ Костите

HAND_TIP = L.place((-0.5, -1.0, 0.4))
WRIST = L.place(L.WRIST_MODEL)
ELBOW_AT = (L.axis_at(L.ELBOW)[0], L.ELBOW, L.axis_at(L.ELBOW)[1])
SHOULDER = (L.axis_at(-50.0)[0], -50.0, L.axis_at(-50.0)[1])
CHAINS = {name: [np.array(L.place(p)) for p in chain] for name, chain in L.JOINTS.items()}
# име: (родител, начало, край). Коренът е предмишницата: часовникът е неподвижен спрямо нея.
BONES = {"lower": (None, ELBOW_AT, WRIST), "upper": ("lower", ELBOW_AT, SHOULDER), "hand": ("lower", WRIST, HAND_TIP)}
for _name, _chain in CHAINS.items():
    for _k in range(3):
        BONES[f"{_name}_{_k}"] = (f"{_name}_{_k - 1}" if _k else "hand", tuple(_chain[_k]), tuple(_chain[_k + 1]))


def flip(p):
    return Vector((p[0], -p[1], p[2])) / 100


def make_rig():
    rig = bpy.data.objects.new("Armature", bpy.data.armatures.new("Armature"))
    bpy.context.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode="EDIT")
    made = {}
    for name, (parent, head, tail) in BONES.items():
        bone = made[name] = rig.data.edit_bones.new(name)
        bone.head, bone.tail = flip(head), flip(tail)
        if parent:
            bone.parent = made[parent]
    bpy.ops.object.mode_set(mode="OBJECT")
    return rig


def weigh_glove(glove, rig, part):
    """Тежести по топлина от костите. Твърдите подложки не се огъват, а вървят цели с пръста си."""
    bpy.ops.object.select_all(action="DESELECT")
    glove.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.parent_set(type="ARMATURE_AUTO")
    names = list(BONES)
    W = np.zeros((len(glove.data.vertices), len(names)))
    groups = [names.index(g.name) for g in glove.vertex_groups]
    for v in glove.data.vertices:
        for g in v.groups:
            W[v.index, groups[g.group]] = g.weight
    empty = W.sum(1) < 1e-4
    print("vertices without heat weights:", int(empty.sum()))
    points = take(glove.data)
    if empty.any():
        known = np.nonzero(~empty)[0]
        for k in np.nonzero(empty)[0]:
            W[k] = W[known[np.argmin(((points[known] - points[k]) ** 2).sum(1))]]
    W[:, names.index("upper")] = 0
    # Гърбът на дланта между кокалчетата и китката е на ръката, не на пръстите.
    W /= W.sum(1, keepdims=True)
    faces = collections.defaultdict(set)
    for f in glove.data.polygons:
        faces[part[f.index]].update(f.vertices)
    for k in (4, 5, 6, 7):
        block = list(faces[k])
        W[block] = W[block].mean(0)
    plate = np.array(sorted(faces[PLATE]))
    knuckle = np.mean([CHAINS[f][0][1] for f in ("index", "middle", "ring", "pinky")])
    rigid = np.clip((knuckle + 0.6 - points[plate, 1]) / 1.4, 0, 1)[:, None]
    only = np.eye(len(names))[names.index("hand")]
    W[plate] = W[plate] * (1 - rigid) + only * rigid
    # Лентата и маншетът вървят с предмишницата, преходът е по гънката на китката.
    band = np.array([L.smooth(WRIST[1] + 1.2, WRIST[1] - 2.0, y) for y in points[:, 1]])[:, None]
    arm = np.eye(len(names))[names.index("lower")]
    W = W * (1 - band) + arm * band
    glove.modifiers.clear()
    glove.parent = None
    glove.vertex_groups.clear()
    keep = [glove.vertex_groups.new(name=n) for n in names]
    for k, row in enumerate(W):
        top = np.argsort(row)[-4:]
        row = row[top] / row[top].sum()
        for g, w in zip(top, row):
            if w > 1e-3:
                keep[g].add([k], float(w), "REPLACE")
    return W


def refine(glove, levels=2):
    """Гладка форма вместо ъглите на оригинала."""
    modifier = glove.modifiers.new("smooth", "SUBSURF")
    modifier.levels = levels
    modifier.uv_smooth = "PRESERVE_BOUNDARIES"
    bpy.context.view_layer.objects.active = glove
    bpy.ops.object.modifier_apply(modifier=modifier.name)


# ------------------------------------------------------------------ Китката и ръкавът

def round_arm(angle, y, more=0.0):
    """Точка по кожата: леко сплескан овал. angle е около Y, от +X към +Z."""
    a, b = L.arm_at(y)
    c, s = math.cos(angle), math.sin(angle)
    r = (abs(c / a) ** 2.35 + abs(s / b) ** 2.35) ** (-1 / 2.35) + more
    x, z = L.axis_at(y)
    return V((x + c * r, y, z + s * r))


def wrist_skin():
    m = Model("Wrist")
    around, rows = 112, 72
    P, N, U, F = [], [], [], []
    for k in range(rows + 1):
        v = k / rows
        y = L.SKIN[0] + (L.SKIN[1] - L.SKIN[0]) * v
        for i in range(around + 1):
            a = 2 * math.pi * i / around
            # Две сухожилия откъм дланта и костта на китката откъм кутрето.
            grow = 0.10 * math.exp(-((a - 0.18) / 0.10) ** 2) + 0.08 * math.exp(-((a - 6.0) / 0.12) ** 2)
            grow *= L.smooth(-6, 4, y)
            grow += 0.22 * math.exp(-((a - 2.35) / 0.42) ** 2 - ((y - 5.4) / 1.3) ** 2)
            q, near = round_arm(a, y, grow), round_arm(a + 0.01, y, grow)
            along = round_arm(a, y + 0.1, grow) - q
            n = (near - q).cross(along)
            x, z = L.axis_at(y)
            n = n if n.dot(V((q.x - x, 0, q.z - z))) > 0 else -n
            P.append(q)
            N.append(n.normalized())
            U.append((i / around, 1 - v))
    for k in range(rows):
        for i in range(around):
            a = k * (around + 1) + i
            F.append([a, a + 1, a + around + 2, a + around + 1])
    m.add(P, N, F, U, "Wrist")
    return m


CUFF, SEAM, SLEEVE_END = -4.55, -9.9, -48.0
SLEEVE_TOP = -100.0
# Колко е по-дълъг платът, колко е хлабав ръкавът и колко е корава тъканта.
FOLDS = {"name": "", "slack": 1.18, "ease": 1.25, "bend": 10.0, "fall": 0.6}
for _word in ARGS:
    if "=" in _word:
        _key, _value = _word.split("=")
        FOLDS[_key] = _value if _key == "name" else float(_value)


def simulate_sleeve():
    """Платът е по-дълъг от ръката, набран е в маншета, прегъва се при лакътя и пада надолу от тежестта си."""
    around, rows, unit, slack = 96, 150, 0.1, FOLDS["slack"]
    start, pushed = [], []
    for k in range(rows + 1):
        v = k / rows
        y = SEAM + (SLEEVE_END - SEAM) * v
        open_ = 1 - math.exp(-v * 9)
        for i in range(around):
            a = 2 * math.pi * i / around
            wave = 0.10 * math.sin(a * 19 + 2.3 * math.sin(a * 3)) * math.exp(-v * 14) + 0.16 * noise.noise(V((math.cos(a) * 2, math.sin(a) * 2, v * 22)))
            q = round_arm(a, y, 0.42 + FOLDS["ease"] * open_ + 0.35 * v + wave)
            pushed.append(V((q.x, -q.y, q.z)) * unit)
            start.append(V((q.x, -(SEAM + (SLEEVE_END - SEAM) * slack * v), q.z)) * unit)
    faces = [[k * around + i, k * around + (i + 1) % around, (k + 1) * around + (i + 1) % around, (k + 1) * around + i] for k in range(rows) for i in range(around)]
    mesh = bpy.data.meshes.new("cloth")
    mesh.from_pydata(start, [], faces)
    cloth = bpy.data.objects.new("cloth", mesh)
    bpy.context.collection.objects.link(cloth)
    cloth.shape_key_add(name="Basis")
    key = cloth.shape_key_add(name="Pushed")
    for i, q in enumerate(pushed):
        key.data[i].co = q
    for frame, value in ((1, 0.0), (32, 1.0)):
        key.value = value
        key.keyframe_insert("value", frame=frame)
    pin = cloth.vertex_groups.new(name="pin")
    pin.add(list(range(around)) + list(range(rows * around, (rows + 1) * around)), 1.0, "REPLACE")

    sides, length = 48, 60
    points = []
    for k in range(length + 1):
        y = SEAM + 3 + (SLEEVE_END * slack - SEAM - 6) * k / length
        for i in range(sides):
            q = round_arm(2 * math.pi * i / sides, max(y, SLEEVE_END - 4))
            points.append(V((q.x, -y, q.z)) * unit)
    inside = bpy.data.meshes.new("inside")
    inside.from_pydata(points, [], [[k * sides + i, k * sides + (i + 1) % sides, (k + 1) * sides + (i + 1) % sides, (k + 1) * sides + i] for k in range(length) for i in range(sides)])
    inside.update()
    middle = sum((V(q) for q in points[:sides]), V()) / sides
    if inside.polygons[0].normal.dot(inside.polygons[0].center - middle) < 0:
        inside.flip_normals()
    body = bpy.data.objects.new("inside", inside)
    bpy.context.collection.objects.link(body)
    body.modifiers.new("hit", "COLLISION")
    body.collision.thickness_outer = 0.02
    body.collision.cloth_friction = 9

    cloth_ = cloth.modifiers.new("cloth", "CLOTH")
    s = cloth_.settings
    s.quality, s.mass, s.air_damping = 5, 0.32, 2.5
    s.tension_stiffness = s.compression_stiffness = 26
    s.shear_stiffness, s.bending_stiffness = 9, FOLDS["bend"]
    s.vertex_group_mass = "pin"
    s.rest_shape_key = cloth.data.shape_keys.key_blocks["Basis"]
    cloth_.collision_settings.distance_min = 0.024
    cloth_.collision_settings.use_self_collision = True
    cloth_.collision_settings.self_distance_min = 0.016
    last = 56
    scene = bpy.context.scene
    # Слаба тежест: иначе отгоре платът се опъва и там няма гънки.
    scene.gravity = (0, 0, -9.81 * FOLDS["fall"])
    scene.frame_start, scene.frame_end = 1, last
    cloth_.point_cache.frame_start, cloth_.point_cache.frame_end = 1, last
    began = time.time()
    for frame in range(1, last + 1):
        scene.frame_set(frame)
    done = cloth.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    result = np.array([(q.co.x, -q.co.y, q.co.z) for q in done.vertices]) / unit
    print("SLEEVE simulated in", round(time.time() - began, 1), "s, x", result[:, 0].min().round(1), result[:, 0].max().round(1), "z", result[:, 2].min().round(1), result[:, 2].max().round(1))
    WORK.mkdir(exist_ok=True)
    np.savez(WORK / f"sleeve{FOLDS['name']}.npz", points=result.reshape(rows + 1, around, 3), slack=slack)


def sleeve():
    """Ръкавът: платът от симулацията, прилепнал маншет с припокриване, шевове и копче."""
    m = Model("Sleeve")
    G = np.load(WORK / f"sleeve{FOLDS['name']}.npz")
    grid, slack = G["points"], float(G["slack"])
    rows, around = grid.shape[0] - 1, grid.shape[1]
    # Между точките на симулацията се слагат още: гънките стават гладки.
    for axis in (0, 1):
        after = np.roll(grid, -1, axis)
        before, later = np.roll(grid, 1, axis), np.roll(grid, -2, axis)
        middle_ = (grid + after) * 0.5625 - (before + later) * 0.0625
        if axis == 0:
            middle_[[0, -2]] = (grid + after)[[0, -2]] / 2
        dense = np.stack([grid, middle_], axis + 1).reshape([n * (2 if k == axis else 1) for k, n in enumerate(grid.shape)])
        grid = dense[:-1] if axis == 0 else dense
    rows, around = grid.shape[0] - 1, grid.shape[1]
    # Дребни остри зъбци между съседни точки.
    for _ in range(1):
        soft = (np.roll(grid, 1, 1) + np.roll(grid, -1, 1)) / 4 + grid / 2
        soft[1:-1] = (soft[:-2] + soft[2:]) / 4 + soft[1:-1] / 2
        grid = grid * 0.35 + soft * 0.65
    side = np.roll(grid, -1, 1) - np.roll(grid, 1, 1)
    down = np.gradient(grid, axis=0)
    normal = np.cross(side, down)
    normal /= np.maximum(np.linalg.norm(normal, axis=2, keepdims=True), 1e-9)
    axis = np.array([[L.axis_at(y)[0], y, L.axis_at(y)[1]] for y in grid[:, :, 1].mean(1)])[:, None]
    if ((grid - axis) * normal).sum() < 0:
        normal = -normal
    reach = np.linalg.norm((grid - axis)[..., [0, 2]], axis=2)
    lift = reach - (np.roll(reach, 4, 1) + np.roll(reach, -4, 1) + np.roll(reach, 9, 1) + np.roll(reach, -9, 1)) / 4
    wear = np.clip(lift / 0.22, 0, 1) ** 1.5 * 0.75
    P, N, U, W, F = [], [], [], [], []
    wide = 0.36                                    # толкова метра е платът в обиколка
    for k in range(rows + 1):
        for i in range(around + 1):
            j = i % around
            P.append(V(grid[k, j]))
            N.append(V(normal[k, j]))
            W.append(float(wear[k, j]))
            U.append((i / around * wide, 0.06 + k / rows * (SEAM - SLEEVE_END) * slack / 100))
    for k in range(rows):
        for i in range(around):
            a = k * (around + 1) + i
            F.append([a, a + 1, a + around + 2, a + around + 1])
    m.add(P, N, F, U, "Camo", W)

    # Нагоре ръкавът продължава далеч зад рамото: при протегната ръка краят му никога не бива да се вижда.
    last, end_axis = grid[-1], L.axis_at(SLEEVE_END)

    def upper(u, v):
        a = 2 * math.pi * u
        y = SLEEVE_END - (SLEEVE_END - SLEEVE_TOP) * v
        k = u * around
        i = int(k) % around
        edge = V(last[i]).lerp(V(last[(i + 1) % around]), k - int(k))
        fold = 0.50 * noise.noise(V((math.cos(a) * 1.3, math.sin(a) * 1.3, y * 0.15))) + 0.22 * noise.noise(V((math.cos(a) * 3, math.sin(a) * 3, y * 0.4)))
        q = round_arm(a, y, 1.35 + fold)
        x, z = L.axis_at(y)
        kept = V((edge.x - end_axis[0] + x, y + (edge.y - SLEEVE_END) * (1 - v), edge.z - end_axis[1] + z))
        return kept.lerp(q, L.smooth(0.0, 0.22, v))
    surface(m, "Camo", around, 90, upper, lambda q: V((q.x - L.axis_at(q.y)[0], 0, q.z - L.axis_at(q.y)[1])), (36, SLEEVE_END - SLEEVE_TOP))

    turn, begin = 1.12, math.radians(232)
    middle = lambda y: V((L.axis_at(y)[0], y, L.axis_at(y)[1]))
    out = lambda q: V((q.x - middle(q.y).x, 0, q.z - middle(q.y).z))

    def ring(u, y, lift=0.0):
        a = begin - 2 * math.pi * turn * u
        soft = 0.09 * noise.noise(V((math.cos(a) * 1.6, math.sin(a) * 1.6, y * 0.5 + 4))) + 0.05 * noise.noise(V((math.cos(a) * 4, math.sin(a) * 4, y * 1.5)))
        layer = 0.17 * max(0.0, 1 - u / 0.15) ** 0.7 if u < 0.15 else 0.0
        # Прилепва към ръката: платът е на 2-3 милиметра от кожата и малко хлабав отдолу, където виси.
        hang = 0.16 * max(0.0, -math.sin(a)) ** 2
        q = round_arm(a, y, 0.24 + 0.16 * L.smooth(CUFF, SEAM, y) + soft + layer + hang + lift)
        return V((q.x, q.y + 0.14 * math.sin(a + 0.6), q.z))

    def band(u, v):
        edge = min(v, 1 - v) / 0.035
        return ring(u, CUFF + (SEAM - 0.2 - CUFF) * v, -0.12 * (1 - min(1, edge)) ** 2)
    surface(m, "Camo", 260, 56, band, out, (28.6, 5.9))
    # Подгъвът влиза навътре и опира в кожата: отвор между ръката и ръкава няма.
    surface(m, "Camo", 200, 10, lambda u, v: ring(u, CUFF - 0.02 - 1.5 * v, -0.12 - 0.34 * v ** 0.8 - (0.17 * max(0.0, 1 - u / 0.15) ** 0.7 if u < 0.15 else 0) * v), lambda q: -out(q), (26, 1.5))
    surface(m, "Camo", 200, 4, lambda u, v: ring(u, CUFF + 0.01 * math.sin(v * math.pi), -0.115 - 0.01 * v), lambda q: V((0, 1, 0)), (26, 0.2))
    surface(m, "Camo", 4, 56, lambda u, v: band(0.0, v) - out(band(0.0, v)).normalized() * 0.17 * u, lambda q: V((math.sin(begin), 0, -math.cos(begin))), (0.3, 5.5))

    def stitch(points, size=0.020):
        for a, b in zip(points, points[1:]):
            m.tube([a.lerp(b, 0.14), (a + b) / 2 + out(a).normalized() * 0.005, a.lerp(b, 0.86)], size, "SleeveThread", sides=5, wear=0)
    steps = 170
    for y in (CUFF - 0.40, CUFF - 0.66, SEAM + 0.40, SEAM + 0.14):
        stitch([ring(u / steps, y, 0.008) for u in range(steps + 1)])
    for u in (0.012, 0.022):
        stitch([ring(u, CUFF - 0.7 - k * 0.16, 0.008) for k in range(26)])
    at = ring(0.058, (CUFF + SEAM) / 2 + 0.2, 0.0)
    away = out(at).normalized()
    button = Frame(at + away * 0.01, (0, 1, 0), away.cross(V((0, 1, 0))), away)
    m.lathe([(0.55, 0), (0.60, 0.05), (0.60, 0.13), (0.55, 0.18), (0.46, 0.17), (0.40, 0.12), (0, 0.11)], "ButtonPlastic", button, 40, 0)
    for x, y in ((-0.11, -0.11), (0.11, -0.11), (-0.11, 0.11), (0.11, 0.11)):
        m.lathe([(0.05, 0.115), (0, 0.12)], "SleeveThread", button.at(x, y), 8, 0)
    for a, b in (((-0.11, -0.11), (0.11, 0.11)), ((0.11, -0.11), (-0.11, 0.11))):
        m.tube([button.point((*a, 0.12)), button.point((0, 0, 0.155)), button.point((*b, 0.12))], 0.03, "SleeveThread", sides=6, wear=0)
    for s in (-1, 1):
        stitch([button.point((s * 0.08, -0.74 + 0.09 * k, 0.02)) for k in range(17)], 0.026)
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


def bind(obj, weights):
    """weights: функция от Y, връща {кост: тежест}."""
    groups = {n: obj.vertex_groups.new(name=n) for n in BONES}
    for v, y in zip(obj.data.vertices, take(obj.data)[:, 1]):
        for name, w in weights(y).items():
            if w > 1e-3:
                groups[name].add([v.index], w, "REPLACE")


def elbow_weights(y):
    t = L.smooth(L.ELBOW + 5.5, L.ELBOW - 5.5, y)
    return {"lower": 1 - t, "upper": t}


# ------------------------------------------------------------------ Позите

def quat(R):
    """Матрица в кватернион (x, y, z, w). Същата сметка като в Unreal."""
    q = Matrix(R.tolist()).to_quaternion()
    return (q.x, q.y, q.z, q.w)


def turn_about(axis, degrees):
    return np.array(Matrix.Rotation(math.radians(degrees), 3, Vector(axis)))


def flex_axis(finger):
    chain = CHAINS[finger]
    if finger == "thumb":
        return np.cross(chain[2] - chain[1], np.array((0.45, 0.25, 1.0)))
    # Равнината, в която пръстът вече е леко свит, но без големи отклонения между пръстите.
    own = np.cross(chain[1] - chain[0], chain[3] - chain[1])
    common = np.cross(chain[1] - chain[0], (1.0, 0, 0))
    a = own / np.linalg.norm(own) * 0.4 + common / np.linalg.norm(common) * 0.6
    return a / np.linalg.norm(a)


def rotations(pose):
    """pose: {пръст: (сгъване основа, средна, крайна, разперване, завъртане), "hand": матрица, "upper": матрица}."""
    R = {name: np.eye(3) for name in BONES}
    for finger in CHAINS:
        bend = pose.get(finger, (0, 0, 0, 0, 0))
        axis = flex_axis(finger)
        along = CHAINS[finger][1] - CHAINS[finger][0]
        for k in range(3):
            R[f"{finger}_{k}"] = turn_about(axis, bend[k])
        R[f"{finger}_0"] = turn_about((1, 0, 0), bend[3]) @ turn_about(along, bend[4]) @ R[f"{finger}_0"]
    for name in ("hand", "upper"):
        if name in pose:
            R[name] = pose[name]
    return R


def moves(R):
    """Преместване на всяка кост спрямо покоя, както го смята и UArmRig в играта."""
    out = {}
    for name, (parent, head, _) in BONES.items():
        own = np.eye(4)
        own[:3, :3] = R[name]
        own[:3, 3] = np.array(head) - R[name] @ np.array(head)
        out[name] = out[parent] @ own if parent else own
    return out


def posed(points, W, R):
    D = moves(R)
    H = np.c_[points, np.ones(len(points))]
    return sum((H @ D[name].T)[:, :3] * W[:, k:k + 1] for k, name in enumerate(BONES))


# Отпусната длан, леко свита в юмрук: така виси, докато героят гледа часовника.
WATCH = {"index": (-2, 31, 20, -2, 0), "middle": (-4, 29, 16, 0, 0), "ring": (-3, 26, 12, 2, 0), "pinky": (-3, 22, 14, 6, 0), "thumb": (-4, 4, 14, -4, 0),
         "hand": turn_about((0, 0, 1), -4) @ turn_about((1, 0, 0), 5)}

# Телефонът като заоблена кутия: a надясно, b нагоре, c към очите. Мерките са същите като на SM_Phone.
BOX, BOX_CENTER, BOX_ROUND = np.array((2.93, 6.0, 1.05)), np.array((0.0, 0.0, -0.05)), 0.3
LEAN, PALM_AT, ELBOW_WAY, THUMB_PAD = 58.0, (2.2, -2.6), np.array((0.60, -0.66, 0.45)), np.array((3.25, 1.9, 0.50))


def box_distance(q):
    d = np.abs(q - BOX_CENTER) - (BOX - BOX_ROUND)
    return np.linalg.norm(np.maximum(d, 0), axis=1) + np.minimum(d.max(1), 0) - BOX_ROUND


def phone_pose(points, W):
    """Пръстите с дебелата ръкавица се сгъват, докато опрат в телефона. Дясната ръка е огледало на лявата."""
    s, c = math.sin(math.radians(LEAN)), math.cos(math.radians(LEAN))
    fingers, thumb_side = np.array((-s, c, 0.0)), np.array((c, s, 0.0))
    axes = np.stack([(0.0, 0.0, 1.0), fingers, -thumb_side])
    four = ("index", "middle", "ring", "pinky")
    root = np.mean([CHAINS[f][0] for f in four], 0)
    names = list(BONES)
    spot = np.array((*PALM_AT, 0.0))
    to_phone = lambda p: (p - root) @ axes + spot
    base = [names.index(n) for n in ("hand", "thumb_0", "index_0", "middle_0", "ring_0", "pinky_0")]
    soft = W[:, names.index("thumb_0")] > 0.3
    near = (W[:, base].sum(1) > 0.7) & (points[:, 1] < root[1] + 1.6)
    q, give = to_phone(points[near]), np.where(soft[near], 0.35, 0.12)
    while (box_distance(q + (0, 0, spot[2])) + give).min() < 0.0:
        spot[2] -= 0.02
    print("palm depth", spot[2].round(2))
    rng = np.random.default_rng(5)
    pose = {}

    def fit(name, start, target, free, limits, over):
        own = W[:, [names.index(f"{name}_{k}") for k in range(3)]].sum(1) > 0.3
        subset = np.nonzero(own)[0]
        joint, tip = CHAINS[name][2], CHAINS[name][3]
        spots = np.argsort(np.linalg.norm(points[subset] - (joint * 0.30 + tip * 0.70) - np.array((0.75, -0.3, 0)), axis=1))[:10]
        marks = np.concatenate([subset, subset[spots]])
        start = np.array(start, float)

        def cost(v):
            q = to_phone(posed(points[marks], W[marks], rotations({name: v})))
            body, pad = q[:len(subset)], q[len(subset):].mean(0)
            inside = np.minimum(box_distance(body), 0)
            front = np.maximum(body[:, 2] - 1.0, 0) * np.maximum(over - np.abs(body[:, 0]), 0)
            out = sum(max(0, low - a) ** 2 + max(0, a - high) ** 2 for a, (low, high) in zip(v, limits))
            return (((pad - target) * free) ** 2).sum() + (inside ** 2).sum() * 6 + (front ** 2).sum() * 20 + out * 0.05 + ((v - start) ** 2).sum() * 0.0002
        tries = []
        for shift in (0, -25, 25, 45):
            # Няколко начала: иначе пръстът може да остане от грешната страна на телефона.
            best, step = np.clip(start + np.array((shift, -shift / 2, 0, 0, 0)), *np.array(limits, float).T), 9.0
            score = cost(best)
            for _ in range(260):
                trial = best + rng.normal(0, step, 5)
                value = cost(trial)
                if value < score:
                    best, score = trial, value
                step = max(0.6, step * 0.985)
            tries.append((score, tuple(best)))
        score, best = min(tries)
        best = np.array(best)
        pose[name] = tuple(best)
        q = to_phone(posed(points[subset], W[subset], rotations({name: best})))
        print("PHONE", name, best.round(), "cost", round(score, 3), "deepest", box_distance(q).min().round(2), "front", q[:, 2].max().round(2))
    for name, spread in zip(four, (-3, 0, 3, 6)):
        fit(name, (30, 25, 15, spread, 0), np.array((-3.05, 0, 0.45)), np.array((1, 0, 1)), ((-15, 95), (0, 85), (0, 60), (spread - 7, spread + 7), (-10, 10)), 2.7)
    fit("thumb", (0, 10, 10, 0, 0), THUMB_PAD, np.ones(3), ((-45, 50), (-8, 20), (-5, 26), (-45, 45), (-45, 45)), 2.7)
    return pose, *held_place(pose, axes, root, spot, ELBOW_WAY)


HANDLE = 1.7                                    # радиусът на всички дръжки в играта, см
OPEN = {"index": (-16, -4, 2, -5, 0), "middle": (-12, 0, 2, -1, 0), "ring": (-14, 0, 0, 3, 0), "pinky": (-16, 0, 2, 8, 0), "thumb": (-14, -4, 4, -16, 0)}


def capsule(points, a, b, radius):
    """Разстояние до пръст, представен като заоблена пръчка."""
    way = b - a
    t = np.clip(((points - a) @ way) / (way @ way), 0, 1)
    return np.linalg.norm(points - a - t[:, None] * way, axis=1) - radius


def search(cost, start, limits, seeds=((0, 0, 0, 0, 0),), steps=260, seed=5):
    rng = np.random.default_rng(seed)
    low, high = np.array(limits, float).T
    tries = []
    for shift in seeds:
        best, step = np.clip(np.array(start, float) + shift, low, high), 9.0
        score = cost(best)
        for _ in range(steps):
            trial = np.clip(best + rng.normal(0, step, 5), low, high)
            value = cost(trial)
            if value < score:
                best, score = trial, value
            step = max(0.5, step * 0.985)
        tries.append((score, tuple(best)))
    return min(tries)


def bar_pose(points, W):
    """Ръката стиска дръжка с радиус HANDLE, легнала напречно в дланта. Връща позата и средата на дръжката."""
    names = list(BONES)
    four = ("index", "middle", "ring", "pinky")
    root = np.mean([CHAINS[f][0] for f in four], 0)
    y = root[1] - 0.1
    hand = W[:, names.index("hand")] + W[:, [names.index(f"{f}_0") for f in four]].sum(1)
    palm = (hand > 0.85) & (np.abs(points[:, 1] - y + 1.2) < 1.6) & (points[:, 0] > root[0])
    # Кожата по дланта поддава с 2-3 милиметра.
    x = np.percentile(points[palm, 0], 96) + HANDLE - 0.25
    bar = lambda p: np.hypot(p[:, 0] - x, p[:, 1] - y) - HANDLE
    pose = {}
    for name in four:
        spread = {"index": 1, "middle": 0, "ring": -2, "pinky": -4}[name]
        own = np.nonzero(W[:, [names.index(f"{name}_{k}") for k in range(3)]].sum(1) > 0.5)[0]
        pieces = [np.nonzero(W[own, names.index(f"{name}_{k}")] > 0.6)[0] for k in range(3)]

        def cost(v):
            gap = bar(posed(points[own], W[own], rotations({name: v})))
            # Всяка фаланга опира в дръжката, но не влиза в нея повече от милиметър-два: толкова поддава ръкавицата.
            touch = sum(share * max(0.0, np.sort(gap[q])[:6].mean() + 0.06) ** 2 for q, share in zip(pieces, (1, 3, 5)))
            return touch + (np.minimum(gap + 0.12, 0) ** 2).sum() * 0.6 + ((np.array(v)[3:] - (spread, 0)) ** 2).sum() * 0.002
        score, best = search(cost, (45, 60, 35, spread, 0), ((5, 90), (15, 92), (8, 62), (spread - 5, spread + 5), (-6, 6)), ((0, 0, 0, 0, 0), (-25, 15, 0, 0, 0), (25, -10, 0, 0, 0)))
        pose[name] = best
        gap = bar(posed(points[own], W[own], rotations({name: best})))
        print("GRIP", name, np.round(best), "cost", round(score, 3), "deepest", gap.min().round(2), "tip gap", gap[pieces[2]].min().round(2))
    # Палецът минава отгоре върху показалеца и средния пръст, както при истински юмрук около пръчка.
    D = moves(rotations(pose))
    joint = lambda bone, p: (D[bone] @ np.r_[p, 1])[:3]
    bones = [(joint(f"{f}_{k}", CHAINS[f][k]), joint(f"{f}_{k}", CHAINS[f][k + 1])) for f in ("index", "middle") for k in range(3)]
    own = np.nonzero(W[:, [names.index(f"thumb_{k}") for k in range(3)]].sum(1) > 0.4)[0]
    far = own[W[own, names.index("thumb_2")] > 0.6]
    a, b = bones[1]
    target = (a + b) / 2 + np.array((0.9, -0.35, 0.3))

    def cost(v):
        q = posed(points[own], W[own], rotations({"thumb": v}))
        tip = posed(points[far], W[far], rotations({"thumb": v}))
        near = np.sort(np.linalg.norm(tip - target, axis=1))[:12].mean()
        inside = np.minimum(bar(q) + 0.1, 0)
        clash = sum((np.minimum(capsule(q, s, e, 0.88), 0) ** 2).sum() for s, e in bones)
        return near ** 2 + (inside ** 2).sum() * 4 + clash * 3
    score, best = search(cost, (20, 20, 20, 0, 0), ((-30, 65), (0, 60), (0, 65), (-45, 50), (-50, 50)), ((0, 0, 0, 0, 0), (0, 0, 0, 30, 0), (20, 0, 0, -25, 20), (0, 20, 0, 20, -30)))
    pose["thumb"] = best
    q = posed(points[own], W[own], rotations({"thumb": best}))
    print("GRIP thumb", np.round(best), "cost", round(score, 2), "bar", bar(q).min().round(2), "fingers", min(capsule(q, s, e, 0.88).min() for s, e in bones).round(2))
    return pose, (x, y, 0.35)


def point_pose(points, W, grip):
    """Протегнат показалец. Другите пръсти са свити, палецът е върху средния."""
    pose = {**grip, "index": (-8, -10, -8, 0, 0), "thumb": (24, 6, 10, 0, 26)}
    for name in ("middle", "ring", "pinky"):
        pose[name] = tuple(np.array(grip[name]) + (8, 6, 6, 0, 0))
    own = W[:, list(BONES).index("index_2")] > 0.6
    q = posed(points[own], W[own], rotations(pose))
    way = q[:, 1] * 0.92 + q[:, 0] * 0.39
    return pose, q[np.argsort(way)[-14:]].mean(0)


def held_place(pose, axes, root, spot, elbow_way):
    """Китката се извива към лакътя. Връща къде е моделът спрямо предмета: a, b, c стават (c, -a, b) на Unreal."""
    way = np.linalg.solve(axes.T, elbow_way / np.linalg.norm(elbow_way))
    Q = np.array(Vector(way).rotation_difference(Vector((0, -1, 0))).to_matrix())
    print("wrist bend", round(math.degrees(Vector(way).angle(Vector((0, -1, 0))))))
    pose["hand"] = Q
    unreal = np.array(((0, 0, 1.0), (-1.0, 0, 0), (0, 1.0, 0)))
    w = np.array(WRIST)
    return unreal @ axes.T @ Q.T, unreal @ (axes.T @ (w - Q.T @ w - root) + spot)


SHEET_LOW = -3.0                                # долният ръб на листа под нулата му (tower_layout: SHEET_GRIP - SHEET / 2)


def sheet_pose(points, W):
    """Тънкият лист е между палеца отпред и пръстите отзад, за долния ръб. Пръстите остават под линиите на плана: тъмната ръкавица ги скрива."""
    names = list(BONES)
    lean = math.radians(24)
    s, c = math.sin(lean), math.cos(lean)
    fingers, thumb_side = np.array((-s, c, 0.0)), np.array((c, s, 0.0))
    axes = np.stack([(0.0, 0.0, 1.0), fingers, -thumb_side])
    root = np.mean([CHAINS[f][0] for f in ("index", "middle", "ring", "pinky")], 0)
    spot = np.array((1.2, SHEET_LOW - 2.7, -2.0))
    to_sheet = lambda p: (p - root) @ axes + spot
    pose = {}

    def fit(name, target, side, start, limits):
        own = np.nonzero(W[:, [names.index(f"{name}_{k}") for k in range(3)]].sum(1) > 0.4)[0]
        joint, tip = CHAINS[name][2], CHAINS[name][3]
        pad = np.argsort(np.linalg.norm(points[own] - (joint * 0.30 + tip * 0.70) - np.array((0.75, -0.3, 0)), axis=1))[:10]

        def cost(v):
            q = to_sheet(posed(points[own], W[own], rotations({name: v})))
            over = np.clip(q[:, 1] - SHEET_LOW + 0.3, 0, 1)
            wrong = np.minimum(q[:, 2] * side, 0) * over      # от другата страна на листа
            return (((q[pad].mean(0) - target) * (0.5, 0.5, 2)) ** 2).sum() + (wrong ** 2).sum() * 6 + ((np.array(v) - start) ** 2).sum() * 0.0004
        score, best = search(cost, start, limits, ((0, 0, 0, 0, 0), (-15, 0, 0, 0, 0), (20, 0, 0, 0, 0)))
        pose[name] = best
        q = to_sheet(posed(points[own], W[own], rotations({name: best})))
        above = q[:, 1] > SHEET_LOW
        print("SHEET", name, np.round(best), "cost", round(score, 2), "pad", q[pad].mean(0).round(2), "through", (q[above, 2] * side).min().round(2) if above.any() else "-")
    reach = {"index": (0.3, 3.0), "middle": (-1.5, 3.2), "ring": (-3.3, 2.3), "pinky": (-4.9, 0.2)}
    for name, (a, b) in reach.items():
        fit(name, np.array((a, b, -0.08)), -1, np.array((-6, 0, 0, 0, 0)), ((-35, 40), (-18, 45), (-14, 35), (-14, 14), (-12, 12)))
    fit("thumb", np.array((0.6, -1.4, 0.08)), 1, np.array((10, 0, 0, 0, 0)), ((-35, 65), (-10, 35), (-12, 40), (-55, 55), (-55, 55)))
    # Ако връх на пръст все пак минава през листа, цялата ръка се отдръпва с толкова.
    fingers_only = W[:, [names.index(f"{f}_{k}") for f in reach for k in range(3)]].sum(1) > 0.4
    q = to_sheet(posed(points[fingers_only], W[fingers_only], rotations(pose)))
    back = max(0.0, q[q[:, 1] > SHEET_LOW, 2].max() + 0.05)
    print("SHEET moved back", round(back, 2))
    return pose, *held_place(pose, axes, root, spot - (0, 0, back), np.array((0.50, -0.78, 0.34)))


def write_poses(poses, places, spots):
    lines = ["#pragma once", "", "// Прави се от Tools/models/make_hands.py. Не се пипа на ръка.", "// Завъртане на всяка става спрямо покоя, в осите на модела. Редът на костите е в ArmBones.", "",
             "inline const TCHAR* const ArmBones[] = { " + ", ".join(f'TEXT("{n}")' for n in BONES) + " };", ""]
    for name, (note, spot) in spots.items():
        lines += [f"/** {note} */", f"inline const FVector {name}({', '.join(f'{v:.4f}' for v in spot)});"]
    lines.append("")
    for name, pose in poses.items():
        R = rotations(pose)
        lines += [f"inline const FQuat Hand{name}[] = {{"] + ["\tFQuat(" + ", ".join(f"{v:.5f}" for v in quat(R[n])) + ")," for n in BONES] + ["};", ""]
    for name, (M, offset) in places.items():
        # Дясната ръка е лявата, обърната по Y. Останалото е чисто завъртане.
        turn = M @ np.diag((1.0, -1.0, 1.0))
        assert abs(np.linalg.det(turn) - 1) < 1e-3
        lines += [f"/** Къде е ръката спрямо предмета: завъртане, място и огледало по Y. */",
                  f"inline const FTransform Hand{name}Place(FQuat({', '.join(f'{v:.5f}' for v in quat(turn))}), FVector({', '.join(f'{v:.4f}' for v in offset)}), FVector(1.0, -1.0, 1.0));", ""]
    (HERE.parents[1] / "Source" / "Nerey" / "Player" / "HandPoses.inl").write_text("\n".join(lines), encoding="utf-8")


# ------------------------------------------------------------------ Сглобяване

def section(angle):
    x, z = L.axis_at(0.0)
    q = round_arm(angle, 0.0)
    return math.hypot(q.x - x, q.z - z)


def export(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(ASSETS / "Models" / f"{obj.name}.fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE",
                             use_tspace=False, colors_type="LINEAR", add_leaf_bones=False, bake_anim=False, path_mode="STRIP")
    print("MODEL", obj.name, [round(d * 100, 1) for d in obj.dimensions], len(obj.data.polygons), [m.name for m in obj.data.materials])


def export_rig(rig, arm):
    # В FBX всичко е в сантиметри: така костите нямат скрит мащаб 100.
    bpy.context.scene.unit_settings.scale_length = 0.01
    big = Matrix.Scale(100, 4)
    for o in (rig, arm):
        o.data.transform(big)
    bpy.ops.object.select_all(action="DESELECT")
    rig.select_set(True)
    arm.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.export_scene.fbx(filepath=str(ASSETS / "Models" / "SK_Arm.fbx"), use_selection=True, object_types={"MESH", "ARMATURE"}, mesh_smooth_type="FACE", use_tspace=False,
                             colors_type="LINEAR", add_leaf_bones=False, bake_anim=False, path_mode="STRIP", apply_unit_scale=True)
    print("MODEL SK_Arm", len(arm.data.vertices), "points", len(arm.data.loop_triangles) or len(arm.data.polygons), "faces", [m.name for m in arm.data.materials])


def main():
    glove, points, part = load_glove()
    rig = make_rig()
    W = weigh_glove(glove, rig, part)
    poses = {"Watch": WATCH}
    poses["Phone"], *phone = phone_pose(points, W)
    poses["Open"] = OPEN
    poses["Grip"], center = bar_pose(points, W)
    poses["Point"], tip = point_pose(points, W, poses["Grip"])
    poses["Sheet"], *sheet = sheet_pose(points, W)
    write_poses(poses, {"Phone": phone, "Sheet": sheet}, {
        "ArmWrist": ("Китката, лакътят и рамото в покой, в осите на модела.", WRIST), "ArmElbow": ("Лакътят.", ELBOW_AT), "ArmShoulder": ("Краят на ръкава.", SHOULDER),
        "HandGripCenter": ("Средата на стиснатата дръжка. Оста ѝ е Z.", center), "HandPointTip": ("Върхът на протегнатия показалец.", tip)})
    refine(glove, 1 if "--rough" in ARGS else 2)
    mesh = glove.data
    mesh.materials.clear()
    mesh.materials.append(bpy.data.materials.new("Tactical"))
    mesh.polygons.foreach_set("material_index", np.zeros(len(mesh.polygons), np.int32))
    for name in [a.name for a in mesh.color_attributes]:
        mesh.color_attributes.remove(mesh.color_attributes[name])
    mesh.color_attributes.new("Wear", "BYTE_COLOR", "CORNER").data.foreach_set("color", np.tile([0, 0, 0, 1], len(mesh.loops)).astype(np.float32))
    mesh.shade_smooth()
    skin, cloth = wrist_skin().build(), sleeve().build()
    bind(skin, lambda y: {"lower": 1.0})
    bind(cloth, elbow_weights)
    bpy.ops.object.select_all(action="DESELECT")
    for o in (skin, cloth, glove):
        o.select_set(True)
    bpy.context.view_layer.objects.active = glove
    bpy.ops.object.join()
    glove.name = glove.data.name = "SK_Arm"
    clock = watch((L.CENTER_X, 0.0), section).build()
    clock.name = clock.data.name = "SM_Watch_Wide"
    if "--preview" in ARGS:
        preview(Path(ARGS[ARGS.index("--preview") + 1]), glove, clock, poses, {"Phone": phone, "Sheet": sheet}, center)
        return
    export(clock)
    glove.parent = rig
    glove.modifiers.new("Armature", "ARMATURE").object = rig
    export_rig(rig, glove)


def preview(folder, arm, clock, poses, held, center):
    """Снимки само за проверка, с приблизително същите материали като в играта."""
    flat = {"SleeveThread": (0.05, 0.06, 0.08), "WatchBody": (0.012, 0.012, 0.013), "WatchCase": (0.02, 0.02, 0.022), "ButtonPlastic": (0.012, 0.015, 0.025), "Webbing": (0.02, 0.022, 0.024), "WatchBolt": (0.2, 0.2, 0.2), "Cabin": (0.1, 0.1, 0.1), "Watch_glass": (0.005, 0.005, 0.005), "Phone": (0.03, 0.05, 0.04)}
    phone = Model("Phone")
    phone.plate(rounded(5.86, 12.0, 0.6), 2.1, "Phone", Frame((-1.1, 0, 0), (0, -1, 0), (0, 0, 1), (1, 0, 0)), bevel=0.3)
    phone = phone.build()
    for material in bpy.data.materials:
        material.use_nodes = True
        nodes, links = material.node_tree.nodes, material.node_tree.links
        shader = next(n for n in nodes if n.type == "BSDF_PRINCIPLED")

        def picture(name, space="Non-Color"):
            node = nodes.new("ShaderNodeTexImage")
            node.image = bpy.data.images.load(str(ASSETS / "Textures" / f"{name}.png"))
            node.image.colorspace_settings.name = space
            return node.outputs[0]
        if material.name in ("Tactical", "Wrist"):
            stem = "T_Glove" if material.name == "Tactical" else "T_Wrist"
            links.new(picture(f"{stem}_diffuse", "sRGB"), shader.inputs["Base Color"])
            split = nodes.new("ShaderNodeSeparateColor")
            links.new(picture(f"{stem}_arm"), split.inputs[0])
            links.new(split.outputs[1], shader.inputs["Roughness"])
            curve = nodes.new("ShaderNodeRGBCurve")
            curve.mapping.curves[1].points[0].location, curve.mapping.curves[1].points[1].location = (0, 1), (1, 0)
            links.new(picture(f"{stem}_nor_dx"), curve.inputs["Color"])
            bump = nodes.new("ShaderNodeNormalMap")
            links.new(curve.outputs[0], bump.inputs["Color"])
            links.new(bump.outputs[0], shader.inputs["Normal"])
        elif material.name == "Camo":
            scale = nodes.new("ShaderNodeVectorMath")
            scale.operation = "SCALE"
            scale.inputs["Scale"].default_value = 1 / 0.307
            links.new(nodes.new("ShaderNodeUVMap").outputs[0], scale.inputs[0])
            print_ = nodes.new("ShaderNodeTexImage")
            print_.image = bpy.data.images.load(str(ASSETS / "Textures" / "T_CamoFine.png"))
            links.new(scale.outputs[0], print_.inputs[0])
            links.new(print_.outputs[0], shader.inputs["Base Color"])
            shader.inputs["Roughness"].default_value = 0.9
        else:
            shader.inputs["Base Color"].default_value = (*flat.get(material.name, (0.5, 0, 0.5)), 1)
            shader.inputs["Metallic"].default_value = 1.0 if material.name == "WatchBolt" else 0.0
            shader.inputs["Roughness"].default_value = 0.45
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    devices = bpy.context.preferences.addons["cycles"].preferences
    try:
        devices.compute_device_type = "OPTIX"
        devices.get_devices()
        for d in devices.devices:
            d.use = d.type == "OPTIX"
        scene.cycles.device = "GPU"
    except TypeError:
        pass
    scene.cycles.samples, scene.cycles.use_denoising = 48, True
    scene.render.resolution_x, scene.render.resolution_y = 1440, 810
    scene.world = bpy.data.worlds.new("World")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes[0].inputs[0].default_value = (0.10, 0.10, 0.11, 1)
    rest = take(arm.data)
    names = [g.name for g in arm.vertex_groups]
    W = np.zeros((len(rest), len(BONES)))
    order = [list(BONES).index(n) for n in names]
    for v in arm.data.vertices:
        for g in v.groups:
            W[v.index, order[g.group]] = g.weight
    W /= np.maximum(W.sum(1, keepdims=True), 1e-6)
    print("unweighted", int((W.sum(1) < 0.5).sum()))
    camera = scene.camera = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    scene.collection.objects.link(camera)
    camera.data.clip_start = 0.01
    lamps = []
    for place, power in (((-45, -25, 50), 9), ((-25, 45, 5), 3), ((40, 10, 40), 4)):
        lamp = bpy.data.objects.new("lamp", bpy.data.lights.new("lamp", "AREA"))
        scene.collection.objects.link(lamp)
        lamp.data.energy, lamp.data.size, lamp.location = power, 0.25, flip(place)
        lamp.rotation_euler = (flip((4, 8, 0)) - lamp.location).to_track_quat("-Z", "Y").to_euler()
        lamps.append(lamp)

    def shoot(name, eye, look, lens=30):
        camera.location = flip(eye)
        camera.rotation_euler = (flip(look) - camera.location).to_track_quat("-Z", "Y").to_euler()
        camera.data.lens = lens
        scene.render.filepath = str(folder / f"{name}.png")
        bpy.ops.render.render(write_still=True)
    phone.hide_render = True
    # Нормалите от модела вече не важат за сгънатата ръка: смятат се наново.
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.ops.mesh.customdata_custom_splitnormals_clear()
    wanted = ARGS[ARGS.index("--shots") + 1].split(",") if "--shots" in ARGS else ["watch", "phone", "grip", "sheet"]
    stick, page = Model("Stick"), Model("Page")
    stick.tube([(center[0], center[1], center[2] - 6.8), (center[0], center[1], center[2] + 6.8)], HANDLE, "WatchBolt", sides=32)
    page.box((0, 0, 8), (0.05, 22, 22), "WatchBolt", bevel=0.01)
    stick, page = stick.build(), page.build()
    stick.hide_render = page.hide_render = True
    if "watch" in wanted:
        put(arm.data, posed(rest, W, rotations(poses["Watch"])))
        shoot("watch", (-33, 1.5, 3), (3, 1.5, 0))
        shoot("watch_hand", (-17, 20, 9), (4, 13, 0), 32)
        shoot("watch_cuff", (-15, -11, 6), (3, -7, 0), 32)
        shoot("watch_palm", (34, 8, -8), (4, 6, 0), 32)
    if "arm" in wanted:
        put(arm.data, posed(rest, W, rotations(poses["Grip"])))
        shoot("arm_top", (-62, -8, 24), (2, -14, 0), 34)
        shoot("arm_side", (-30, -30, 60), (2, -16, 0), 34)
    if "grip" in wanted:
        put(arm.data, posed(rest, W, rotations(poses["Open"])))
        shoot("open", (-22, 24, -14), (5, 15, 0), 32)
        put(arm.data, posed(rest, W, rotations(poses["Grip"])))
        stick.hide_render = False
        shoot("grip_back", (-24, 26, 6), (5, 15, 0), 34)
        shoot("grip_front", (16, 42, 6), (6, 15, 0), 34)
        shoot("grip_thumb", (22, 24, -24), (6, 15, 0), 34)
        shoot("grip_palm", (36, 8, 4), (6, 14, 0), 34)
        stick.hide_render = True
        put(arm.data, posed(rest, W, rotations(poses["Point"])))
        shoot("point", (-20, 24, -20), (5, 16, 0), 32)
    clock.hide_render = True
    for lamp, place in zip(lamps, ((45, -25, 40), (30, 40, 10), (-40, 0, 40))):
        lamp.location = flip(place)
        lamp.rotation_euler = (flip((0, 0, 0)) - lamp.location).to_track_quat("-Z", "Y").to_euler()
    turned = False
    for name, thing in (("Phone", phone), ("Sheet", page)):
        if name.lower() not in wanted:
            continue
        M, offset = held[name]
        put(arm.data, posed(rest, W, rotations(poses[name])) @ M.T + offset)
        if not turned:
            arm.data.flip_normals()
            turned = True
        thing.hide_render = False
        stem = name.lower()
        shoot(f"{stem}_front", (34, 0, 2), (0, -2, -3), 40)
        shoot(f"{stem}_side", (12, 26, 4), (0, 0, -1), 40)
        shoot(f"{stem}_back", (-28, -10, 6), (0, 0, -1), 40)
        thing.hide_render = True


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if "--prepare" in ARGS:
        prepare()
    elif "--sleeve" in ARGS:
        simulate_sleeve()
    else:
        main()
