"""Търси къде нещо влиза в друго: всяка врата, капак и чекмедже по целия си път, и всеки предмет на мястото му.

Нивото се чете от Saved/layout.json, което build_prototype.py записва при стъпка level. Сравняват се истинските триъгълници.
Пускане: blender -b --factory-startup -P Tools/check_layout.py
"""
import json
import math
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils.bvhtree import BVHTree

PROJECT = Path(__file__).resolve().parent.parent
STEPS = (0.0, 0.15, 0.3, 0.45, 0.6, 0.75, 0.9, 1.0)
meshes = {}


def load(name):
    """Точки в сантиметри в осите на Unreal и триъгълници."""
    if name in ("Cube", "Cylinder"):
        # Простите форми на Unreal: стига кутията им.
        points = np.array([(x, y, z) for x in (-50.0, 50.0) for y in (-50.0, 50.0) for z in (-50.0, 50.0)])
        meshes[name] = points, [[0, 1, 3], [0, 3, 2], [4, 6, 7], [4, 7, 5], [0, 4, 5], [0, 5, 1], [2, 3, 7], [2, 7, 6], [0, 2, 6], [0, 6, 4], [1, 5, 7], [1, 7, 3]]
    if name not in meshes:
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=str(PROJECT / "SourceAssets" / "Models" / f"{name}.fbx"))
        points, faces = [], []
        for o in [o for o in bpy.data.objects if o not in before]:
            if o.type == "MESH":
                o.data.calc_loop_triangles()
                base = len(points)
                points += [(p.x * 100, -p.y * 100, p.z * 100) for p in (o.matrix_world @ v.co for v in o.data.vertices)]
                faces += [[base + i for i in t.vertices] for t in o.data.loop_triangles]
            bpy.data.objects.remove(o)
        meshes[name] = np.array(points), faces
    return meshes[name]


def axes(pitch, yaw, roll):
    """Осите на Unreal за FRotator, по редове."""
    p, y, r = (math.radians(a) for a in (pitch, yaw, roll))
    sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
    return np.array([[cp * cy, cp * sy, sp], [sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp], [-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp]])


class Body:
    def __init__(self, label, name, location, rotation, inner=None, scale=1.0, before=0.0):
        points, faces = load(name)
        points = points * np.array(scale) + before
        if inner is not None:
            points = points @ inner[0] + inner[1]
        self.label = label
        self.points = points @ axes(*rotation) + np.array(location)
        self.low, self.high = self.points.min(0), self.points.max(0)
        self.faces, self._tree = faces, None

    @property
    def tree(self):
        if not self._tree:
            self._tree = BVHTree.FromPolygons(self.points.tolist(), self.faces)
        return self._tree

    def hits(self, other):
        if (self.low > other.high).any() or (other.low > self.high).any():
            return 0
        return len(self.tree.overlap(other.tree))


def leaf(d, share):
    angle = d["angle"] * share
    turn = axes(angle, 0, 0) if d["lid"] else axes(0, angle, 0)
    return Body(d["label"], d["mesh"], d["location"], d["rotation"], (turn, np.array(d["slide"]) * share), before=np.array(d["leaf"]))


def main():
    layout = json.loads((PROJECT / "Saved" / "layout.json").read_text(encoding="utf-8"))
    solid = [Body(s["label"], s["mesh"], s["location"], s["rotation"], scale=s["scale"]) for s in layout["static"]]
    doors = layout["doors"]
    items = [(Body(i["label"], i["mesh"], i["location"], i["rotation"]), i["parent"]) for i in layout["items"]]
    paths = {d["label"]: [leaf(d, s) for s in STEPS] for d in doors}
    problems, notes = [], []   # notes: уплътнения и закопчалки, които и затворени допират касата си
    for d in doors:
        path = paths[d["label"]]
        for other in solid:
            closed = path[0].hits(other)
            worst = max(((p.hits(other), s) for p, s in zip(path[1:], STEPS[1:])), key=lambda h: h[0])
            if worst[0] > closed + 2:
                problems.append(f"{d['label']} влиза в {other.label} при {worst[1]:.0%} отваряне ({worst[0]} места)")
            elif closed > 2 and d["label"] != "Safe_Door":
                notes.append(f"{d['label']} опира в {other.label} още затворена ({closed})")
        for other in doors:
            if other["label"] == d["label"] or other["label"] in d["close_first"]:
                continue
            against = [(paths[other["label"]][k], text) for k, text in ((0, "затворена"), (-1, "отворена"))]
            for body, text in against:
                worst = max(((p.hits(body), s) for p, s in zip(path[1:], STEPS[1:])), key=lambda h: h[0])
                if worst[0]:
                    problems.append(f"{d['label']} влиза в {other['label']} ({text}) при {worst[1]:.0%} ({worst[0]})")
        for item, parent in items:
            if parent != d["label"]:
                worst = max((p.hits(item), s) for p, s in zip(path, STEPS))
                if worst[0]:
                    problems.append(f"{d['label']} минава през {item.label} при {worst[1]:.0%} ({worst[0]})")
    for item, parent in items:
        for other in solid + [paths[d["label"]][0] for d in doors] + [i for i, _ in items if i is not item]:
            count = item.hits(other)
            if count:
                problems.append(f"{item.label} е забит в {other.label} ({count})")
    print(f"LAYOUT: {len(doors)} врати, {len(items)} предмета, {len(solid)} модела, {len(problems)} проблема, {len(notes)} бележки")
    for p in problems + notes:
        print("LAYOUT:", p)


sys.stdout.reconfigure(encoding="utf-8")
main()
