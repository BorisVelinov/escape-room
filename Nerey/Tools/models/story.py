"""Нещата от историята: дихателният апарат на Виктор, помощник-капитанът в ракетния отсек, фуражката му и люкът за тавана и пода.

Помощник-капитанът е показан дискретно, без кръв и рани: седи до стената, а фуражката е върху лицето му (от 27.12.2026, преди това беше завит с одеяло).
Тялото е от Human Base Meshes на Blender Studio (CC0), същият пакет като ръката. Дрехите и позата се правят тук.
"""
import math
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector, noise

from passage_layout import spot
from room import handwheel
from shapes import FLOOR, WORLD, Frame, Model, rounded

BUNDLE = Path(__file__).resolve().parents[2] / "SourceAssets" / "Downloads" / "hand" / "human-base-meshes-bundle-v1.4.1" / "human_base_meshes_bundle.blend"
BODY = "GEO-body_male_realistic"

# Кости на лявата страна в метри (дясната е огледална): (начало, край, родител)
BONES = {
    "hips": ((0, 0.01, 0.90), (0, 0.01, 1.05), None), "chest": ((0, 0.01, 1.05), (0, 0.03, 1.38), "hips"),
    "neck": ((0, 0.03, 1.38), (0, 0.01, 1.49), "chest"), "head": ((0, 0.01, 1.49), (0, -0.01, 1.69), "neck"),
    "arm": ((0.17, 0.03, 1.35), (0.28, 0.04, 1.11), "chest"), "forearm": ((0.28, 0.04, 1.11), (0.37, -0.02, 0.88), "arm"),
    "hand": ((0.37, -0.02, 0.88), (0.42, -0.06, 0.73), "forearm"),
    "thigh": ((0.09, 0.01, 0.88), (0.13, 0.0, 0.47), "hips"), "shin": ((0.13, 0.0, 0.47), (0.16, 0.03, 0.08), "thigh"),
    "foot": ((0.16, 0.03, 0.08), (0.18, -0.12, 0.02), "shin"),
}
# Колко се сгъва всяка става около оста X на модела, в градуси: (лява, дясна). Плюс навежда тялото напред, минус вдига ръцете и краката напред.
POSE = {"hips": -13, "chest": 11, "neck": -5, "head": -17, "arm": (4, -2), "forearm": (-50, -44), "hand": (-6, -12), "thigh": (-68, -142), "shin": (0, 131), "foot": (6, 24)}
# Прибиране към тялото, в градуси.
GATHER = {"arm": (4, 8), "forearm": (30, 24), "thigh": (-5, -3)}
# Фуражката върху лицето: средата ѝ спрямо средата на главата в метри (напред, нагоре) и наклонът ѝ в градуси.
CAP = (0.043, 0.030, 63)


STORY = ("SM_First_Officer", "SM_Officer_Cap", "SM_Breather", "SM_Hatch")


def smoothstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def posed_body():
    with bpy.data.libraries.load(str(BUNDLE)) as (_, wanted):
        wanted.objects = [BODY]
    body = wanted.objects[0]
    bpy.context.collection.objects.link(body)
    body.parent = None
    body.matrix_world = Matrix.Identity(4)
    for modifier in list(body.modifiers):
        body.modifiers.remove(modifier)
    armature = bpy.data.objects.new("BodyRig", bpy.data.armatures.new("BodyRig"))
    bpy.context.collection.objects.link(armature)
    bpy.context.view_layer.objects.active = armature
    bpy.ops.object.mode_set(mode="EDIT")
    made = {}
    for name, (head, tail, parent) in BONES.items():
        for side in ((1, ".L"), (-1, ".R")) if head[0] else ((1, ""),):
            bone = armature.data.edit_bones.new(name + side[1])
            bone.head = (head[0] * side[0], *head[1:])
            bone.tail = (tail[0] * side[0], *tail[1:])
            if parent:
                bone.parent = made.get(parent + side[1]) or made[parent]
            made[bone.name] = bone
    names = list(made)
    bpy.ops.object.mode_set(mode="OBJECT")
    bpy.ops.object.select_all(action="DESELECT")
    body.select_set(True)
    armature.select_set(True)
    bpy.ops.object.parent_set(type="ARMATURE_AUTO")

    # Частите се делят по мястото им в изправена поза, преди да се сгънат.
    rest = np.array([v.co[:] for v in body.data.vertices])
    lookup = {g.index: g.name for g in body.vertex_groups}
    weight = {n: np.zeros(len(rest)) for n in names}
    for v in body.data.vertices:
        for g in v.groups:
            weight[lookup[g.group]][v.index] = g.weight

    # Завъртане около оста X през началото на всяка кост, от корена навън.
    total = {}
    result = np.zeros_like(rest)
    whole = np.zeros(len(rest))
    homogeneous = np.c_[rest, np.ones(len(rest))]
    for bone in armature.data.bones:
        base, _, side = bone.name.partition(".")
        angle = POSE.get(base, 0)
        if isinstance(angle, tuple):
            angle = angle[side == "R"]
        head = bone.head_local
        close = math.radians(GATHER.get(base, (0, 0))[side == "R"] * (-1 if side == "R" else 1))
        turn = Matrix.Translation(head) @ Matrix.Rotation(math.radians(angle), 4, "X") @ Matrix.Rotation(close, 4, "Y") @ Matrix.Translation(-head)
        total[bone.name] = (total[bone.parent.name] if bone.parent else Matrix.Identity(4)) @ turn
        result += (homogeneous @ np.array(total[bone.name]).T)[:, :3] * weight[bone.name][:, None]
        whole += weight[bone.name]
    result /= np.maximum(whole, 1e-6)[:, None]
    bpy.data.objects.remove(armature)
    return body, rest, result


def dress(mesh):
    """UV в метри и цвят по върховете без износване, както ги иска M_Surface."""
    for layer in list(mesh.uv_layers):
        mesh.uv_layers.remove(layer)
    uv = mesh.uv_layers.new(name="UV")
    for polygon in mesh.polygons:
        axis = max(range(3), key=lambda k: abs(polygon.normal[k]))
        a, b = [k for k in range(3) if k != axis]
        for loop in polygon.loop_indices:
            co = mesh.vertices[mesh.loops[loop].vertex_index].co
            uv.data[loop].uv = (co[a], co[b])
    for name in [a.name for a in mesh.color_attributes]:
        mesh.color_attributes.remove(mesh.color_attributes[name])
    color = mesh.color_attributes.new("Wear", "BYTE_COLOR", "CORNER")
    for item in color.data:
        item.color_srgb = (0, 0, 0, 1)
    mesh.update()


def first_officer():
    """Помощник-капитанът. Нулата е на пода до стената зад гърба му, а той гледа към +Y. Връща и къде е лицето му."""
    body, rest, points = posed_body()
    mesh = body.data
    x, y, z = np.abs(rest[:, 0]), rest[:, 1], rest[:, 2]
    arm = (x > 0.2) & (z > 0.7) & (z < 1.4)
    hand = arm & (z < 0.885)
    boots = z < 0.30
    trousers = (z >= 0.30) & (z < 0.96) & ~arm
    head = z > 1.455
    hair = (z > 1.55) & (y > -0.055) | (z > 1.63)
    coat = ~(hand | boots | trousers | head)
    # Дрехите стоят малко над тялото и правят гънки: повече при ставите.
    mesh.vertices.foreach_set("co", points.ravel())
    mesh.update()
    normals = np.array([v.normal[:] for v in mesh.vertices])
    loose = np.where(coat, 0.020, np.where(trousers, 0.022, np.where(boots, 0.012, np.where(hair, 0.007, 0.0))))
    folds = np.zeros(len(rest))
    for i, p in enumerate(rest):
        if coat[i] or trousers[i]:
            joint = max(math.exp(-((p[2] - c) / 0.09) ** 2) for c in (0.47, 0.90, 1.11))
            folds[i] = noise.noise(Vector((p[0] * 7, p[1] * 7, p[2] * 24))) * 0.010 * (0.4 + joint)
    # Дългата куртка пада върху панталона, крачолите върху ботушите.
    loose += np.where(coat & ~arm, 0.012 * (1 - smoothstep(0.96, 1.06, z)), 0) + np.where(trousers, 0.012 * (1 - smoothstep(0.30, 0.38, z)), 0)
    points = points + normals * (loose + folds)[:, None]
    mesh.vertices.foreach_set("co", points.ravel())
    # Пръстите на краката се губят в ботуша: стъпалото се свива, а върху него идва гладка обвивка.
    shells = []
    for side in (-1, 1):
        foot = np.nonzero((z < 0.115) & (rest[:, 0] * side > 0))[0]
        shell = bmesh.new()
        for i in foot:
            shell.verts.new(points[i])
        hull = bmesh.ops.convex_hull(shell, input=shell.verts)
        bmesh.ops.delete(shell, geom=[g for g in {*hull["geom_interior"], *hull["geom_unused"]} if isinstance(g, bmesh.types.BMVert)], context="VERTS")
        bmesh.ops.remove_doubles(shell, verts=shell.verts, dist=0.012)
        bmesh.ops.triangulate(shell, faces=shell.faces)
        bmesh.ops.subdivide_edges(shell, edges=shell.edges, cuts=3, use_grid_fill=True)
        for _ in range(9):
            bmesh.ops.smooth_vert(shell, verts=shell.verts, factor=0.5, use_axis_x=True, use_axis_y=True, use_axis_z=True)
        shell.normal_update()
        for v in shell.verts:
            v.co += v.normal * 0.013
        made = bpy.data.meshes.new("Boot")
        shell.to_mesh(made)
        shell.free()
        shells.append(bpy.data.objects.new("Boot", made))
        bpy.context.collection.objects.link(shells[-1])
        points[foot] += (points[foot].mean(0) - points[foot]) * 0.3
    mesh.vertices.foreach_set("co", points.ravel())
    mesh.update()

    kinds = ("OfficerCloth", "OfficerTrousers", "Boot", "BodySkin", "Hair")
    mesh.materials.clear()
    for name in kinds:
        mesh.materials.append(bpy.data.materials.get(name) or bpy.data.materials.new(name))
    kind = np.where(coat, 0, np.where(trousers, 1, np.where(boots, 2, np.where(hair, 4, 3))))
    for polygon in mesh.polygons:
        polygon.material_index = int(np.bincount(kind[list(polygon.vertices)]).argmax())
        polygon.use_smooth = True
    smooth = body.modifiers.new("smooth", "SUBSURF")
    smooth.levels = 1
    bpy.context.view_layer.objects.active = body
    bpy.ops.object.modifier_apply(modifier=smooth.name)
    mesh = body.data

    # Обвивките на ботушите стават част от тялото.
    for shell in shells:
        shell.data.materials.append(mesh.materials[2])
        for polygon in shell.data.polygons:
            polygon.use_smooth = True
    bpy.ops.object.select_all(action="DESELECT")
    for one in (*shells, body):
        one.select_set(True)
    bpy.context.view_layer.objects.active = body
    bpy.ops.object.join()
    mesh = body.data
    # Тежестта: седнал е, долната страна е сплескана от пода, а гърбът от стената.
    points = np.array([v.co[:] for v in mesh.vertices])
    low = points[:, 2].min()
    points[:, 2] = np.maximum(points[:, 2] - low - 0.035, 0.0) + 0.002 * (points[:, 2] - low)
    wall = np.sort(points[:, 1])[-len(points) // 200]
    points[:, 1] = np.minimum(points[:, 1] - wall, 0.0) - 0.002
    mesh.vertices.foreach_set("co", points.ravel())
    dress(mesh)
    body.name = mesh.name = "SM_First_Officer"
    skin = np.array(sorted({v for p in mesh.polygons if p.material_index in (3, 4) for v in p.vertices}))
    spots = np.array([v.co[:] for v in mesh.vertices])[skin]
    face = spots[spots[:, 2] > 0.55].mean(0)
    palm = spots[(spots[:, 2] < 0.55) & (spots[:, 0] > 0)].mean(0)
    # В осите на Unreal, в сантиметри: по тях build_prototype.py слага ключа с етикета.
    for what, c in (("head", face), ("left palm", palm)):
        print(f"OFFICER {what}: {c[0] * 100:.1f}, {-c[1] * 100:.1f}, {c[2] * 100:.1f}")
    return body, face


def officer_cap(face):
    """Фуражката е в осите на помощник-капитана: слага се на същото място като него."""
    m = Model("SM_Officer_Cap")
    m.lathe([(0, 0.4), (9.0, 0.4), (9.4, 0), (9.6, 0.2), (9.6, 4.2)], "OfficerCloth", WORLD, 40, 0, smooth=60)
    m.lathe([(9.65, 0.6), (9.85, 0.8), (9.85, 3.8), (9.65, 4.0)], "Rubber", WORLD, 40, 0)
    m.lathe([(9.6, 4.2), (12.6, 7.4), (12.9, 8.2), (12.2, 8.8), (6, 9.4), (0, 9.5)], "OfficerCloth", WORLD, 40, 0, smooth=60)
    visor = Frame((8.2, 0, 1.0), (0, 1, 0), (0.94, 0, -0.34), (0.34, 0, 0.94))
    m.plate(rounded(17, 11, 5.4, (0, 1.5)), 0.5, "Bakelite", visor, bevel=0.2, wear=0)
    cap = m.build()
    # Дъното гледа към лицето, козирката е надолу, към гърдите.
    ahead, up, lean = CAP
    cap.data.transform(Matrix.Translation(Vector(face) + Vector((0, -ahead, up))) @ Matrix.Rotation(math.radians(lean), 4, "X") @ Matrix.Rotation(math.radians(-90), 4, "Z"))
    return cap


def breather():
    """Дихателният апарат: бутилка на гръбна рамка, колани, манометър и шланг към маската. Лежи на пода, нулата е средата му."""
    m = Model("SM_Breather")
    bottle = Frame((0, 0, 8.6), (0, 1, 0), (0, 0, 1), (1, 0, 0))
    m.lathe([(0, -23), (4, -22.4), (6.6, -20), (7.4, -16), (7.4, 14), (6.4, 18), (3.2, 20.6), (2.2, 21), (2.2, 23), (0, 23)], "Breather", bottle, 36, 0.35, smooth=50)
    m.lathe([(7.45, -4), (7.75, -3.8), (7.75, -1.2), (7.45, -1)], "Rubber", bottle, 36, 0)
    m.lathe([(7.45, 9), (7.75, 9.2), (7.75, 11.8), (7.45, 12)], "Rubber", bottle, 36, 0)
    # Рамката под бутилката
    m.box((-1, 0, 0.9), (44, 21, 1.4), "Bakelite", bevel=0.5, wear=0)
    for x in (-3, 10):
        m.box((x, 0, 1.9), (4, 17, 1.6), "Bakelite", bevel=0.4, wear=0)
    # Вентил и манометър
    m.box((25, 0, 8.6), (5, 3.6, 3.6), "Brass", bevel=0.4)
    handwheel(m, Frame((25, 0, 11), (1, 0, 0), (0, 1, 0), (0, 0, 1)), 2.6, "Rubber")
    m.lathe([(2.6, 0), (2.6, 1.4), (2.2, 1.6), (0, 1.6)], "Chrome", Frame((25, -4.6, 8.6), (1, 0, 0), (0, 0, 1), (0, -1, 0)), 24, 0.2)
    # Шлангът: гофриран, към маската
    path = [(27, 1, 8.4), (34, 5, 5), (36, 16, 2.4), (28, 27, 2.2), (16, 33, 2.4), (10, 38, 4)]
    m.tube(path, 1.5, "Rubber", bend=9, sides=16, wear=0)
    # Колани
    for side in (-1, 1):
        m.tube([(14, side * 8, 2), (8, side * 17, 0.9), (-6, side * 19, 0.7), (-20, side * 9, 1.8)], 0.7, "CableGrey", bend=8, sides=8, wear=0)
    m.box((-6, -19, 1.3), (3.4, 4.4, 1.2), "Steel", bevel=0.2, wear=0.3)
    # Етикетът с името
    m.box((-6, 0, 16.0), (15, 3.2, 0.4), "Steel", bevel=0.05, wear=0.2)
    m.picture(14.4, 2.3, spot("danev"), "Passage", Frame((-6, 0, 16.35), (1, 0, 0), (0, -1, 0), (0, 0, 1)))
    return m


def hatch(name="SM_Hatch", radius=48):
    """Кръгъл люк. Нулата е на плоскостта, капакът е към +Z. Стои и на пода, и обърнат на тавана."""
    m = Model(name)
    m.lathe([(radius, 0), (radius, 3), (radius - 6, 4), (radius - 6, 6), (radius / 2, 8), (0, 8.5)], "PaintDoor", FLOOR, 40, 0.7)
    handwheel(m, FLOOR.at(c=11), 15)
    for k in range(12):
        a = 2 * math.pi * k / 12
        m.bolt(FLOOR.at(math.cos(a) * (radius - 3), math.sin(a) * (radius - 3), 3.4), 1.1)
    return m


def build_story():
    officer, face = first_officer()
    return [officer, officer_cap(face), breather().build(), hatch().build()]
