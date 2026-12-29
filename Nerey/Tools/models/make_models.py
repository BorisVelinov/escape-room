"""Прави всички модели и ги записва като FBX в SourceAssets/Models, а цялата сцена в SourceAssets/Models.blend.

Пускане: blender -b --factory-startup -P Tools/models/make_models.py
Само някои модели: добави -- --only "Cabin|Safe" (част от името).
"""
import re
import sys
from pathlib import Path

import bpy

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True

from access import build_access  # noqa: E402
from ballast import build_ballast  # noqa: E402
from bridge import build_bridge  # noqa: E402
from cabin import build_cabin  # noqa: E402
from missile import build_missile  # noqa: E402
from passage import build_passage  # noqa: E402
from props import build_props  # noqa: E402
from radio import build_radio  # noqa: E402
from reactor import build_reactor  # noqa: E402
from room import build_room  # noqa: E402
from steam import build_steam  # noqa: E402
from story import STORY, build_story  # noqa: E402
from tower import build_tower  # noqa: E402

OUT = HERE.parents[1] / "SourceAssets" / "Models"


def export(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(OUT / f"{obj.name}.fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE",
                             use_tspace=False, colors_type="LINEAR", add_leaf_bones=False, bake_anim=False, path_mode="STRIP")


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    OUT.mkdir(parents=True, exist_ok=True)
    only = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else ""
    objects = [m.build() for m in build_room()] + build_props() + [m.build() for m in build_cabin()] + [m.build() for m in build_steam()] + [m.build() for m in build_radio() + build_passage() + build_missile() + build_ballast() + build_bridge() + build_reactor() + build_access() + build_tower()]
    # Одеялото е симулация и отнема половин минута, затова се прави само когато трябва.
    if any(re.search(only, name) for name in STORY):
        objects += build_story()
    for obj in objects:
        if not re.search(only, obj.name):
            continue
        export(obj)
        size = obj.dimensions * 100
        print(f"MODEL {obj.name}: {size.x:.0f} x {size.y:.0f} x {size.z:.0f} cm, {sum(len(p.vertices) - 2 for p in obj.data.polygons)} tris, "
              f"{[m.name for m in obj.data.materials]}")
    if "--blend" in sys.argv:
        bpy.ops.wm.save_as_mainfile(filepath=sys.argv[sys.argv.index("--blend") + 1])


main()
