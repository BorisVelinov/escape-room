"""Снима стария телефон отблизо за екрана за четене: SourceAssets/Textures/T_Phone_View.png.

Пускане след make_models.py: blender -b --factory-startup -P Tools/models/phone_view.py
"""
import math
from pathlib import Path

import bpy
from mathutils import Vector

ASSETS = Path(__file__).resolve().parents[2] / "SourceAssets"
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(ASSETS / "Models" / "SM_Phone.fbx"))
LOOK = {"PhoneShell": ((0.018, 0.019, 0.042), 0.42), "Rubber": ((0.02, 0.02, 0.02), 0.8), "Access": (None, 0.34)}
for material in bpy.data.materials:
    shader = next(n for n in material.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    tint, rough = LOOK[material.name.split(".")[0]]
    shader.inputs["Roughness"].default_value = rough
    if tint:
        shader.inputs["Base Color"].default_value = (*tint, 1)
    else:
        node = material.node_tree.nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(str(ASSETS / "Textures" / "T_Access.png"))
        material.node_tree.links.new(node.outputs[0], shader.inputs["Base Color"])
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 96
scene.render.film_transparent = True
scene.render.resolution_x, scene.render.resolution_y = 900, 1200
scene.view_settings.view_transform = "Standard"
scene.world = bpy.data.worlds.new("World")
scene.world.color = (0.2, 0.2, 0.21)
# Лицето на телефона е по +X. Кадърът хваща счупения екран и всички копчета.
aim = Vector((0, 0, -0.008))
for place, power, size in (((0.32, -0.22, 0.3), 3.0, 0.25), ((0.35, 0.3, -0.1), 0.9, 0.4)):
    bpy.ops.object.light_add(type="AREA", location=place)
    lamp = bpy.context.object
    lamp.data.energy, lamp.data.size = power, size
    lamp.rotation_euler = (aim - lamp.location).to_track_quat("-Z", "Y").to_euler()
bpy.ops.object.camera_add(location=(0.30, 0.0, -0.045))
camera = scene.camera = bpy.context.object
camera.data.clip_start, camera.data.sensor_fit = 0.01, "VERTICAL"
camera.data.angle = 2 * math.atan(0.0535 / 0.30)
camera.rotation_euler = (aim - camera.location).to_track_quat("-Z", "Y").to_euler()
scene.render.filepath = str(ASSETS / "Textures" / "T_Phone_View.png")
bpy.ops.render.render(write_still=True)
