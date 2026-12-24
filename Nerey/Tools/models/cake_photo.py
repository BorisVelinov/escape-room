"""Снима торта със свещи за рамката в каютата. Моделът е от Poly Haven (CC0), свещите са наши.

Пускане: blender -b --factory-startup -P Tools/models/cake_photo.py
"""
import math
from pathlib import Path

import bpy
from mathutils import Vector

ASSETS = Path(__file__).resolve().parents[2] / "SourceAssets"
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(ASSETS / "Downloads/models/carrot_cake/carrot_cake.gltf"))
cake = next(o for o in bpy.data.objects if o.type == "MESH")
bpy.context.view_layer.update()
corners = [cake.matrix_world @ Vector(c) for c in cake.bound_box]
low, high = [Vector([f(c[i] for c in corners) for i in range(3)]) for f in (min, max)]
size = max(high - low)
middle = (low + high) / 2


def material(name, rgb, glow=0.0, rough=0.5):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    node = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    node.inputs["Base Color"].default_value = (*rgb, 1)
    node.inputs["Roughness"].default_value = rough
    node.inputs["Emission Color"].default_value = (*rgb, 1)
    node.inputs["Emission Strength"].default_value = glow
    return m


wax, flame = material("wax", (0.8, 0.75, 0.6)), material("flame", (1.0, 0.42, 0.08), 5)
for k in range(7):
    a = 2 * math.pi * k / 7
    top = Vector((middle.x + math.cos(a) * size * 0.2, middle.y + math.sin(a) * size * 0.2, high.z))
    bpy.ops.mesh.primitive_cylinder_add(radius=size * 0.011, depth=size * 0.24, location=top + Vector((0, 0, size * 0.08)))
    bpy.context.object.data.materials.append(wax)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=size * 0.018, location=top + Vector((0, 0, size * 0.235)))
    bpy.context.object.scale.z = 2
    bpy.context.object.data.materials.append(flame)
bpy.ops.mesh.primitive_plane_add(size=size * 14, location=(middle.x, middle.y, low.z))
bpy.context.object.data.materials.append(material("cloth", (0.34, 0.3, 0.24), 0, 0.8))
bpy.ops.mesh.primitive_plane_add(size=size * 20, location=(middle.x, middle.y + size * 4, 0), rotation=(math.pi / 2, 0, 0))
bpy.context.object.data.materials.append(material("wall", (0.12, 0.09, 0.06), 0, 0.9))
bpy.ops.object.light_add(type="AREA", location=(middle.x - size * 2, middle.y - size * 2.5, high.z + size * 2.4))
lamp = bpy.context.object
lamp.data.energy, lamp.data.size, lamp.data.color = 60 * size ** 2, size * 1.5, (1, 0.8, 0.6)
aim = Vector((middle.x, middle.y, middle.z + size * 0.1))
lamp.rotation_euler = (aim - lamp.location).to_track_quat("-Z", "Y").to_euler()
bpy.ops.object.camera_add(location=(middle.x + size * 0.5, middle.y - size * 2.3, high.z + size * 0.9))
camera = bpy.context.object
camera.rotation_euler = (aim - camera.location).to_track_quat("-Z", "Y").to_euler()
camera.data.lens = 50
scene = bpy.context.scene
scene.camera = camera
scene.render.engine = "CYCLES"
scene.cycles.samples = 48
scene.render.resolution_x, scene.render.resolution_y = 640, 400
scene.render.filepath = str(ASSETS / "Textures" / "Cake.png")
bpy.ops.render.render(write_still=True)
