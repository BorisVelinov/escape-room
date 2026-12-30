"""Сглобява загадки от 1 до 8: текстури, материали, модели, звуци, предмети, интерфейс, Blueprints и нивото.

ВНИМАНИЕ: пренаписва L_Electrical и WBP_*. Ръчните промени в тях се губят.
Пускане в редактора: Tools > Execute Python Script. Етапите се избират с променливата на средата NEREY_STEPS,
например items,ui,blueprints,level. Без нея минават всички.
"""
import json
import math
import os
import re
import sys
from contextlib import contextmanager

import unreal

# Само ресурсите, чието име съдържа това (регулярен израз). За textures, models и sounds.
ONLY = os.environ.get("NEREY_ONLY", "")
STEPS = os.environ.get("NEREY_STEPS", "textures,materials,models,sounds,icons,items,ui,blueprints,level").split(",")

ROOT = "/Game/Nerey"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
WBE = unreal.WidgetBlueprintEditorSubsystem
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
SOURCE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceAssets")
DOWNLOADS = os.path.join(SOURCE, "Downloads")
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(SOURCE), "Tools", "models"))

import passage_layout as passage  # noqa: E402
import missile_layout as missile  # noqa: E402
import ballast_layout as ballast  # noqa: E402
import bridge_layout as bridge  # noqa: E402
import reactor_layout as reactor  # noqa: E402
import tower_layout as tower  # noqa: E402
from cabinets import BY_NAME, CABINETS, CRATE, CRATE_DECOYS, DECOYS, MISSILE_LOCKERS, RADIO_DESK  # noqa: E402


def asset(path):
    found = unreal.load_asset(f"{ROOT}/{path}")
    if not found:
        raise RuntimeError(f"Missing asset {path}")
    return found


def create(path, asset_class, factory):
    full = f"{ROOT}/{path}"
    if EAL.does_asset_exist(full):
        return unreal.load_asset(full)
    folder, name = full.rsplit("/", 1)
    return TOOLS.create_asset(name, folder, asset_class, factory)


def save(obj):
    EAL.save_loaded_asset(obj, False)


def struct(kind, **props):
    """Структура на Unreal с тези стойности. Не всички ги приемат направо."""
    value = kind()
    for name, one in props.items():
        value.set_editor_property(name, one)
    return value


def color(r, g, b, a=1.0):
    return unreal.LinearColor(r, g, b, a)


def wanted(files):
    return {name: path for name, path in files.items() if re.search(ONLY, name)}


def import_files(files, folder, options=None):
    """files: {име на ресурса: път до файла}."""
    tasks = []
    for name, path in files.items():
        task = unreal.AssetImportTask()
        task.set_editor_properties({
            "filename": path, "destination_path": f"{ROOT}/{folder}", "destination_name": name,
            "automated": True, "replace_existing": True, "save": False, "options": options})
        tasks.append(task)
    TOOLS.import_asset_tasks(tasks)
    missing = [n for n in files if not EAL.does_asset_exist(f"{ROOT}/{folder}/{n}")]
    if missing:
        raise RuntimeError(f"Not imported: {missing}")


# ---------------------------------------------------------------- Текстури

def library_textures():
    """Моделите от Poly Haven: {модел: {вид: файл}}."""
    found = {}
    root = os.path.join(DOWNLOADS, "models")
    for model in sorted(os.listdir(root)):
        if model == "carrot_cake":  # само за снимката в каютата
            continue
        folder = os.path.join(root, model, "textures")
        for name in sorted(os.listdir(folder)):
            stem = name.rsplit(".", 1)[0]
            match = re.fullmatch(r"(.+)_(diff|nor_gl|arm)_\d+k", stem)
            if match:
                found.setdefault(match[1], {})[match[2]] = os.path.join(folder, name)
    return found


def build_textures():
    files = {}
    folder = os.path.join(DOWNLOADS, "textures")
    for name in os.listdir(folder):
        files["T_" + name.rsplit(".", 1)[0]] = os.path.join(folder, name)
    for model, kinds in library_textures().items():
        for kind, path in kinds.items():
            files[f"T_{model}_{kind}"] = path
    for name in ("T_Signs", "T_Signs_ARM", "T_Cabin", "T_Cabin_ARM", "T_Skin_diffuse", "T_Skin_nor_dx", "T_Skin_arm",
                 "T_Camo", "T_Scratch_arm", "T_Webbing_nor_dx", "T_Webbing_arm",
                 "T_Steam", "T_Steam_arm", "T_Drops_nor_dx", "T_Drops_arm", "T_Puff_arm", "T_Radio", "T_Radio_arm", "T_Passage", "T_Passage_arm", "T_Reactor", "T_Reactor_arm", "T_Missile", "T_Missile_arm", "T_Access", "T_Access_arm",
                 "T_Ballast", "T_Ballast_arm", "T_Bridge", "T_Bridge_arm", "T_Bridge_Screen", "T_Plan_1_arm", "T_Plan_2_arm", "T_HullTile_diffuse", "T_HullTile_nor_dx", "T_HullTile_arm",
                 "T_Phone_diffuse", "T_Phone_arm", "T_Phone_nor_dx",
                 "T_Glove_diffuse", "T_Glove_nor_dx", "T_Glove_arm", "T_Wrist_diffuse", "T_Wrist_nor_dx", "T_Wrist_arm", "T_CamoFine"):
        files[name] = os.path.join(SOURCE, "Textures", f"{name}.png")
    files = wanted(files)
    import_files(files, "Textures")
    for name in files:
        texture = asset(f"Textures/{name}")
        kind = name.lower()
        if kind.endswith(("nor_dx", "nor_gl")):
            texture.set_editor_property("srgb", False)
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            texture.set_editor_property("flip_green_channel", kind.endswith("nor_gl"))
        elif kind.endswith("arm"):
            texture.set_editor_property("srgb", False)
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        save(texture)


# ---------------------------------------------------------------- Материали

# име: (текстура, цвят, грапавост, металност, износване, друго)
SURFACES = {
    "PaintUpper": ("green_metal_rust", (0.36, 0.37, 0.31), 1.0, 0.0, 0.28, {"Dirt": 0.75, "Tiling": 0.45}),
    "PaintLower": ("green_metal_rust", (0.055, 0.105, 0.085), 0.95, 0.0, 0.32, {"Dirt": 0.7, "Tiling": 0.45}),
    "PaintStripe": ("green_metal_rust", (0.42, 0.22, 0.02), 1.0, 0.0, 0.36, {}),
    "PaintDoor": ("green_metal_rust", (0.26, 0.28, 0.25), 0.9, 0.0, 0.36, {"Dirt": 0.7}),
    "PaintGrey": ("green_metal_rust", (0.15, 0.19, 0.2), 0.9, 0.0, 0.30, {}),
    "Red": ("green_metal_rust", (0.36, 0.018, 0.012), 0.8, 0.0, 0.34, {}),
    "PipeGreen": ("green_metal_rust", (0.022, 0.1, 0.06), 0.9, 0.0, 0.40, {}),
    "PipeBlue": ("green_metal_rust", (0.03, 0.085, 0.19), 0.9, 0.0, 0.36, {}),
    "PipeBrown": ("green_metal_rust", (0.15, 0.065, 0.025), 0.9, 0.0, 0.38, {}),
    "Floor": ("metal_plate", (0.3, 0.3, 0.29), 1.0, 0.75, 0.24, {"Tiling": 1.0, "Wet": 1.0, "Normal": 1.0}),
    "Steel": ("green_metal_rust", (0.5, 0.5, 0.49), 0.8, 1.0, 0.26, {"Tiling": 2.0}),
    "DarkSteel": ("green_metal_rust", (0.07, 0.072, 0.075), 0.95, 0.6, 0.34, {"Tiling": 2.0}),
    "Galvanized": ("green_metal_rust", (0.42, 0.44, 0.45), 0.85, 0.9, 0.22, {}),
    "Copper": ("green_metal_rust", (0.62, 0.27, 0.13), 0.7, 1.0, 0.05, {"Tiling": 3.0}),
    "Brass": ("green_metal_rust", (0.55, 0.38, 0.13), 0.7, 1.0, 0.05, {"Tiling": 3.0}),
    "Chrome": ("green_metal_rust", (0.8, 0.8, 0.8), 0.25, 1.0, 0.0, {"Normal": 0.1}),
    # Капсулата: бутилките и светещите лампички са в build_tower_materials.
    "OxygenBlue": ("green_metal_rust", (0.03, 0.10, 0.22), 0.7, 0.0, 0.16, {}),
    "Rubber": ("scuffed_cement", (0.018, 0.018, 0.019), 0.85, 0.0, 0.0, {"Normal": 0.3, "Tiling": 3.0}),
    "RubberMat": ("scuffed_cement", (0.028, 0.04, 0.034), 0.9, 0.0, 0.0, {"Normal": 0.6, "Tiling": 2.0}),
    "CableGrey": ("scuffed_cement", (0.12, 0.12, 0.115), 0.8, 0.0, 0.0, {"Normal": 0.3, "Tiling": 3.0}),
    "Ceramic": ("scuffed_cement", (0.56, 0.51, 0.41), 0.45, 0.0, 0.0, {"Normal": 0.35, "Tiling": 4.0, "Dirt": 0.7}),
    "Bakelite": ("scuffed_cement", (0.03, 0.016, 0.011), 0.5, 0.0, 0.0, {"Normal": 0.4, "Tiling": 2.0}),
    "Burnt": ("scuffed_cement", (0.014, 0.012, 0.011), 1.1, 0.0, 0.3, {"Tiling": 4.0, "Normal": 1.4}),
    "SleeveThread": ("scuffed_cement", (0.035, 0.045, 0.062), 0.9, 0.0, 0.0, {"Normal": 0.2}),
    "ButtonPlastic": ("scuffed_cement", (0.012, 0.016, 0.026), 0.45, 0.0, 0.0, {"Normal": 0.1, "Tiling": 8.0}),
    "WatchBody": ("scuffed_cement", (0.012, 0.012, 0.013), 0.75, 0.0, 0.0, {"Normal": 0.5, "Tiling": 10.0}),
    "Glove": ("scuffed_cement", (0.022, 0.021, 0.02), 0.7, 0.0, 0.0, {"Normal": 1.2, "Tiling": 6.0}),
    # Каютата и столовата. По-чисти са от електроотсека: тук се живее.
    "WoodPanel": ("walnut_veneer", (0.145, 0.078, 0.042), 0.8, 0.0, 0.0, {"Dirt": 0.35, "Tiling": 0.8}),
    "WoodDark": ("lacquered_cherry_wood", (0.055, 0.021, 0.01), 0.9, 0.0, 0.0, {"Dirt": 0.3, "Tiling": 0.8}),
    "Blanket": ("poly_wool_herringbone", (0.05, 0.062, 0.08), 1.0, 0.0, 0.0, {"Dirt": 0.2, "Tiling": 3.0}),
    "Rug": ("poly_wool_herringbone", (0.11, 0.022, 0.018), 1.0, 0.0, 0.0, {"Dirt": 0.5, "Tiling": 2.0}),
    "Curtain": ("poly_wool_herringbone", (0.05, 0.075, 0.06), 1.0, 0.0, 0.0, {"Dirt": 0.3, "Tiling": 2.5}),
    "Sheet": ("cotton_jersey", (0.5, 0.48, 0.42), 1.0, 0.0, 0.0, {"Dirt": 0.25, "Tiling": 3.0}),
    "Towel": ("cotton_jersey", (0.2, 0.045, 0.035), 1.0, 0.0, 0.0, {"Dirt": 0.5, "Tiling": 3.0}),
    "Paper": ("cotton_jersey", (0.5, 0.45, 0.33), 1.0, 0.0, 0.0, {"Dirt": 0.3, "Normal": 0.1}),
    "Leather": ("brown_leather", (0.06, 0.024, 0.012), 0.95, 0.0, 0.0, {"Dirt": 0.3, "Tiling": 2.0}),
    "SeatLeather": ("brown_leather", (0.13, 0.03, 0.022), 0.9, 0.0, 0.0, {"Dirt": 0.6, "Tiling": 1.5}),
    "CanteenUpper": ("green_metal_rust", (0.44, 0.4, 0.3), 1.0, 0.0, 0.13, {"Dirt": 0.55, "Tiling": 0.45}),
    "CanteenLower": ("green_metal_rust", (0.1, 0.17, 0.18), 0.9, 0.0, 0.16, {"Dirt": 0.6, "Tiling": 0.45}),
    "CabinCeiling": ("green_metal_rust", (0.46, 0.43, 0.35), 1.0, 0.0, 0.11, {"Dirt": 0.35, "Tiling": 0.45}),
    "SafePaint": ("green_metal_rust", (0.075, 0.1, 0.09), 0.85, 0.0, 0.14, {"Dirt": 0.4, "Tiling": 1.5}),
    "Lino": ("scuffed_cement", (0.13, 0.12, 0.09), 0.6, 0.0, 0.0, {"Normal": 0.35, "Dirt": 0.9, "Tiling": 0.9}),
    "LinoCabin": ("scuffed_cement", (0.075, 0.045, 0.028), 0.6, 0.0, 0.0, {"Normal": 0.3, "Dirt": 0.7, "Tiling": 0.9}),
    "Laminate": ("scuffed_cement", (0.4, 0.37, 0.28), 0.5, 0.0, 0.0, {"Normal": 0.15, "Dirt": 0.5}),
    "Stainless": ("scuffed_cement", (0.5, 0.5, 0.49), 0.55, 1.0, 0.0, {"Normal": 0.12, "Dirt": 0.5, "Tiling": 1.5}),
    "Enamel": ("scuffed_cement", (0.56, 0.55, 0.5), 0.3, 0.0, 0.1, {"Normal": 0.08, "Dirt": 0.2, "Tiling": 3.0}),
    "EnamelBlue": ("scuffed_cement", (0.03, 0.07, 0.16), 0.3, 0.0, 0.1, {"Normal": 0.08, "Dirt": 0.2, "Tiling": 3.0}),
    "Soup": ("scuffed_cement", (0.2, 0.06, 0.012), 0.25, 0.0, 0.0, {"Normal": 0.6, "Tiling": 6.0}),
    "Tea": ("scuffed_cement", (0.035, 0.013, 0.004), 0.08, 0.0, 0.0, {"Normal": 0.02}),
    "Crumb": ("scuffed_cement", (0.3, 0.17, 0.07), 1.0, 0.0, 0.0, {"Tiling": 6.0}),
    "Cork": ("rust_coarse_01", (0.27, 0.16, 0.08), 1.0, 0.0, 0.0, {"Tiling": 2.0}),
    "Felt": ("poly_wool_herringbone", (0.07, 0.012, 0.012), 1.0, 0.0, 0.0, {"Tiling": 3.0, "Normal": 0.3}),
    "Thread": ("scuffed_cement", (0.16, 0.13, 0.075), 0.9, 0.0, 0.0, {"Normal": 0.2}),
    "Gunmetal": ("scuffed_cement", (0.1, 0.1, 0.105), 0.5, 1.0, 0.0, {"Normal": 0.12, "Dirt": 0.3, "Tiling": 6.0}),
    # Водата в трюма на коридора с пара
    "Bilge": ("scuffed_cement", (0.006, 0.0075, 0.0065), 0.1, 0.0, 0.0, {"Normal": 0.05, "Dirt": 0.2, "Tiling": 0.6}),
    # Дихателният апарат и помощник-капитанът
    "Breather": ("green_metal_rust", (0.42, 0.24, 0.02), 0.8, 0.0, 0.16, {"Tiling": 1.5}),
    "OfficerCloth": ("denim_fabric_05", (0.014, 0.018, 0.03), 1.0, 0.0, 0.0, {"Tiling": 5.0}),
    "OfficerTrousers": ("denim_fabric_05", (0.012, 0.013, 0.017), 1.0, 0.0, 0.0, {"Tiling": 5.0}),
    "Boot": ("brown_leather", (0.012, 0.011, 0.011), 0.7, 0.0, 0.0, {"Dirt": 0.4, "Tiling": 2.0}),
    "BodySkin": ("scuffed_cement", (0.36, 0.25, 0.2), 0.9, 0.0, 0.0, {"Normal": 0.1}),
    "Hair": ("poly_wool_herringbone", (0.016, 0.012, 0.01), 1.0, 0.0, 0.0, {"Tiling": 6.0}),
    "FireBlanket": ("poly_wool_herringbone", (0.2, 0.185, 0.155), 1.0, 0.0, 0.0, {"Dirt": 0.4, "Tiling": 3.0}),
    # Дъното пред външните камери
    "Seabed": ("scuffed_cement", (0.16, 0.15, 0.115), 1.0, 0.0, 0.0, {"Normal": 1.0, "Dirt": 0.5, "Tiling": 0.9}),
    "Boulder": ("rock_boulder_cracked", (0.24, 0.24, 0.21), 1.0, 0.0, 0.0, {"Normal": 1.2, "Dirt": 0.4, "Tiling": 0.8}),
    "Cliff": ("rock_face_03", (0.21, 0.21, 0.185), 1.0, 0.0, 0.0, {"Normal": 1.5, "Dirt": 0.35, "Tiling": 0.16}),
    "Algae": ("scuffed_cement", (0.05, 0.095, 0.03), 0.9, 0.0, 0.0, {"Normal": 0.2, "Tiling": 4.0}),
}
# Същите бои и метали, но мокри: коридорът с пара. Името в моделите е с Wet_ отпред.
WET = ("PaintUpper", "PaintLower", "PaintStripe", "PaintGrey", "DarkSteel", "Floor", "Galvanized", "Steel", "PipeGreen", "PipeBrown", "PipeBlue", "Copper", "Brass", "Red")
PROP = unreal.MaterialProperty
SAMPLER = unreal.MaterialSamplerType


class Graph:
    """Кратък запис за възли в материал. Изходът е двойка (възел, име на извод)."""

    def __init__(self, name):
        self.material = create(f"Materials/{name}", unreal.Material, unreal.MaterialFactoryNew())
        MEL.delete_all_material_expressions(self.material)
        self.row = 0

    def node(self, kind, inputs=None, **props):
        self.row += 1
        node = MEL.create_material_expression(self.material, getattr(unreal, f"MaterialExpression{kind}"), -200 * (self.row % 12) - 200, self.row * 60)
        for key, value in props.items():
            node.set_editor_property(key, value)
        for pin, source in (inputs or {}).items():
            if isinstance(source, (int, float)):
                source = self.node("Constant", r=float(source))
            if not MEL.connect_material_expressions(source[0], source[1], node, pin):
                raise RuntimeError(f"{self.material.get_name()}: cannot connect {kind}.{pin}, има: {MEL.get_material_expression_input_names(node)}")
        return node, ""

    def scalar(self, name, value):
        return self.node("ScalarParameter", parameter_name=name, default_value=value)

    def vector(self, name, *rgb):
        return self.node("VectorParameter", parameter_name=name, default_value=color(*rgb))

    def texture(self, name, path, uv=None, kind=SAMPLER.SAMPLERTYPE_COLOR):
        return self.node("TextureSampleParameter2D", {"UVs": uv} if uv else None, parameter_name=name, texture=asset(path) if not path.startswith("/") else unreal.load_asset(path),
                         sampler_type=kind, sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)

    def mul(self, a, b):
        return self.node("Multiply", {"A": a, "B": b})

    def add(self, a, b):
        return self.node("Add", {"A": a, "B": b})

    def lerp(self, a, b, t):
        return self.node("LinearInterpolate", {"A": a, "B": b, "Alpha": t})

    def clamp(self, a):
        return self.node("Saturate", {"": a})

    def invert(self, a):
        return self.node("OneMinus", {"": a})

    def grey(self, rgb):
        return self.node("Desaturation", {"": (rgb[0], "RGB"), "Fraction": 1.0})

    def output(self, source, target):
        if not MEL.connect_material_property(source[0], source[1], getattr(PROP, f"MP_{target}")):
            raise RuntimeError(f"{self.material.get_name()}: cannot connect {target}")

    def finish(self, nanite=False):
        if nanite:
            MEL.set_base_material_usage(self.material, unreal.MaterialUsage.MATUSAGE_NANITE)
        MEL.recompile_material(self.material)
        save(self.material)
        return self.material


def surface_material(damp=False):
    """Боя или метал, които се износват: по ръбовете и на петна излиза ръжда, а по ниското има прах и мокри петна.

    damp: отгоре има тънък слой вода с капки конденз и ръждиви потеци.
    """
    g = Graph("M_SurfaceWet" if damp else "M_Surface")
    coordinates = g.node("TextureCoordinate")
    uv = g.mul(coordinates, g.scalar("Tiling", 1.0))
    base = "Textures/T_green_metal_rust"
    diffuse = g.texture("BaseColor", f"{base}_diffuse", uv)
    normal = g.texture("BaseNormal", f"{base}_nor_dx", uv, SAMPLER.SAMPLERTYPE_NORMAL)
    arm = g.texture("BaseARM", f"{base}_arm", uv, SAMPLER.SAMPLERTYPE_MASKS)
    rust_uv = g.mul(coordinates, 1.3)
    rust = "Textures/T_rusty_metal_05"
    rust_color = g.texture("RustColor", f"{rust}_diffuse", rust_uv)
    rust_normal = g.texture("RustNormal", f"{rust}_nor_dx", rust_uv, SAMPLER.SAMPLERTYPE_NORMAL)
    rust_arm = g.texture("RustARM", f"{rust}_arm", rust_uv, SAMPLER.SAMPLERTYPE_MASKS)

    # Две мащаба на едни и същи люспи: дребни петна и големи облаци.
    fine = g.clamp(g.mul(g.grey(g.texture("Chips", "Textures/T_rusty_metal_04_diffuse", g.mul(coordinates, 0.9))), 5.0))
    broad = g.clamp(g.mul(g.add(g.grey(g.texture("Clouds", "Textures/T_rust_coarse_01_diffuse", g.mul(coordinates, 0.17))), -0.03), 11.0))
    edge = g.mul((g.node("VertexColor")[0], "R"), g.scalar("EdgeWear", 0.42))
    amount = g.add(g.add(g.mul(fine, 0.5), g.mul(broad, 0.5)), g.add(edge, g.scalar("Wear", 0.3)))
    mask = g.clamp(g.mul(g.add(amount, -1.0), 7.0))
    halo = g.clamp(g.mul(g.add(amount, -0.86), 3.0))

    paint = g.mul(g.vector("Color", 0.5, 0.5, 0.5), g.mul(g.grey(diffuse), g.scalar("DetailGain", 6.0)))
    # Ръждива сянка около люспите и прах на облаци.
    paint = g.lerp(paint, g.mul(paint, g.node("Constant3Vector", constant=color(0.62, 0.42, 0.27))), halo)
    dirt = g.clamp(g.mul(g.add(broad, -0.3), 1.6))
    paint = g.mul(paint, g.lerp(1.0, 0.45, g.mul(dirt, g.scalar("Dirt", 0.5))))
    final = g.lerp(paint, g.mul((rust_color[0], "RGB"), 0.8), mask)

    wet = g.mul(g.clamp(g.mul(g.add(broad, -0.62), 8.0)), g.scalar("Wet", 0.0))
    final = g.mul(final, g.lerp(1.0, 0.55, wet))
    if damp:
        drops_uv = g.mul(coordinates, g.scalar("DropTiling", 2.6))
        drops = g.texture("Drops", "Textures/T_Drops_arm", drops_uv, SAMPLER.SAMPLERTYPE_MASKS)
        drops_normal = g.texture("DropsNormal", "Textures/T_Drops_nor_dx", drops_uv, SAMPLER.SAMPLERTYPE_NORMAL)
        # Влагата е на петна: някъде блести цялата стена, другаде има само капки.
        film = g.clamp(g.add(g.mul(broad, 0.55), g.scalar("Film", 0.35)))
        streak = g.mul((drops[0], "G"), g.scalar("Streaks", 0.75))
        final = g.lerp(final, g.mul(final, g.node("Constant3Vector", constant=color(0.5, 0.3, 0.18))), streak)
        final = g.mul(final, g.lerp(1.0, 0.68, film))
        bead = g.mul((drops[0], "R"), g.scalar("DropAmount", 1.0))
    g.output(final, "BASE_COLOR")
    rough = g.clamp(g.mul((arm[0], "G"), g.scalar("Roughness", 1.0)))
    rough = g.lerp(rough, (rust_arm[0], "G"), mask)
    rough = g.clamp(g.add(rough, g.mul(dirt, 0.14)))
    rough = g.lerp(rough, 0.06, wet)
    if damp:
        rough = g.lerp(rough, g.add(g.mul(rough, 0.35), 0.06), film)
        rough = g.lerp(rough, 0.04, g.clamp(g.add(bead, g.mul(streak, 0.6))))
    g.output(rough, "ROUGHNESS")
    g.output(g.mul(g.scalar("Metallic", 0.0), g.invert(mask)), "METALLIC")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    flat = g.node("Constant3Vector", constant=color(0, 0, 1))
    detail = g.lerp(flat, (normal[0], "RGB"), g.scalar("Normal", 1.0))
    detail = g.lerp(detail, (rust_normal[0], "RGB"), mask)
    detail = g.lerp(detail, flat, g.mul(wet, 0.85))
    if damp:
        relief = g.add((drops_normal[0], "RGB"), g.node("Constant3Vector", constant=color(0, 0, -1)))
        detail = g.add(detail, g.mul(relief, g.scalar("DropRelief", 0.65)))
    g.output(detail, "NORMAL")
    return g.finish(nanite=True)


def prop_material():
    g = Graph("M_Prop")
    diffuse = g.texture("BaseColor", "Textures/T_Signs")
    normal = g.texture("Normal", "/Engine/EngineMaterials/BaseFlattenNormalMap", None, SAMPLER.SAMPLERTYPE_NORMAL)
    arm = g.texture("ARM", "Textures/T_Signs_ARM", None, SAMPLER.SAMPLERTYPE_MASKS)
    g.output(g.mul((diffuse[0], "RGB"), g.vector("Tint", 1, 1, 1)), "BASE_COLOR")
    g.output((normal[0], "RGB"), "NORMAL")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    g.output((arm[0], "G"), "ROUGHNESS")
    g.output((arm[0], "B"), "METALLIC")
    return g.finish(nanite=True)


def skin_profile():
    """Колко навътре влиза светлината в кожата. Пропускането отзад е спряно: ръката не хвърля сянка и иначе прегаря."""
    path = f"{ROOT}/Materials/SSP_Skin"
    profile = unreal.load_asset(path) if EAL.does_asset_exist(path) else create("Materials/SSP_Skin", unreal.SubsurfaceProfile, unreal.SubsurfaceProfileFactory())
    settings = profile.get_editor_property("settings")
    settings.set_editor_properties({
        "surface_albedo": color(0.62, 0.36, 0.27), "mean_free_path_color": color(1.0, 0.45, 0.28), "mean_free_path_distance": 0.1, "world_unit_scale": 1.0,
        "tint": color(1, 1, 1), "roughness0": 0.8, "roughness1": 1.35, "lobe_mix": 0.75, "transmission_tint_color": color(0.001, 0.001, 0.001), "extinction_scale": 100.0})
    profile.set_editor_property("settings", settings)
    save(profile)
    return profile


def skin_material():
    """Кожа: светлината влиза вътре и сенките се зачервяват. Пръстите едва се движат, както при отпусната ръка."""
    g = Graph("M_Skin")
    g.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)
    g.material.set_editor_property("subsurface_profile", skin_profile())
    diffuse = g.texture("BaseColor", "Textures/T_Skin_diffuse")
    normal = g.texture("Normal", "Textures/T_Skin_nor_dx", None, SAMPLER.SAMPLERTYPE_NORMAL)
    arm = g.texture("ARM", "Textures/T_Skin_arm", None, SAMPLER.SAMPLERTYPE_MASKS)
    # Квадратът усилва разликите: вени, гънки и мръсотия личат и на силна светлина.
    rgb = (diffuse[0], "RGB")
    tone = g.lerp(rgb, g.mul(g.mul(rgb, rgb), 2.0), 0.35)
    tone = g.lerp(tone, g.grey((diffuse[0], "RGB")), 0.46)
    g.output(g.mul(tone, g.vector("Tint", 0.215, 0.212, 0.208)), "BASE_COLOR")
    g.output((normal[0], "RGB"), "NORMAL")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    g.output((arm[0], "G"), "ROUGHNESS")
    g.output(g.node("Constant", r=0.4), "SPECULAR")
    g.output(g.node("Constant", r=1.0), "OPACITY")
    # Зеленият канал на върха е колко се сгъва точката, синият е кой пръст е.
    vertex = g.node("VertexColor")
    turn = g.add(g.mul(g.node("Time"), 0.11), g.mul((vertex[0], "B"), 0.45))
    bend = g.mul(g.mul(g.node("Sine", {"": turn}, period=1.0), (vertex[0], "G")), g.scalar("FingerSway", 0.16))
    push = g.node("Transform", {"": g.mul(bend, g.node("Constant3Vector", constant=color(1, 0, 0)))},
                  transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    g.output(push, "WORLD_POSITION_OFFSET")
    g.finish(nanite=True)


def camo_material(name="M_Camo", print_name="T_Camo", tiling=4.55):
    """Плътен памучен плат с камуфлаж: шарката е отпечатана, а тъканта отдолу се вижда."""
    g = Graph(name)
    g.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLOTH)
    coordinates = g.node("TextureCoordinate")
    weave_uv = g.mul(coordinates, g.scalar("Weave", 9.0))
    print_ = g.texture("Print", f"Textures/{print_name}", g.mul(coordinates, g.scalar("Print", tiling)))
    weave = g.texture("BaseColor", "Textures/T_denim_fabric_05_diffuse", weave_uv)
    normal = g.texture("Normal", "Textures/T_denim_fabric_05_nor_dx", weave_uv, SAMPLER.SAMPLERTYPE_NORMAL)
    arm = g.texture("ARM", "Textures/T_denim_fabric_05_arm", weave_uv, SAMPLER.SAMPLERTYPE_MASKS)
    ink = g.mul(g.lerp((print_[0], "RGB"), g.grey(print_), 0.16), g.scalar("Ink", 0.49))
    tone = g.mul(ink, g.clamp(g.add(g.mul(g.grey(weave), g.scalar("Threads", 5.0)), 0.35)))
    # Изпъкналите гънки са леко избелели от носене, а прахът е на облаци.
    faded = g.lerp(tone, g.add(g.mul(tone, 1.25), g.node("Constant3Vector", constant=color(0.012, 0.014, 0.017))), (g.node("VertexColor")[0], "R"))
    dirt = g.clamp(g.mul(g.add(g.grey(g.texture("Clouds", "Textures/T_rust_coarse_01_diffuse", g.mul(coordinates, 1.7))), -0.05), 6.0))
    g.output(g.mul(faded, g.lerp(1.0, 0.72, dirt)), "BASE_COLOR")
    flat = g.node("Constant3Vector", constant=color(0, 0, 1))
    g.output(g.lerp(flat, (normal[0], "RGB"), g.scalar("Relief", 1.5)), "NORMAL")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    g.output(g.clamp(g.add(g.mul((arm[0], "G"), 0.2), 0.72)), "ROUGHNESS")
    g.output(g.node("Constant", r=0.25), "SPECULAR")
    g.output(g.node("Constant3Vector", constant=color(0.010, 0.012, 0.016)), "SUBSURFACE_COLOR")
    g.output(g.node("Constant", r=0.45), "CUSTOM_DATA0")
    return g.finish(nanite=True)


def glove_material():
    """Ръкавицата: релефът и цветът са нарисувани, а отблизо се вижда и истинската тъкан или зърното на кожата."""
    g = Graph("M_Tactical")
    coordinates = g.node("TextureCoordinate")
    diffuse = g.texture("BaseColor", "Textures/T_Glove_diffuse")
    normal = g.texture("Normal", "Textures/T_Glove_nor_dx", None, SAMPLER.SAMPLERTYPE_NORMAL)
    arm = g.texture("ARM", "Textures/T_Glove_arm", None, SAMPLER.SAMPLERTYPE_MASKS)
    cloth_uv, hide_uv = g.mul(coordinates, g.scalar("ClothTiling", 15.0)), g.mul(coordinates, g.scalar("HideTiling", 8.0))
    cloth = g.texture("ClothNormal", "Textures/T_denim_fabric_05_nor_dx", cloth_uv, SAMPLER.SAMPLERTYPE_NORMAL)
    hide = g.texture("HideNormal", "Textures/T_brown_leather_nor_dx", hide_uv, SAMPLER.SAMPLERTYPE_NORMAL)
    # Синият канал: 0 е кожа, 0.5 гума и конци, 1 плат.
    kind = g.add(g.mul((arm[0], "B"), 2.0), -1.0)
    is_cloth, is_hide = g.clamp(kind), g.clamp(g.mul(kind, -1.0))
    flat = g.node("Constant3Vector", constant=color(0, 0, 1))
    bump = lambda picture, amount: g.mul(g.add((picture[0], "RGB"), g.mul(flat, -1.0)), amount)
    relief = g.add(g.mul(bump(cloth, is_cloth), g.scalar("ClothRelief", 0.75)), g.mul(bump(hide, is_hide), g.scalar("HideRelief", 0.8)))
    g.output(g.node("Normalize", {"": g.add((normal[0], "RGB"), relief)}), "NORMAL")
    thread = g.grey(g.texture("ClothColor", "Textures/T_denim_fabric_05_diffuse", cloth_uv))
    shade = g.lerp(1.0, g.clamp(g.add(g.mul(thread, 4.0), 0.45)), g.mul(is_cloth, 0.8))
    g.output(g.mul(g.mul((diffuse[0], "RGB"), shade), g.scalar("Brightness", 0.8)), "BASE_COLOR")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    g.output((arm[0], "G"), "ROUGHNESS")
    g.output(g.lerp(0.42, 0.22, is_cloth), "SPECULAR")
    return finish_skinned(g)


def wrist_material():
    """Тясната ивица кожа между ръкавицата и ръкава."""
    g = Graph("M_Wrist")
    g.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)
    g.material.set_editor_property("subsurface_profile", skin_profile())
    diffuse = g.texture("BaseColor", "Textures/T_Wrist_diffuse")
    normal = g.texture("Normal", "Textures/T_Wrist_nor_dx", None, SAMPLER.SAMPLERTYPE_NORMAL)
    arm = g.texture("ARM", "Textures/T_Wrist_arm", None, SAMPLER.SAMPLERTYPE_MASKS)
    tone = g.lerp((diffuse[0], "RGB"), g.grey((diffuse[0], "RGB")), g.scalar("Pale", 0.30))
    g.output(g.mul(tone, g.scalar("Brightness", 0.34)), "BASE_COLOR")
    # Порите и линиите са под милиметър: без усилване кожата изглежда като восък.
    g.output(g.node("Normalize", {"": g.mul((normal[0], "RGB"), g.node("Constant3Vector", constant=color(2.6, 2.6, 1.0)))}), "NORMAL")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    g.output((arm[0], "G"), "ROUGHNESS")
    g.output(g.node("Constant", r=0.4), "SPECULAR")
    # При пълна сила сянката под китката става яркочервена ивица.
    g.output(g.node("Constant", r=0.3), "OPACITY")
    return finish_skinned(g)


def trim_material():
    """Конците и копчето на ръкава."""
    g = Graph("M_SleeveTrim")
    g.output(g.vector("Color", 0.035, 0.045, 0.062), "BASE_COLOR")
    g.output(g.scalar("Roughness", 0.8), "ROUGHNESS")
    g.output(g.node("Constant", r=0.3), "SPECULAR")
    return finish_skinned(g)


def finish_skinned(g):
    """Материал върху модел с кости: без това разрешение в билда излиза сив."""
    MEL.set_base_material_usage(g.material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    return g.finish()


def build_hands():
    """Новите ръце: материали, SK_Arm, часовникът с широката каишка, позата на телефона. Преди него: textures и models за техните файлове."""
    glove_material()
    wrist_material()
    trim = trim_material()
    camo = camo_material("M_CamoFine", "T_CamoFine", 3.26)
    MEL.set_base_material_usage(camo, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    MEL.recompile_material(camo)
    save(camo)
    instance("MI_SleeveButton", trim, None, {"Color": (0.012, 0.016, 0.026)}, {"Roughness": 0.38})
    options = unreal.FbxImportUI()
    options.set_editor_properties({"import_mesh": True, "import_materials": False, "import_textures": False, "import_as_skeletal": True, "import_animations": False,
                                   "create_physics_asset": False, "mesh_type_to_import": unreal.FBXImportType.FBXIT_SKELETAL_MESH})
    options.skeletal_mesh_import_data.set_editor_properties({
        "normal_import_method": unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, "vertex_color_import_option": unreal.VertexColorImportOption.REPLACE})
    import_files({"SK_Arm": os.path.join(SOURCE, "Models", "SK_Arm.fbx")}, "Models", options)
    arm = asset("Models/SK_Arm")
    look = {"Tactical": "M_Tactical", "Wrist": "M_Wrist", "Camo": "M_CamoFine", "SleeveThread": "M_SleeveTrim", "ButtonPlastic": "MI_SleeveButton"}
    slots = arm.get_editor_property("materials")
    for k, slot in enumerate(slots):
        slot.set_editor_property("material_interface", asset(f"Materials/{look[str(slot.get_editor_property('material_slot_name'))]}"))
        slots[k] = slot
    arm.set_editor_property("materials", slots)
    save(arm)
    save(arm.get_editor_property("skeleton"))
    box = arm.get_bounds().box_extent
    unreal.log(f"SK_Arm half size {box}, slots {[str(s.get_editor_property('material_slot_name')) for s in slots]}")

    bp, cdo = blueprint("BP_NereyCharacter", unreal.NereyCharacter)
    cdo.get_editor_property("watch").set_editor_properties({"glove_mesh": arm, "glove_watch": asset("Models/SM_Watch_Wide")})
    finish_blueprint(bp)
    phone = asset("Items/DA_Phone")
    hold = phone.get_editor_property("hold")
    hold.set_editor_properties({"arm": None, "hand": unreal.HandPose.PHONE})
    phone.set_editor_property("hold", hold)
    save(phone)


def coated_material():
    """Матово черно покритие върху метал: по ръбовете е протрито, има и драскотини."""
    g = Graph("M_Coated")
    marks = g.texture("Marks", "Textures/T_Scratch_arm", g.mul(g.node("TextureCoordinate"), g.scalar("Tiling", 13.0)), SAMPLER.SAMPLERTYPE_MASKS)
    edge = g.mul((g.node("VertexColor")[0], "R"), g.scalar("EdgeWear", 0.75))
    bare = g.clamp(g.mul(g.add(g.add(edge, g.mul((marks[0], "G"), 0.55)), -1.08), 2.6))
    bare = g.clamp(g.add(bare, g.mul((marks[0], "R"), g.scalar("Scratches", 0.6))))
    g.output(g.lerp(g.vector("Color", 0.008, 0.008, 0.009), g.vector("Metal", 0.33, 0.33, 0.34), bare), "BASE_COLOR")
    g.output(g.lerp(g.scalar("Metallic", 0.0), 1.0, bare), "METALLIC")
    # Матовата боя почти не блести, блести само металът под нея.
    g.output(g.lerp(0.16, 0.5, bare), "SPECULAR")
    g.output(g.lerp(g.add(g.scalar("Roughness", 0.62), g.mul((marks[0], "G"), -0.14)), 0.36, bare), "ROUGHNESS")
    return g.finish(nanite=True)


def webbing_material():
    g = Graph("M_Webbing")
    uv = g.mul(g.node("TextureCoordinate"), 83.0)
    normal = g.texture("Normal", "Textures/T_Webbing_nor_dx", uv, SAMPLER.SAMPLERTYPE_NORMAL)
    arm = g.texture("ARM", "Textures/T_Webbing_arm", uv, SAMPLER.SAMPLERTYPE_MASKS)
    g.output(g.mul(g.vector("Color", 0.014, 0.016, 0.018), (arm[0], "R")), "BASE_COLOR")
    g.output((normal[0], "RGB"), "NORMAL")
    g.output((arm[0], "G"), "ROUGHNESS")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    return g.finish(nanite=True)


def watch_glass_material():
    """Почти невидимо стъкло: отблясъци от лампите по ръба и леки следи от пръсти."""
    g = Graph("M_WatchGlass")
    g.material.set_editor_properties({
        "blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT,
        "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING})
    marks = g.texture("Marks", "Textures/T_Scratch_arm", g.mul(g.node("TextureCoordinate"), 15.0), SAMPLER.SAMPLERTYPE_MASKS)
    smudge = (marks[0], "B")
    g.output(g.node("Constant3Vector", constant=color(0.02, 0.021, 0.022)), "BASE_COLOR")
    g.output(g.add(0.09, g.mul(smudge, 0.25)), "ROUGHNESS")
    g.output(g.node("Constant", r=0.16), "SPECULAR")
    rim = g.node("Fresnel", exponent=4.0, base_reflect_fraction=0.0)
    veil = g.add(g.mul(smudge, 0.035), g.mul((marks[0], "R"), 0.10))
    g.output(g.clamp(g.add(g.add(0.02, veil), g.mul(rim, 0.3))), "OPACITY")
    return g.finish()


def build_arm_materials():
    """Само материалите на ръката и часовника."""
    skin_material()
    camo_material()
    coated_material()
    webbing_material()
    watch_glass_material()
    instance("MI_WatchCase", asset("Materials/M_Coated"))
    instance("MI_WatchBolt", asset("Materials/M_Coated"), None, {"Color": (0.09, 0.09, 0.095)}, {"Metallic": 1.0, "Roughness": 0.42, "Scratches": 0.8})
    for name in ("SleeveThread", "ButtonPlastic", "WatchBody"):
        surface_instance(name)


def glass_material():
    g = Graph("M_Glass")
    g.material.set_editor_properties({
        "blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT,
        "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING})
    g.output(g.vector("Color", 0.8, 0.8, 0.8), "BASE_COLOR")
    g.output(g.node("Constant", r=0.08), "ROUGHNESS")
    rim = g.node("Fresnel", exponent=3.0, base_reflect_fraction=0.0)
    g.output(g.clamp(g.add(g.scalar("Opacity", 0.08), g.mul(rim, 0.35))), "OPACITY")
    return g.finish()


def glow_material():
    g = Graph("M_Glow")
    g.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    # Угасената лампа остава леко видима като стъкло.
    g.output(g.mul(g.vector("Color", 1, 1, 1), g.add(g.scalar("Glow", 0.0), 0.004)), "EMISSIVE_COLOR")
    return g.finish(nanite=True)


def spark_material():
    g = Graph("M_Spark")
    g.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    MEL.set_base_material_usage(g.material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    heat = g.node("PerInstanceCustomData", data_index=0, const_default_value=1.0)
    tint = g.lerp(g.node("Constant3Vector", constant=color(1.0, 0.12, 0.01)), g.node("Constant3Vector", constant=color(1.0, 0.72, 0.35)), heat)
    g.output(g.mul(tint, g.add(g.mul(g.mul(heat, heat), 55.0), 1.0)), "EMISSIVE_COLOR")
    return g.finish()


def label_material():
    """Надпис от Widget върху емайлирана табелка."""
    g = Graph("M_Label")
    texture = g.node("TextureSampleParameter2D", parameter_name="SlateUI")
    worn = g.grey(g.texture("Worn", "Textures/T_rusty_metal_04_diffuse", g.mul(g.node("TextureCoordinate"), 0.35)))
    g.output(g.mul((texture[0], "RGB"), g.clamp(g.add(g.mul(worn, 3.0), 0.72))), "BASE_COLOR")
    g.output(g.node("Constant", r=0.42), "ROUGHNESS")
    return g.finish()


def comfort_parameters():
    """Общи числа, които играта сменя според настройките на играча."""
    path = f"{ROOT}/Materials/MPC_Comfort"
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    collection = create("Materials/MPC_Comfort", unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    collection.set_editor_property("scalar_parameters", [struct(unreal.CollectionScalarParameter, parameter_name="Flicker", default_value=1.0)])
    save(collection)
    return collection


def screen_material():
    """Екран на стар апарат: свети сам, има редове и леко примигва."""
    g = Graph("M_Screen")
    texture = g.node("TextureSampleParameter2D", parameter_name="SlateUI")
    lines = g.node("Sine", {"": g.mul(g.node("ComponentMask", {"": g.node("TextureCoordinate")}, r=False, g=True), 110.0)}, period=1.0)
    time = g.node("Time")
    # „Намалено мигане“ от настройките сваля трептенето на всички екрани наведнъж.
    flicker = g.node("CollectionParameter", collection=comfort_parameters(), parameter_name="Flicker")
    # Дребно трептене и от време на време по-дълбоко потъмняване.
    ripple = g.mul(g.node("Sine", {"": g.mul(time, 11.0)}, period=1.0), 0.05)
    dip = g.mul(g.clamp(g.add(g.mul(g.node("Sine", {"": g.mul(time, 0.37)}, period=1.0), g.node("Sine", {"": g.mul(time, 2.9)}, period=1.0)), -0.72)), -0.9)
    power = g.add(1.0, g.mul(g.add(ripple, dip), flicker))
    light = g.mul(g.mul((texture[0], "RGB"), g.add(g.mul(lines, 0.18), 0.82)), g.mul(power, g.scalar("Glow", 1.6)))
    g.output(light, "EMISSIVE_COLOR")
    g.output(g.node("Constant3Vector", constant=color(0.008, 0.009, 0.009)), "BASE_COLOR")
    # Матирано стъкло: фенерът на играча не бива да скрива текста с отблясък.
    g.output(g.node("Constant", r=0.5), "ROUGHNESS")
    g.output(g.node("Constant", r=0.12), "SPECULAR")
    # Сонарът на мостика е върху модел с Nanite.
    return g.finish(nanite=True)


def build_radio_materials():
    """Само материалите на загадка 4."""
    screen_material()
    instance("MI_Radio", asset("Materials/M_Prop"), {"BaseColor": "Textures/T_Radio", "ARM": "Textures/T_Radio_arm"})


def build_passage_materials():
    """Табелите на отсеците и повърхностите на дихателния апарат и помощник-капитана."""
    for name in ("Breather", "OfficerCloth", "OfficerTrousers", "Boot", "BodySkin", "Hair", "FireBlanket"):
        surface_instance(name)
    instance("MI_Passage", asset("Materials/M_Prop"), {"BaseColor": "Textures/T_Passage", "ARM": "Textures/T_Passage_arm"})


def build_reactor_materials():
    """Скалите и табелите на загадка 5 и синьото сияние на реактора."""
    instance("MI_Core", asset("Materials/M_Glow"), None, {"Color": (0.05, 0.32, 1.0)}, {"Glow": 4.0})
    instance("MI_Reactor", asset("Materials/M_Prop"), {"BaseColor": "Textures/T_Reactor", "ARM": "Textures/T_Reactor_arm"})


def build_missile_materials():
    """Табелите и номерата на загадка 6."""
    instance("MI_Missile", asset("Materials/M_Prop"), {"BaseColor": "Textures/T_Missile", "ARM": "Textures/T_Missile_arm"})


def sea_particle_material():
    """Частици, мехурчета и тиня пред външните камери. Прожекторът е до обектива, затова близкото е по-светло."""
    g = Graph("M_SeaParticle")
    g.material.set_editor_properties({"shading_model": unreal.MaterialShadingModel.MSM_UNLIT, "blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT, "two_sided": True})
    MEL.set_base_material_usage(g.material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    uv = g.node("TextureCoordinate")
    edge = g.clamp(g.invert(g.mul(g.node("Distance", {"A": uv, "B": g.node("Constant2Vector", r=0.5, g=0.5)}), 2.05)))
    seed = g.node("PerInstanceCustomData", data_index=1, const_default_value=0.0)
    cloud = g.texture("Clouds", "Textures/T_Puff_arm", g.add(g.mul(uv, 0.45), seed), SAMPLER.SAMPLERTYPE_MASKS)
    noise = g.clamp(g.mul(g.add((cloud[0], "R"), -0.2), 1.9))
    alpha = g.mul(g.mul(edge, g.lerp(0.35, 1.0, noise)), g.node("PerInstanceCustomData", data_index=0, const_default_value=1.0))
    light = g.node("Power", {"Base": 0.55, "Exp": g.mul(g.node("PixelDepth"), 0.001)})
    g.output(g.mul(g.mul(g.vector("Color", 1.6, 1.8, 1.4), light), g.lerp(0.55, 1.0, noise)), "EMISSIVE_COLOR")
    g.output(g.node("DepthFade", {"Opacity": g.clamp(alpha), "FadeDistance": 40.0}), "OPACITY")
    return g.finish()


def sea_speck_material():
    """Частици и мехурчета. Не са прозрачни: така водата знае колко близо са и не ги гаси на фона на тъмнината."""
    g = Graph("M_SeaSpeck")
    g.material.set_editor_properties({"shading_model": unreal.MaterialShadingModel.MSM_UNLIT, "blend_mode": unreal.BlendMode.BLEND_MASKED, "two_sided": True})
    MEL.set_base_material_usage(g.material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    edge = g.clamp(g.invert(g.mul(g.node("Distance", {"A": g.node("TextureCoordinate"), "B": g.node("Constant2Vector", r=0.5, g=0.5)}), 2.05)))
    shown = g.mul(edge, g.node("PerInstanceCustomData", data_index=0, const_default_value=1.0))
    # Ръбът на мехурчето е по-светъл от средата му.
    g.output(g.mul(g.vector("Color", 0.10, 0.13, 0.11), g.lerp(1.6, 0.6, edge)), "EMISSIVE_COLOR")
    g.output(g.add(shown, 0.2), "OPACITY_MASK")
    return g.finish()


def camera_material():
    """Екранът с външните камери. Камерата дава суров цвят и разстояние (AOuterSea), а тук са мътната вода, експонацията, избледнелият
    зеленикав цвят, редовете, зърното, капките по стъклото и прекъсването на сигнала (Signal)."""
    g = Graph("M_CameraFeed")
    g.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    uv, time = g.node("TextureCoordinate"), g.node("Time")
    signal = g.scalar("Signal", 0.0)
    flicker = g.node("CollectionParameter", collection=comfort_parameters(), parameter_name="Flicker")
    across = g.node("ComponentMask", {"": uv}, r=False, g=True)
    # При прекъсване редовете се разместват.
    tear = g.mul(g.mul(g.node("Sine", {"": g.add(g.mul(across, 7.0), g.mul(time, 5.0))}, period=1.0), g.invert(signal)), 0.05)
    drops = g.texture("Drops", "Textures/T_Drops_nor_dx", g.mul(uv, 0.7), SAMPLER.SAMPLERTYPE_NORMAL)
    bend = g.mul(g.node("ComponentMask", {"": (drops[0], "RGB")}, r=True, g=True), 0.012)
    at = g.add(g.add(uv, bend), g.node("AppendVector", {"A": tear, "B": 0.0}))

    # Мътната вода. Всеки цвят отделно: Power в Unreal 5.9 не приема вектор. Числата са колко светлина остава след 10 метра, червеното изчезва първо.
    # Където няма нищо, разстоянието е безкрайно и сметката се чупи: стига 60 метра.
    def seen(tap):
        meters = g.mul(g.node("Min", {"A": (tap[0], "A"), "B": 6000.0}), g.scalar("Murk", 0.001))
        red, green, blue = (g.node("Power", {"Base": g.scalar(f"{name}After10m", left), "Exp": meters}) for name, left in (("Red", 0.26), ("Green", 0.50), ("Blue", 0.40)))
        through = g.node("AppendVector", {"A": g.node("AppendVector", {"A": red, "B": green}), "B": blue})
        return g.add(g.mul(g.mul((tap[0], "RGB"), g.scalar("Exposure", 5.0)), through), g.mul(water, g.invert(through)))

    middle = g.node("Distance", {"A": uv, "B": g.node("Constant2Vector", r=0.5, g=0.55)})
    # Самата вода свети слабо около лъча на прожекторите.
    water = g.mul(g.vector("Water", 0.009, 0.028, 0.020), g.clamp(g.invert(g.mul(middle, 1.25))))
    # Стар обектив: четири леко разместени копия омекотяват ръбовете.
    taps = [seen(g.texture("Picture", "Textures/T_Puff_arm", g.add(at, g.node("Constant2Vector", r=a * 0.0008, g=b * 0.0014)), SAMPLER.SAMPLERTYPE_MASKS)) for a, b in ((1, 0.4), (-0.4, 1), (-1, -0.4), (0.4, -1))]
    light = g.mul(g.add(g.add(taps[0], taps[1]), g.add(taps[2], taps[3])), 0.25)
    # Меко пресветляване вместо отрязване, избледнели цветове, тъмни ъгли.
    light = g.node("Divide", {"A": light, "B": g.add(light, 0.75)})
    grey = g.node("Desaturation", {"": light, "Fraction": g.scalar("Fade", 0.34)})
    picture = g.mul(g.mul(grey, g.node("Constant3Vector", constant=color(0.88, 1.06, 0.92))), g.clamp(g.invert(g.mul(g.mul(middle, middle), 0.9))))

    # Зърното скача 24 пъти в секунда.
    jump = g.mul(g.node("Floor", {"": g.mul(time, 24.0)}), 0.377)
    grain = g.grey(g.texture("Grain", "Textures/T_scuffed_cement_diffuse", g.add(g.mul(uv, 6.0), jump)))
    grain = g.mul(g.add(grain, -0.2), 0.16)
    lines = g.add(g.mul(g.node("Sine", {"": g.mul(across, 270.0)}, period=1.0), 0.09), 0.91)
    live = g.add(picture, g.mul(g.mul(grain, flicker), 0.55))
    lost = g.mul(g.clamp(g.add(g.mul(grain, 2.0), 0.02)), g.node("Constant3Vector", constant=color(0.5, 0.75, 0.6)))
    shown = g.clamp(g.lerp(lost, live, signal))
    # Заспалият екран е тъмен.
    g.output(g.mul(g.mul(shown, lines), g.mul(g.scalar("Glow", 1.5), g.clamp(g.mul(signal, 12.0)))), "EMISSIVE_COLOR")
    return g.finish(nanite=True)


def hull_material():
    """Гумените плочки на външния корпус: картинката е 3.6 метра, а по нея има петна, тиня във фугите и бледи водорасли по горните страни."""
    g = Graph("M_HullTile")
    coordinates = g.node("TextureCoordinate")
    uv = g.mul(coordinates, 1.0 / 3.6)
    tile = g.grey(g.texture("Tiles", "Textures/T_HullTile_diffuse", uv))
    arm = g.texture("ARM", "Textures/T_HullTile_arm", uv, SAMPLER.SAMPLERTYPE_MASKS)
    normal = g.texture("Relief", "Textures/T_HullTile_nor_dx", uv, SAMPLER.SAMPLERTYPE_NORMAL)
    broad = g.clamp(g.mul(g.add(g.grey(g.texture("Clouds", "Textures/T_rust_coarse_01_diffuse", g.mul(coordinates, 0.071))), -0.03), 11.0))
    up = g.clamp(g.node("ComponentMask", {"": g.node("VertexNormalWS")}, r=False, g=False, b=True))
    # Тинята ляга отгоре и се задържа във фугите.
    silt = g.clamp(g.mul(up, g.add(g.mul(broad, 0.42), g.mul((arm[0], "B"), 0.5))))
    rubber = g.mul(g.vector("Color", 0.062, 0.066, 0.064), g.mul(tile, g.lerp(1.5, 3.4, tile)))
    growth = g.clamp(g.mul(g.add(broad, -0.72), 4.0))
    final = g.lerp(rubber, g.vector("Silt", 0.052, 0.052, 0.038), silt)
    final = g.lerp(final, g.vector("Growth", 0.018, 0.034, 0.012), g.mul(growth, 0.55))
    g.output(final, "BASE_COLOR")
    g.output((arm[0], "G"), "ROUGHNESS")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    g.output(g.node("Constant", r=0.35), "SPECULAR")
    g.output((normal[0], "RGB"), "NORMAL")
    return g.finish(nanite=True)


def build_ballast_materials():
    """Загадка 7: табелите и скалите, водата, корпусът и дъното отвън и екранът с камерите."""
    instance("MI_Ballast", asset("Materials/M_Prop"), {"BaseColor": "Textures/T_Ballast", "ARM": "Textures/T_Ballast_arm"})
    instance("MI_HullTile", hull_material())
    # Локвите са тънък прозрачен слой: рифелът се вижда под водата.
    instance("MI_Puddle", asset("Materials/M_Glass"), None, {"Color": (0.012, 0.016, 0.014)}, {"Opacity": 0.3})
    sea_particle_material()
    sea_speck_material()
    instance("MI_CameraFeed", camera_material())
    for name in ("Seabed", "Boulder", "Algae"):
        surface_instance(name)
    # Дъното и скалите по пътя (загадка 8) са повторени модели: без това разрешение излизат на сиви квадрати.
    surface = asset("Materials/M_Surface")
    MEL.set_base_material_usage(surface, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    MEL.recompile_material(surface)
    save(surface)


def build_bridge_materials():
    """Загадка 8: табелите и картата, светещите екрани по шкафовете и скалите отвън."""
    instance("MI_Bridge", asset("Materials/M_Prop"), {"BaseColor": "Textures/T_Bridge", "ARM": "Textures/T_Bridge_arm"})
    instance("MI_BridgeScreen", asset("Materials/M_Screen"), {"SlateUI": "Textures/T_Bridge_Screen"}, None, {"Glow": 0.9})
    surface_instance("Cliff")
    # Мехурчетата зад винта са точно в лъча на прожектора.
    instance("MI_WakeBubble", asset("Materials/M_SeaSpeck"), None, {"Color": (0.75, 0.95, 0.85)})


def plan_material():
    """Прозрачен лист с мастило: матирано фолио, през което светлината на таблото минава. Вижда се и от двете страни."""
    g = Graph("M_Plan")
    g.material.set_editor_properties({"blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT, "two_sided": True, "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING})
    ink = (g.texture("Ink", "Textures/T_Plan_1_arm", None, SAMPLER.SAMPLERTYPE_MASKS)[0], "R")
    g.output(g.lerp(g.vector("Film", 0.55, 0.60, 0.62), g.vector("InkColor", 0.01, 0.015, 0.05), ink), "BASE_COLOR")
    g.output(g.node("Constant", r=0.35), "ROUGHNESS")
    g.output(g.lerp(g.scalar("FilmOpacity", 0.24), 0.97, ink), "OPACITY")
    return g.finish()


DROPS = """
// Капки, които висят и се стичат по стъклото. Връща изместване на гледката (xy) и блясък по ръба (z).
float3 sum = 0;
for (int layer = 0; layer < 3; ++layer)
{
    float2 grid = float2(9, 4.5) * (1 + layer * 0.9);
    float2 p = uv * grid + layer * 7.31;
    float column = floor(p.x);
    float seed = frac(sin(column * 91.7 + layer * 17.3) * 43758.5);
    p.y -= time * (0.10 + 0.35 * seed) * run * (1 + layer * 0.2) + seed * 11;
    float2 cell = floor(p);
    float2 f = frac(p) - 0.5;
    float3 h = frac(sin(float3(dot(cell, float2(127.1, 311.7)), dot(cell, float2(269.5, 183.3)), dot(cell, float2(419.2, 371.9)))) * 43758.5);
    // Капката спира и пак тръгва.
    float slide = frac(time * (0.10 + 0.12 * h.z) + h.y);
    slide = smoothstep(0, 0.8, slide) * (1 - smoothstep(0.8, 1, slide)) - 0.5;
    float2 spot = float2((h.x - 0.5) * 0.6 + 0.06 * sin(p.y * 9 + h.z * 6), slide * 0.7 * run);
    float2 d = (f - spot) * float2(1, grid.x / grid.y);
    float size = lerp(0.07, 0.20, h.y * h.y) * step(1 - amount, h.z);
    float drop = smoothstep(size, size * 0.25, length(d));
    // Следата над капката.
    float trail = smoothstep(size * 0.55, 0, abs(d.x)) * smoothstep(0, 0.15, -d.y) * smoothstep(0.6, 0.1, -d.y) * run * step(1 - amount, h.z);
    sum.xy += d * (drop * 1.1 + trail * 0.3);
    sum.z += drop * smoothstep(size * 0.9, size * 0.5, length(d - float2(-0.25, -0.35) * size)) * 0.5;
}
return sum;
"""

FOAM = """
// Мехурчета от тласъка: слоеве от кръгове с различен размер, които профучават надолу покрай стъклото.
float light = 0, cover = 0;
for (int layer = 0; layer < 6; ++layer)
{
    float scale = 5 + layer * layer * 2.4;
    float2 p = uv * scale + float2(layer * 3.7 + 0.35 * sin(time * 2.1 + layer + uv.y * 5), -time * (4.6 - layer * 0.45));
    float2 cell = floor(p);
    float best = 0;
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x)
    {
        float2 c = cell + float2(x, y);
        float3 h = frac(sin(float3(dot(c, float2(127.1, 311.7)), dot(c, float2(269.5, 183.3)), dot(c, float2(113.5, 271.9)))) * 43758.5);
        float radius = lerp(0.16, 0.62, h.z);
        float d = length(p - c - h.xy) / radius;
        // Ръбът на мехурчето свети, средата е прозрачна, горе има блик.
        float rim = smoothstep(1, 0.86, d) * (0.25 + 0.75 * smoothstep(0.45, 0.97, d));
        rim += smoothstep(0.3, 0, length((p - c - h.xy) / radius - float2(-0.35, -0.4))) * 0.7;
        best = max(best, rim * step(0.25, h.x + amount));
    }
    light += best * (0.62 - layer * 0.06);
    cover += best * 0.42;
}
return float2(saturate(light), saturate(cover + amount * 0.55));
"""


def custom(g, code, output, **inputs):
    """Възел със собствен HLSL. Входовете са по име, в реда, в който са дадени."""
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    node = g.node("Custom", code=code, output_type=getattr(unreal.CustomMaterialOutputType, f"CMOT_FLOAT{output}"))
    node[0].set_editor_property("inputs", pins)
    for name, source in inputs.items():
        if not MEL.connect_material_expressions(source[0], source[1], node[0], name):
            raise RuntimeError(f"{g.material.get_name()}: cannot connect {name}")
    return node


def porthole_material():
    """Илюминаторът на капсулата. Камерата гледа точно от окото на героя (AOuterSea::WatchFrom), затова картината се взима по мястото на екрана.
    Във вода (Air = 0) далечното потъва в мътилката, а на повърхността (Air = 1) се вижда направо. Отгоре са мехурчетата, взривът и капките по стъклото."""
    g = Graph("M_Porthole")
    g.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    screen, time = g.node("ScreenPosition"), g.node("Time")
    # Мястото по самото стъкло: завърта се с капсулата, а не с погледа. От -1 до 1, надолу е плюс.
    local = g.node("TransformPosition", {"": g.node("WorldPosition")}, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    glass = g.node("AppendVector", {"A": g.mul(g.node("ComponentMask", {"": local}, r=False, g=True, b=False), 0.02), "B": g.mul(g.node("ComponentMask", {"": local}, r=False, g=False, b=True), -0.02)})
    run, wet = g.scalar("Runoff", 0.0), g.scalar("Wet", 0.0)
    drops = custom(g, DROPS, 3, uv=glass, time=time, run=run, amount=wet)
    bend = g.node("ComponentMask", {"": drops}, r=True, g=True, b=False)
    tap = g.texture("Picture", "Textures/T_Puff_arm", g.add((screen[0], "ViewportUV"), g.mul(bend, g.scalar("Bend", 0.22))), SAMPLER.SAMPLERTYPE_MASKS)
    raw = g.mul((tap[0], "RGB"), g.scalar("Scene", 0.0))
    # Числата са колко светлина остава след 10 метра. За тази сцена водата е по-бистра: корпусът се вижда до около 60 метра.
    meters = g.mul(g.node("Min", {"A": (tap[0], "A"), "B": 30000.0}), 0.001)
    red, green, blue = (g.node("Power", {"Base": g.scalar(f"{name}After10m", left), "Exp": meters}) for name, left in (("Red", 0.46), ("Green", 0.64), ("Blue", 0.62)))
    through = g.node("AppendVector", {"A": g.node("AppendVector", {"A": red, "B": green}), "B": blue})
    # Нагоре водата е по-светла, а под повърхността се люлеят снопове светлина.
    up = g.node("ComponentMask", {"": g.node("CameraVectorWS")}, r=False, g=False, b=True)
    height = g.clamp(g.add(g.mul(up, -0.75), 0.55))
    water = g.mul(g.vector("Water", 0.0006, 0.0022, 0.0026), g.add(g.mul(height, 1.5), 0.25))
    shafts = custom(g, """
float a = uv.x * 2.1 + uv.y * 0.55;
float light = sin(a * 3.1 + time * 0.31) * 0.5 + sin(a * 7.3 - time * 0.47 + 1.7) * 0.3 + sin(a * 13.9 + time * 0.83) * 0.2;
return 1 + day * day * saturate(0.9 - uv.y * 0.6) * light * 0.55;
""", 1, uv=glass, time=time, day=g.scalar("Day", 0.0))
    water = g.mul(water, shafts)
    deep = g.add(g.mul(g.mul(raw, g.scalar("Exposure", 6.0)), through), g.mul(water, g.invert(through)))
    deep = g.node("Divide", {"A": deep, "B": g.add(deep, 0.75)})
    seen = g.lerp(deep, g.mul(raw, g.scalar("AirExposure", 1.0)), g.scalar("Air", 0.0))
    seen = g.mul(seen, g.add(1.0, g.mul(g.node("ComponentMask", {"": drops}, r=False, g=False, b=True), 0.9)))
    amount = g.scalar("Foam", 0.0)
    foam = custom(g, FOAM, 2, uv=glass, time=time, amount=amount)
    white = g.lerp(g.node("Constant3Vector", constant=color(0.035, 0.085, 0.095)), g.node("Constant3Vector", constant=color(0.62, 0.78, 0.80)), g.node("ComponentMask", {"": foam}, r=True, g=False))
    seen = g.lerp(seen, white, g.clamp(g.mul(g.node("ComponentMask", {"": foam}, r=False, g=True), g.mul(amount, 1.5))))
    # Взривът е дълбоко долу: светлината идва отдолу и се разлива в мътната вода.
    below = g.clamp(g.node("DotProduct", {"A": g.node("CameraVectorWS"), "B": g.node("Constant3Vector", constant=color(-0.56, 0.0, 0.83))}))
    glow = g.mul(g.add(g.add(g.node("Power", {"Base": below, "Exp": 60.0}), g.mul(g.node("Power", {"Base": below, "Exp": 14.0}), 0.28)), g.mul(below, 0.012)), g.scalar("Blast", 0.0))
    seen = g.add(seen, g.mul(g.node("Constant3Vector", constant=color(1.9, 1.75, 1.25)), glow))
    g.output(g.mul(g.mul(seen, g.scalar("Glow", 1.4)), g.scalar("Live", 0.0)), "EMISSIVE_COLOR")
    return g.finish()


DAWN = """
// Океанът и небето на зазоряване. Лъчът тръгва от окото: ако срещне вълните, вижда вода, иначе небе.
struct Sea
{
    float hash(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
    float noise(float2 p)
    {
        float2 i = floor(p), f = frac(p);
        float2 u = f * f * f * (f * (f * 6 - 15) + 10);
        return lerp(lerp(hash(i), hash(i + float2(1, 0)), u.x), lerp(hash(i + float2(0, 1)), hash(i + float2(1, 1)), u.x), u.y);
    }
    // Сбор от вълни с различна посока. Всяка изтегля следващите към гребена си, затова върховете са остри, а долините меки. В метри.
    float height(float2 p, float t, int count)
    {
        float angle = 0.4, k = 0.42, size = 1, sum = 0, total = 0;
        for (int n = 0; n < count; ++n)
        {
            float2 way = float2(cos(angle), sin(angle));
            float phase = dot(way, p) * k + t * sqrt(9.8 * k) * 0.8 + n * 1.7;
            float wave = exp(sin(phase) - 1);
            p += way * (-wave * cos(phase)) * size * 0.32 / k;
            sum += wave * size; total += size;
            size *= 0.80; k *= 1.21; angle += 2.4;
        }
        return (sum / total - 0.38) * 0.85;
    }
    float cloud(float2 p, float t)
    {
        float sum = 0, size = 0.5;
        p += t * 0.006;
        for (int n = 0; n < 5; ++n) { sum += noise(p) * size; p = float2(p.x * 1.6 - p.y * 1.2, p.x * 1.2 + p.y * 1.6); size *= 0.5; }
        return sum;
    }
    float3 sky(float3 d, float3 sun, float grey, float t, bool full)
    {
        float up = max(d.y, 0);
        float s = saturate(dot(d, sun));
        float3 warm = lerp(float3(1.00, 0.46, 0.20), float3(0.20, 0.31, 0.50), 1 - exp(-up * 5.5));
        warm = lerp(warm, float3(0.055, 0.115, 0.26), 1 - exp(-up * 1.7));
        warm *= 0.62 + 0.55 * pow(s, 3);
        warm += float3(1.0, 0.42, 0.13) * (pow(s, 24) * 0.55 + pow(s, 220) * 0.9);
        float3 dull = lerp(float3(0.33, 0.35, 0.36), float3(0.15, 0.17, 0.19), saturate(up * 2.2));
        float3 c = lerp(warm, dull, grey);
        if (full)
        {
            float2 q = d.xz / (up + 0.09);
            float body = cloud(q * float2(0.55, 1.5) + 3.1, t);
            float cover = smoothstep(lerp(0.50, 0.30, grey), lerp(0.74, 0.62, grey), body) * smoothstep(0.0, 0.10, up);
            float lit = saturate((cloud(q * float2(0.55, 1.5) + 3.1 + sun.xz * 0.22, t) - body) * -5 + 0.45);
            float3 dark = lerp(float3(0.17, 0.14, 0.20), float3(0.14, 0.155, 0.17), grey);
            float3 edge = lerp(float3(1.25, 0.56, 0.30) * (0.55 + pow(s, 4)), float3(0.40, 0.42, 0.43), grey);
            c = lerp(c, lerp(dark, edge, lit), cover * 0.82);
        }
        c += (1 - grey) * float3(1.0, 0.72, 0.42) * smoothstep(0.99985, 0.99993, s) * 26;
        return c;
    }
};
Sea sea;
float3 d = normalize(float3(way.x, way.z, way.y));
float3 sun = normalize(float3(0.995, 0.040, 0.055));
float eye = max(high, 0.12);
float t = time;
float3 result = sea.sky(d, sun, grey, t, true);
if (d.y < 0.35)
{
    // Търси първата вълна по лъча между най-високия гребен и най-дълбоката падина.
    float near = d.y < -0.0001 ? max(0, (eye - 0.62) / -d.y) : 0, far = d.y < -0.001 ? (eye + 0.4) / -d.y : 900;
    // Лъч нагоре също може да срещне гребен, ако той е над окото.
    if (d.y > 0) far = max(0.62 - eye, 0) / max(d.y, 0.0005);
    far = min(far, 900);
    float at = near, before = near, gap = 1;
    bool hit = false;
    for (int n = 0; n < 60; ++n)
    {
        float2 p = place + d.xz * at;
        gap = eye + d.y * at - sea.height(p, t, 7);
        if (gap < 0) { hit = true; break; }
        before = at;
        at += max(gap * 0.75, 0.02 + at * 0.012);
        if (at > far) { at = far; hit = d.y < -0.0015; break; }
    }
    if (hit)
    {
        for (int n = 0; n < 6; ++n)
        {
            float middle = (before + at) * 0.5;
            if (eye + d.y * middle - sea.height(place + d.xz * middle, t, 7) < 0) at = middle; else before = middle;
        }
        float2 p = place + d.xz * at;
        // Далеч дребните вълни се сливат: иначе водата трепти.
        float e = max(0.012, at * 0.0035);
        int detail = at < 12 ? 20 : at < 60 ? 15 : 11;
        float h = sea.height(p, t, detail);
        float3 slope = normalize(float3(h - sea.height(p + float2(e, 0), t, detail), e, h - sea.height(p + float2(0, e), t, detail)));
        slope = normalize(lerp(slope, float3(0, 1, 0), saturate(at / 420) * 0.86));
        float facing = saturate(-dot(slope, d));
        float fresnel = 0.02 + 0.98 * pow(1 - facing, 5);
        float3 mirror = reflect(d, slope);
        mirror.y = abs(mirror.y);
        float3 above = sea.sky(normalize(mirror), sun, grey, t, false);
        float3 body = lerp(float3(0.006, 0.030, 0.044), float3(0.018, 0.026, 0.030), grey);
        // Светлината минава през тънките гребени.
        float thin = saturate(h * 1.1 + 0.25);
        body += lerp(float3(0.05, 0.13, 0.12), float3(0.02, 0.03, 0.03), grey) * thin * thin * (0.35 + 0.65 * pow(saturate(dot(d, sun)), 2));
        float3 water = lerp(body, above, fresnel);
        float gleam = pow(saturate(dot(normalize(mirror), sun)), lerp(420, 90, saturate(at / 150)));
        water += (1 - grey) * float3(1.0, 0.55, 0.24) * gleam * lerp(7, 2.2, saturate(at / 150));
        // Пяна само по най-високите гребени наблизо.
        float foam = smoothstep(0.34, 0.50, h) * smoothstep(0.35, 0.75, sea.noise(p * 9) * 0.6 + sea.noise(p * 23) * 0.4);
        water = lerp(water, lerp(float3(0.75, 0.62, 0.56), float3(0.42, 0.44, 0.45), grey), foam * 0.7 * exp(-at * 0.02));
        // Утринната мараня по хоризонта.
        float haze = 1 - exp(-pow(at / lerp(520, 260, grey), 1.4));
        result = lerp(water, sea.sky(normalize(float3(d.x, 0.004, d.z)), sun, grey, t, false), haze);
    }
}
return result;
"""


def sea_surface_materials():
    """Океанът и небето: смятат се за всяка точка от купола по посоката на погледа. Grey = 1 е горчивият край."""
    g = Graph("M_Dawn")
    g.material.set_editor_properties({"shading_model": unreal.MaterialShadingModel.MSM_UNLIT, "two_sided": True})
    # CameraVectorWS сочи към окото. Водата е на височината на актьора: High идва от играта, в метри.
    way = g.mul(g.node("CameraVectorWS"), -1.0)
    light = custom(g, DAWN, 3, way=way, high=g.scalar("High", 0.8), place=g.node("AppendVector", {"A": g.scalar("East", 0.0), "B": 0.0}), time=g.node("Time"), grey=g.scalar("Grey", 0.0))
    g.output(light, "EMISSIVE_COLOR")
    g.finish()


def porthole_glass_material():
    """Дебелото стъкло: почти невидимо, но с отблясъци от лампите вътре и с дребни драскотини."""
    g = Graph("M_PortholeGlass")
    g.material.set_editor_properties({"blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT, "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING})
    scratch = g.texture("Scratch", "Textures/T_Scratch_arm", g.mul(g.node("TextureCoordinate"), 1.3), SAMPLER.SAMPLERTYPE_MASKS)
    g.output(g.node("Constant3Vector", constant=color(0.02, 0.026, 0.026)), "BASE_COLOR")
    g.output(g.clamp(g.add(0.07, g.mul((scratch[0], "R"), 0.14))), "ROUGHNESS")
    g.output(g.node("Constant", r=0.75), "SPECULAR")
    rim = g.node("Fresnel", exponent=4.0, base_reflect_fraction=0.02)
    g.output(g.clamp(g.add(0.035, g.mul(rim, 0.4))), "OPACITY")
    return g.finish()


def build_tower_materials():
    """Загадка 9: прозрачните листа, илюминаторът на капсулата, морето на зазоряване и лампите по корпуса."""
    plan = plan_material()
    for number in (1, 2):
        # В ръката фолиото е матово, за да личи в тъмното. На светещото табло е почти прозрачно: иначе горният лист избелва долния.
        for name, film in ((f"MI_Plan{number}", 0.5), (f"MI_Plan{number}_Board", 0.03)):
            instance(name, plan, {"Ink": f"Textures/T_Plan_{number}_arm"}, {"InkColor": (0.002, 0.004, 0.03) if number == 1 else (0.16, 0.006, 0.004)}, {"FilmOpacity": film})
    porthole_material()
    sea_surface_materials()
    instance("MI_LightBoard", asset("Materials/M_Glow"), None, {"Color": (0.86, 0.95, 1.0)}, {"Glow": 0.32})
    instance("MI_HullLamp", asset("Materials/M_Glow"), None, {"Color": (0.85, 1.0, 0.88)}, {"Glow": 60.0})
    porthole_glass_material()
    # Пукнатината хваща светлината вътре и пречупва тази отвън.
    instance("MI_Crack", asset("Materials/M_Glass"), None, {"Color": (0.72, 0.82, 0.86)}, {"Opacity": 0.32})
    surface_instance("OxygenBlue")
    for name, rgb, glow in (("LampGreen", (0.12, 1.0, 0.3), 1.6), ("LampAmber", (1.0, 0.5, 0.1), 1.8), ("LampGlass", (1.0, 0.8, 0.58), 2.2)):
        instance(f"MI_{name}", asset("Materials/M_Glow"), None, {"Color": rgb}, {"Glow": glow})


def build_access_materials():
    """Телефонът, картата и ключалката на реактора."""
    instance("MI_Access", asset("Materials/M_Prop"), {"BaseColor": "Textures/T_Access", "ARM": "Textures/T_Access_arm"})
    instance("MI_Phone", asset("Materials/M_Prop"), {"BaseColor": "Textures/T_Phone_diffuse", "Normal": "Textures/T_Phone_nor_dx", "ARM": "Textures/T_Phone_arm"})
    # Леко мътен плексиглас: личи къде липсва парче.
    instance("MI_PhoneGlass", asset("Materials/M_Glass"), None, {"Color": (0.20, 0.24, 0.21)}, {"Opacity": 0.22})


def smoke_material():
    """Меко облаче дим, осветено от лампите. Плътността и шарката идват от всяко облаче."""
    g = Graph("M_Smoke")
    g.material.set_editor_properties({
        "material_domain": unreal.MaterialDomain.MD_SURFACE, "blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT, "two_sided": True,
        "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL})
    MEL.set_base_material_usage(g.material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    uv = g.node("TextureCoordinate")
    distance = g.node("Distance", {"A": uv, "B": g.node("Constant2Vector", r=0.5, g=0.5)})
    round_edge = g.clamp(g.invert(g.mul(distance, 2.1)))
    seed = g.node("PerInstanceCustomData", data_index=1, const_default_value=0.0)
    cloud = g.grey(g.texture("Clouds", "Textures/T_rust_coarse_01_diffuse", g.add(g.mul(uv, 0.3), seed)))
    cloud = g.lerp(0.3, 1.0, g.clamp(g.mul(g.add(cloud, -0.03), 11.0)))
    alpha = g.mul(g.mul(round_edge, round_edge), g.mul(cloud, g.node("PerInstanceCustomData", data_index=0, const_default_value=1.0)))
    g.output(g.node("Constant3Vector", constant=color(0.85, 0.85, 0.86)), "BASE_COLOR")
    g.output(g.node("DepthFade", {"Opacity": g.clamp(g.mul(alpha, 1.5)), "FadeDistance": 14.0}), "OPACITY")
    return g.finish()


def steam_material():
    """Гъста пара: накъсани валма, осветени от лампите. Близо до окото избледняват, за да не се режат от екрана."""
    g = Graph("M_Steam")
    g.material.set_editor_properties({
        "material_domain": unreal.MaterialDomain.MD_SURFACE, "blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT, "two_sided": True,
        "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL})
    MEL.set_base_material_usage(g.material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    uv = g.node("TextureCoordinate")
    seed = g.node("PerInstanceCustomData", data_index=1, const_default_value=0.0)
    time = g.mul(g.node("Time"), 0.035)
    large = g.texture("Large", "Textures/T_Puff_arm", g.add(g.mul(uv, 0.4), g.add(seed, time)), SAMPLER.SAMPLERTYPE_MASKS)
    small = g.texture("Small", "Textures/T_Puff_arm", g.add(g.mul(uv, 0.8), g.add(g.mul(seed, 3.7), g.mul(time, -1.6))), SAMPLER.SAMPLERTYPE_MASKS)
    noise = g.clamp(g.mul(g.add(g.add(g.mul((large[0], "R"), 0.62), g.mul((small[0], "G"), 0.38)), -0.27), 2.3))
    distance = g.node("Distance", {"A": uv, "B": g.node("Constant2Vector", r=0.5, g=0.5)})
    edge = g.clamp(g.invert(g.mul(distance, 2.05)))
    # Към края валмото се накъсва, вместо да свършва в кръг.
    body = g.clamp(g.mul(g.add(edge, g.mul(g.add(noise, -1.0), 0.34)), 1.7))
    alpha = g.mul(g.mul(body, g.lerp(0.12, 1.0, noise)), g.node("PerInstanceCustomData", data_index=0, const_default_value=1.0))
    near = g.clamp(g.mul(g.add(g.node("PixelDepth"), -12.0), 0.016))
    # Тънкото е светло, гъстото в средата е по-тъмно: така валмата се различават едно от друго.
    g.output(g.lerp(0.5, 1.0, g.clamp(g.mul(noise, g.lerp(1.0, 0.75, body)))), "BASE_COLOR")
    g.output(g.node("DepthFade", {"Opacity": g.mul(g.clamp(g.mul(alpha, 0.5)), near), "FadeDistance": 14.0}), "OPACITY")
    return g.finish()


def drop_material():
    """Падаща капка: лъскава и огледална, за да хваща светлината."""
    g = Graph("M_Drop")
    MEL.set_base_material_usage(g.material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    g.output(g.node("Constant3Vector", constant=color(0.55, 0.58, 0.6)), "BASE_COLOR")
    g.output(g.node("Constant", r=0.75), "METALLIC")
    g.output(g.node("Constant", r=0.12), "ROUGHNESS")
    return g.finish()


def instance(name, parent, textures=None, vectors=None, scalars=None):
    inst = create(f"Materials/{name}", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.clear_all_material_instance_parameters(inst)
    MEL.set_material_instance_parent(inst, parent)
    for key, path in (textures or {}).items():
        MEL.set_material_instance_texture_parameter_value(inst, key, asset(path))
    for key, rgb in (vectors or {}).items():
        MEL.set_material_instance_vector_parameter_value(inst, key, color(*rgb))
    for key, value in (scalars or {}).items():
        MEL.set_material_instance_scalar_parameter_value(inst, key, value)
    MEL.update_material_instance(inst)
    save(inst)


# Средна яркост на текстурите: цветът в SURFACES е крайният цвят, а текстурата дава само детайла.
DETAIL_GAIN = {"green_metal_rust": 16.0, "scuffed_cement": 6.6, "denim_fabric_05": 7.6, "metal_plate": 28.0, "walnut_veneer": 5.9,
               "lacquered_cherry_wood": 61.0, "poly_wool_herringbone": 5.4, "cotton_jersey": 2.3, "brown_leather": 24.0, "rust_coarse_01": 15.0,
               "rock_boulder_cracked": 2.8, "rock_face_03": 6.4}


def surface_instance(name, damp=False):
    texture, rgb, roughness, metallic, wear, extra = SURFACES[name]
    path = f"Textures/T_{texture}"
    if damp:
        # Влагата вади повече ръжда. По рифела няма потеци.
        wear += 0.07 if 0 < wear else 0
        extra = {**extra, "Streaks": 0.0 if name == "Floor" else 0.75}
    instance(f"MI_Wet_{name}" if damp else f"MI_{name}", asset("Materials/M_SurfaceWet" if damp else "Materials/M_Surface"),
             {"BaseColor": f"{path}_diffuse", "BaseNormal": f"{path}_nor_dx", "BaseARM": f"{path}_arm"}, {"Color": rgb},
             {"Roughness": roughness, "Metallic": metallic, "Wear": wear,
              "EdgeWear": 0.42 if wear > 0.1 else 0.0, "DetailGain": DETAIL_GAIN[texture], **extra})


def build_steam_materials():
    """Само материалите на загадка 3."""
    surface_material(damp=True)
    steam_material()
    drop_material()
    surface_instance("Bilge")
    for name in WET:
        surface_instance(name, damp=True)
    instance("MI_Steam", asset("Materials/M_Prop"), {"BaseColor": "Textures/T_Steam", "ARM": "Textures/T_Steam_arm"})


def build_materials():
    surface_material()
    skin_material()
    prop, glass = prop_material(), glass_material()
    for make in (glow_material, spark_material, label_material, smoke_material):
        make()
    for name in SURFACES:
        surface_instance(name)
    build_steam_materials()
    build_radio_materials()
    build_passage_materials()
    build_reactor_materials()
    build_missile_materials()
    build_ballast_materials()
    build_bridge_materials()
    build_access_materials()
    build_tower_materials()
    instance("MI_Signs", prop)
    instance("MI_Cabin", prop, {"BaseColor": "Textures/T_Cabin", "ARM": "Textures/T_Cabin_ARM"})
    instance("MI_WarmGlow", asset("Materials/M_Glow"), None, {"Color": (1.0, 0.68, 0.36)}, {"Glow": 6.0})
    tints = {"painted_wooden_chair_01": (0.16, 0.07, 0.035), "desk_lamp_arm_01": (0.55, 0.6, 0.5)}
    for name, kinds in library_textures().items():
        if len(kinds) == 3:
            path = f"Textures/T_{name}"
            instance(f"MI_PH_{name}", prop, {"BaseColor": f"{path}_diff", "Normal": f"{path}_nor_gl", "ARM": f"{path}_arm"},
                     {"Tint": tints[name]} if name in tints else None)
    instance("MI_RedGlass", glass, None, {"Color": (0.6, 0.012, 0.008)}, {"Opacity": 0.3})
    instance("MI_ClearGlass", glass)
    build_arm_materials()


# ---------------------------------------------------------------- Модели

def slot_material(slot):
    if slot == "Skin":
        return asset("Materials/M_Skin")
    if slot == "Glow":
        return asset("Materials/M_Glow")
    if slot in ("Camo", "Webbing"):
        return asset(f"Materials/M_{slot}")
    if slot == "Phone_glass":
        return asset("Materials/MI_PhoneGlass")
    if slot == "Watch_glass":
        return asset("Materials/M_WatchGlass")
    if slot == "Screen_glass":
        return asset("Materials/MI_BridgeScreen")
    if slot == "Porthole_glass":
        return asset("Materials/M_PortholeGlass")
    if slot == "Crack_glass":
        return asset("Materials/MI_Crack")
    if slot in ("Plan1_glass", "Plan2_glass"):
        return asset(f"Materials/MI_{slot[:5]}")
    if slot == "Puddle_glass":
        return asset("Materials/MI_Puddle")
    if slot.endswith("_glass"):
        return asset("Materials/MI_ClearGlass")
    return asset(f"Materials/MI_{slot}")


EXACT = ("SM_Ballast_Walls", "SM_Ballast_Floor", "SM_Ballast_Shafts", "SM_Ballast_Machines", "SM_Bulkhead_", "SM_Stair_", "SM_Vestibule_", "SM_Bridge_", "SM_Capsule_", "SM_Tower_", "SM_Bypass_", "SM_Missile_", "SM_Grille", "SM_Reactor_")


def build_models():
    folder = os.path.join(SOURCE, "Models")
    files = {name[:-4]: os.path.join(folder, name) for name in sorted(os.listdir(folder)) if name.endswith(".fbx") and not name.startswith("SK_")}
    files = wanted(files)
    options = unreal.FbxImportUI()
    options.set_editor_properties({"import_mesh": True, "import_materials": False, "import_textures": False, "import_as_skeletal": False,
                                   "mesh_type_to_import": unreal.FBXImportType.FBXIT_STATIC_MESH})
    options.static_mesh_import_data.set_editor_properties({
        "combine_meshes": True, "auto_generate_collision": False, "generate_lightmap_u_vs": False,
        "normal_import_method": unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
        "vertex_color_import_option": unreal.VertexColorImportOption.REPLACE})
    import_files(files, "Models", options)
    for name in files:
        mesh = asset(f"Models/{name}")
        slots = mesh.get_editor_property("static_materials")
        names = [str(slot.get_editor_property("imported_material_slot_name")) for slot in slots]
        for i, slot in enumerate(names):
            mesh.set_material(i, slot_material(slot))
        # Играчът и мерникът усещат точната форма.
        mesh.get_editor_property("body_setup").set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        nanite = mesh.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled", not any(slot.endswith("lass") for slot in names))
        if name.startswith(EXACT):
            # Сблъсъкът се прави от опростеното копие на Nanite. При големи модели то се отклонява със сантиметри и играчът опира в прага.
            nanite.set_editor_property("fallback_target", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
            nanite.set_editor_property("fallback_percent_triangles", 1.0)
        mesh.set_editor_property("nanite_settings", nanite)
        save(mesh)


# ---------------------------------------------------------------- Звуци

LOOPS = {"S_Steam": 1.0, "S_Alarm": 0.35, "S_Rumble": 1.0, "S_Hum": 1.0, "S_Clock": 0.5, "S_Drip": 0.6, "S_Tape_Noise": 1.0, "S_Radio_Idle": 0.35, "S_Reactor_Hum": 0.9, "S_Reactor_Pumps": 0.7, "S_Missile_Hum": 1.0, "S_Launch_Alarm": 0.8, "S_Ballast_Pump": 0.8, "S_Ballast_Water": 0.8, "S_Helm_Engine": 0.85, "S_Helm_Flow": 0.7, "S_Escape_Breath": 0.8, "S_Escape_Water": 0.8, "S_Escape_Ocean": 0.8}
# Чуват се през целия корпус: капаците, въздухът, ударът и скърцането на загадка 7.
WHOLE_HULL = ("S_Ballast_Hatch", "S_Ballast_Air", "S_Ballast_Impact", "S_Ballast_Creak", "S_Ballast_Emergency", "S_Helm_Hit")
NEAR = ("S_Clock", "S_Drip", "S_Radio_Idle")
FLAT = ("S_Step", "S_Soft", "S_Switch", "S_Intro", "S_End_Music", "S_Escape_Radio", "S_Radio_Voice")


def build_sounds():
    folder = os.path.join(SOURCE, "Audio")
    names = [n[:-4] for n in sorted(os.listdir(folder)) if n.endswith(".wav") and re.search(ONLY, n[:-4])]
    import_files({n: os.path.join(folder, f"{n}.wav") for n in names}, "Audio")

    room = create("Audio/SA_Compartment", unreal.SoundAttenuation, unreal.SoundAttenuationFactory())
    settings = room.get_editor_property("attenuation")
    settings.set_editor_properties({
        "attenuate": True, "spatialize": True, "falloff_distance": 1400.0, "attenuation_shape_extents": unreal.Vector(120, 0, 0),
        "distance_algorithm": unreal.AttenuationDistanceModel.NATURAL_SOUND, "enable_reverb_send": True})
    room.set_editor_property("attenuation", settings)
    save(room)

    # Тихи звуци, които се чуват само отблизо.
    near = create("Audio/SA_Near", unreal.SoundAttenuation, unreal.SoundAttenuationFactory())
    settings = near.get_editor_property("attenuation")
    settings.set_editor_properties({
        "attenuate": True, "spatialize": True, "falloff_distance": 280.0, "attenuation_shape_extents": unreal.Vector(25, 0, 0),
        "distance_algorithm": unreal.AttenuationDistanceModel.NATURAL_SOUND, "enable_reverb_send": True})
    near.set_editor_property("attenuation", settings)
    save(near)

    # Парата се чува от целия коридор, а зад затворена врата е глуха.
    steam = create("Audio/SA_Steam", unreal.SoundAttenuation, unreal.SoundAttenuationFactory())
    settings = steam.get_editor_property("attenuation")
    settings.set_editor_properties({
        "attenuate": True, "spatialize": True, "falloff_distance": 2800.0, "attenuation_shape_extents": unreal.Vector(220, 0, 0),
        "distance_algorithm": unreal.AttenuationDistanceModel.NATURAL_SOUND, "enable_reverb_send": True,
        "enable_occlusion": True, "occlusion_low_pass_filter_frequency": 900.0, "occlusion_volume_attenuation": 0.55, "occlusion_interpolation_time": 0.5})
    steam.set_editor_property("attenuation", settings)
    save(steam)

    reverb = create("Audio/RE_Compartment", unreal.ReverbEffect, unreal.ReverbEffectFactory())
    reverb.set_editor_properties({"gain": 0.3, "decay_time": 1.1, "density": 1.0, "diffusion": 0.7, "decay_hf_ratio": 0.6, "reflections_gain": 0.15})
    save(reverb)

    # Реакторът се чува в цялата зала, а през вратата е глух.
    core = create("Audio/SA_Reactor", unreal.SoundAttenuation, unreal.SoundAttenuationFactory())
    settings = core.get_editor_property("attenuation")
    settings.set_editor_properties({
        "attenuate": True, "spatialize": True, "falloff_distance": 1100.0, "attenuation_shape_extents": unreal.Vector(420, 0, 0),
        "distance_algorithm": unreal.AttenuationDistanceModel.NATURAL_SOUND, "enable_reverb_send": True})
    core.set_editor_property("attenuation", settings)
    save(core)

    # Ракетният отсек е висок и гол: бръмченето и алармата се чуват в целия, а ехото е дълго.
    hall = create("Audio/SA_Missile", unreal.SoundAttenuation, unreal.SoundAttenuationFactory())
    settings = hall.get_editor_property("attenuation")
    settings.set_editor_properties({
        "attenuate": True, "spatialize": True, "falloff_distance": 900.0, "attenuation_shape_extents": unreal.Vector(480, 0, 0),
        "distance_algorithm": unreal.AttenuationDistanceModel.NATURAL_SOUND, "enable_reverb_send": True})
    hall.set_editor_property("attenuation", settings)
    save(hall)
    echo = create("Audio/RE_Missile", unreal.ReverbEffect, unreal.ReverbEffectFactory())
    echo.set_editor_properties({"gain": 0.42, "decay_time": 3.4, "density": 1.0, "diffusion": 0.55, "decay_hf_ratio": 0.75, "reflections_gain": 0.3})
    save(echo)

    for name in names:
        wave = asset(f"Audio/{name}")
        if name in LOOPS:
            wave.set_editor_properties({"looping": True, "volume": LOOPS[name]})
            if name in NEAR:
                wave.set_editor_property("attenuation_settings", near)
            elif name in ("S_Missile_Hum", "S_Launch_Alarm", "S_Ballast_Pump", "S_Ballast_Water", "S_Helm_Engine", "S_Helm_Flow"):
                wave.set_editor_property("attenuation_settings", hall)
            elif name.startswith("S_Reactor"):
                wave.set_editor_property("attenuation_settings", core)
            elif name == "S_Steam":
                wave.set_editor_property("attenuation_settings", steam)
            elif name == "S_Tape_Noise":
                wave.set_editor_property("attenuation_settings", room)
        elif not name.startswith(FLAT):
            wave.set_editor_property("attenuation_settings", hall if name.startswith(WHOLE_HULL) else room)
        save(wave)


# ---------------------------------------------------------------- Предмети

LOGBOOK = """Ден 58
ЦЕРБЕР за втори път прие учение за истинска война.

Ден 63
Докладвах за дефекта. Чакам отговор от щаба.

Ден 70
Ако нещо се случи с нас, оставих запис в радиорубката. Не вярвайте на машината."""


TELEGRAM = "ДЕФЕКТЪТ Е ИЗВЕСТЕН.\nИЗКЛЮЧВАНЕТО СЕ ЗАБРАНЯВА.\nЦЕРБЕР ОСТАВА АКТИВЕН."
# Пет знака за всяка цифра. Същото правило е в MorseCode.cpp, а тестът ги сравнява.
MORSE = [" ".join("−" if d == 0 or (k >= d if d <= 5 else k < d - 5) else "·" for k in range(5)) for d in range(10)]
PHONE_NOTE = "Екранът е счупен. Буквите по копчетата се четат."
CLUE = "Кодът е денят, в който „Нерей“ за пръв път докосна водата."
# Легналите предмети се изправят за картинката: (pitch, yaw, roll).
FACE_UP = (-68, 0, 0)
ICON_TURN = {
    "DA_Flashlight": (20, 55, 0), "DA_Key_1": FACE_UP, "DA_Old_Key": FACE_UP, "DA_Logbook": (-55, 18, 0), "DA_AccessCard": (0, 18, 0), "DA_Old_Card": (0, -18, 0),
    "DA_Safe_Note": (0, 10, 0), "DA_Cook_Note": (0, 12, 0), "DA_Chess_Note": (0, -12, 0), "DA_Screwdriver": (10, 240, 35), "DA_Wrench": (0, -78, 35),
    "DA_Cigarette_Case": (-55, 25, 0), "DA_Medical_Box": (-52, 14, 0), "DA_Oil_Can": (-12, 115, 0), "DA_Medical_Tape": (-30, 20, 0),
    "DA_Pocket_Watch": (0, -76, 0), "DA_Lighter": (0, -75, 0), "DA_Magnifier": (0, -75, 0), "DA_Rubber_Duck": (-10, -55, 0), "DA_Light_Bulb": (0, 0, 20),
    "DA_Tape": (0, 22, 0), "DA_Tape_2": (0, 22, 0), "DA_ReactorCard": (0, 18, 0), "DA_Phone": (0, 24, 0), "DA_Telegram": (0, 10, 0),
    "DA_Plan_1": (0, 14, 0), "DA_Plan_2": (0, -14, 0), "DA_Key_2": FACE_UP, "DA_Locker_Tag": (0, 14, 0), "DA_Strap": (-60, 20, 0), "DA_Bunk_Spring": (0, 20, 30), "DA_Long_Screwdriver": (10, 240, 35), "DA_Officer_Note": (0, 10, 0)}


def build_items():
    def item(name, title, kind, value, label, mesh, about, document="", material=None, hold=None):
        data = create(f"Items/{name}", unreal.ItemDefinition, unreal.DataAssetFactory())
        icon = f"{ROOT}/Icons/T_Icon_{name[3:]}"
        pitch, yaw, roll = ICON_TURN.get(name, (-14, 24, 0))
        data.set_editor_properties({
            "display_name": title, "kind": kind, "value": value, "label": label, "mesh": asset(f"Models/{mesh}"), "description": about, "document": document,
            "hold": hold or unreal.HoldPose(),
            "material": asset(f"Materials/{material}") if material else None, "mesh_scale": unreal.Vector(1, 1, 1), "label_offset": 2.12 if kind == "Fuse" else 0.0,
            "icon": unreal.load_asset(icon) if EAL.does_asset_exist(icon) else None, "icon_rotation": unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)})
        save(data)

    for amps in (10, 20, 35, 45, 60):
        item(f"DA_Fuse_{amps}", f"Бушон {amps} A", "Fuse", amps, f"{amps} A", "SM_Fuse", f"Керамичен предпазител за {amps} ампера.")
    item("DA_Key_1", "Ключ 1", "Key", 1, "", "SM_Key_1", "Месингов ключ с червен етикет „1“. Беше в сейфа на капитана.")
    item("DA_AccessCard", "Карта за достъп", "Card", 0, "", "SM_Access_Card", "Служебна карта. На вратата към коридора с пара има четец.")
    item("DA_Logbook", "Дневник на капитана", "Document", 0, "", "SM_Logbook", "Последните записи са от този патрул.", LOGBOOK)
    item("DA_Safe_Note", "Бележка до сейфа", "Document", 0, "", "SM_Safe_Note", "Написана на ръка. Беше забодена до сейфа.", CLUE)
    item("DA_Telegram", "Телеграма от щаба", "Document", 0, "", "SM_Telegram", "Беше на бюрото в радиорубката.", TELEGRAM)
    item("DA_Tape", "Лента „Ден 70. Капитанът“", "Tape", 0, "", "SM_Tape", "Магнитна лента. Надписът е на ръка.")
    item("DA_Tape_2", "Лента „Реакторът. Капитанът“", "Tape", 0, "", "SM_Tape_2", "Втора магнитна лента. Почеркът е същият.")
    item("DA_ReactorCard", "Карта за реактора", "Card", 0, "", "SM_Reactor_Card", "Служебна карта. Четецът е до вратата на реактора.")
    # Загадка 6. По вида (kind) пултът познава с какво се закрепва ключ 1.
    item("DA_Locker_Tag", "Ключ с етикет „ШКАФ 4“", "Key", 4, "", "SM_Locker_Tag", "Помощник-капитанът го стискаше в ръка.")
    item("DA_Key_2", "Ключ 2", "Key", 2, "", "SM_Key_2", "Месингов ключ с червен етикет „2“. Беше в шкаф 4.")
    item("DA_Officer_Note", "Бележка от шкаф 4", "Document", 0, "", "SM_Officer_Note", "Беше до ключ 2.", "Затова винаги сме двама.")
    item("DA_Strap", "Каиш", "Strap", 0, "", "SM_Strap", "Гладък кожен каиш с катарама.")
    item("DA_Long_Screwdriver", "Дълга отвертка", "Screwdriver", 0, "", "SM_flathead_screwdriver", "Тежка, с гладка дръжка.")
    item("DA_Bunk_Spring", "Пружина от койка", "Spring", 0, "", "SM_Bunk_Spring", "Здрава пружина с кука на всеки край.")
    # В ръката. twist_axis е числото, което пише make_arm.py --hold.
    phone = struct(unreal.HoldPose, hand=unreal.HandPose.PHONE, place=vec((29.5, 13, -8.5)), turn=unreal.Rotator(roll=7, pitch=6, yaw=-8),
                   close_place=vec((24, 0, -0.4)), close_turn=unreal.Rotator(0, 0, 0), back_turn=unreal.Rotator(roll=-38, pitch=4, yaw=6), close_view_angle=54.0, twist_axis=vec((0.45, -0.601, -0.661)), note=PHONE_NOTE)
    item("DA_Phone", "Стар телефон", "Tool", 0, "", "SM_Phone", "Служебен телефон. Екранът е счупен и не светва. Копчетата се четат.", hold=phone)
    # Загадка 9. Листът се държи с ръката на телефона за долния ръб: собствена ръка идва в етап Б.
    sheet = struct(unreal.HoldPose, arm=asset("Models/SM_Hold_Phone"), place=vec((33, 10, -13)), turn=unreal.Rotator(roll=5, pitch=4, yaw=-6), close_place=vec((30, 0, -9)), close_turn=unreal.Rotator(0, 0, 0),
                   back_turn=unreal.Rotator(roll=-38, pitch=4, yaw=6), close_view_angle=60.0, twist_axis=vec((0.45, -0.601, -0.661)), note="Прозрачен лист с линии. Това е само половината от плана.")
    item("DA_Plan_1", "План, лист 1", "Plan", 1, "", "SM_Plan_1", "Прозрачен лист. Беше на масата с картите на мостика.", hold=sheet)
    item("DA_Plan_2", "План, лист 2", "Plan", 2, "", "SM_Plan_2", "Прозрачен лист. Беше на площадката в кулата.", hold=sheet)
    item("DA_Flashlight", "Фенер", "Flashlight", 0, "", "SM_small_plastic_torch", "")
    for name, title, about, mesh, _, _, _, document in DECOYS:
        item(name, title, "Document" if document else "Junk", 0, "", mesh, about, document, "MI_Burnt" if name == "DA_Fuse_Burnt" else None)
    for name, title, about, mesh, _, _ in CRATE_DECOYS:
        # И отвертката от електроотсека може да се пробва на ракетния пулт.
        item(name, title, "Screwdriver" if name == "DA_Screwdriver" else "Junk", 0, "", mesh, about)


def build_icons():
    """Картинките се правят от готовите предмети: първо items, после теста Nerey.Icons и make_icons.py, после icons и пак items."""
    folder = os.path.join(SOURCE, "Icons")
    names = [n[:-4] for n in sorted(os.listdir(folder)) if n.endswith(".png")]
    import_files({n: os.path.join(folder, f"{n}.png") for n in names}, "Icons")
    for name in names:
        texture = asset(f"Icons/{name}")
        texture.set_editor_properties({"lod_group": unreal.TextureGroup.TEXTUREGROUP_UI, "compression_settings": unreal.TextureCompressionSettings.TC_EDITOR_ICON})
        save(texture)


# ---------------------------------------------------------------- Интерфейс

class Widget:
    """Помощник за Widget Blueprint: добавя части по име и ги настройва."""

    def __init__(self, name, parent):
        path = f"{ROOT}/UI/{name}"
        self.bp = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
        if not self.bp:
            self.bp = WBE_INSTANCE.create_widget_blueprint(f"{ROOT}/UI", name, parent)
        self.root = None

    def add(self, name, widget_class, parent=None, props=None, slot=None):
        info = WBE_INSTANCE.create_and_add_widget(self.bp, widget_class, name, parent)
        widget = info.get_editor_property("widget")
        if props:
            widget.set_editor_properties(props)
        if slot:
            widget.get_editor_property("slot").set_editor_properties(slot)
        return widget

    def sized(self, name, parent, width, height=None, slot=None):
        """Рамка с точен размер. Само функциите включват размера, не самите свойства."""
        box = self.add(name, unreal.SizeBox, parent, None, slot)
        box.set_width_override(width)
        if height:
            box.set_height_override(height)
        return box

    def text(self, name, parent, content, size, tint=(0.85, 0.85, 0.82), center=True, slot=None, bold=True):
        block = self.add(name, unreal.TextBlock, parent)
        font = block.get_editor_property("font")
        font.set_editor_property("size", size)
        font.set_editor_property("typeface_font_name", "Bold" if bold else "Regular")
        block.set_editor_properties({
            "text": content, "font": font,
            "color_and_opacity": unreal.SlateColor(color(*tint)),
            "justification": unreal.TextJustify.CENTER if center else unreal.TextJustify.LEFT})
        if slot:
            block.get_editor_property("slot").set_editor_properties(slot)
        return block

    def finish(self):
        if not WBE_INSTANCE.compile_widget_blueprint(self.bp):
            raise RuntimeError(f"Widget compile failed: {self.bp.get_name()}")
        save(self.bp)


WBE_INSTANCE = unreal.get_editor_subsystem(WBE)
FILL = unreal.HorizontalAlignment.H_ALIGN_FILL
CENTER = unreal.HorizontalAlignment.H_ALIGN_CENTER
VFILL = unreal.VerticalAlignment.V_ALIGN_FILL
VCENTER = unreal.VerticalAlignment.V_ALIGN_CENTER


def anchored(x0, y0, x1, y1, left=0, top=0, right=0, bottom=0, align=(0.0, 0.0), auto=False):
    data = unreal.AnchorData()
    anchors = unreal.Anchors()
    anchors.set_editor_property("minimum", unreal.Vector2D(x0, y0))
    anchors.set_editor_property("maximum", unreal.Vector2D(x1, y1))
    data.set_editor_property("anchors", anchors)
    data.set_editor_property("offsets", unreal.Margin(left, top, right, bottom))
    data.set_editor_property("alignment", unreal.Vector2D(*align))
    return {"layout_data": data, "auto_size": auto}


def remove_old_ui():
    for name in ("WBP_HUD", "WBP_ItemSlot", "WBP_Screen", "WBP_Watch", "WBP_Label", "WBP_Document", "WBP_Inventory", "WBP_Intro", "WBP_Menu", "WBP_SaveRow", "WBP_Ending"):
        if EAL.does_asset_exist(f"{ROOT}/UI/{name}"):
            EAL.delete_asset(f"{ROOT}/UI/{name}")


def build_inventory(slot_class):
    """Инвентар на цял екран: вляво картинките, вдясно избраният предмет."""
    panel = Widget("WBP_Inventory", unreal.InventoryWidget)
    amber, pale, dim = (0.88, 0.58, 0.2), (0.93, 0.91, 0.85), (0.6, 0.59, 0.54)
    back = panel.add("Back", unreal.Border, None, {
        "brush_color": color(0, 0, 0, 0.8), "horizontal_alignment": CENTER, "vertical_alignment": VCENTER})
    size = panel.sized("Size", back, 1320, 780)
    edge = panel.add("Edge", unreal.Border, size, {"brush_color": color(0.14, 0.145, 0.14, 1), "padding": unreal.Margin(2, 2, 2, 2)})
    face = panel.add("Face", unreal.Border, edge, {"brush_color": color(0.02, 0.023, 0.024, 0.98), "padding": unreal.Margin(44, 34, 44, 30)})
    rows = panel.add("Rows", unreal.VerticalBox, face)
    panel.text("Heading", rows, "ИНВЕНТАР", 32, amber, center=False)
    fill = unreal.SlateChildSize(value=1.0, size_rule=unreal.SlateSizeRule.FILL)
    columns = panel.add("Columns", unreal.HorizontalBox, rows, None, {"padding": unreal.Margin(0, 22, 0, 12), "size": fill})
    left = panel.add("Left", unreal.VerticalBox, columns, None, {"size": fill})
    panel.text("ItemsTitle", left, "Предмети", 18, dim, center=False, bold=False, slot={"padding": unreal.Margin(4, 0, 0, 8)})
    grid = {"inner_slot_padding": unreal.Vector2D(8, 8), "explicit_wrap_size": True, "wrap_size": 730.0}
    panel.add("ItemsGrid", unreal.WrapBox, left, grid)
    panel.text("NotesTitle", left, "Бележки", 18, dim, center=False, bold=False, slot={"padding": unreal.Margin(4, 26, 0, 8)})
    panel.add("NotesGrid", unreal.WrapBox, left, grid)
    line = panel.add("Line", unreal.Border, columns, {"brush_color": color(0.14, 0.145, 0.14, 1), "padding": unreal.Margin(1, 0, 1, 0)},
                     {"padding": unreal.Margin(22, 0, 34, 0)})
    side = panel.sized("Side", columns, 400)
    about = panel.add("About", unreal.VerticalBox, side)
    big = panel.sized("BigSize", about, 330, 330, {"horizontal_alignment": CENTER})
    panel.add("BigIcon", unreal.Image, big)
    panel.text("NameText", about, "", 26, pale, slot={"horizontal_alignment": CENTER, "padding": unreal.Margin(0, 14, 0, 8)}).set_editor_property("auto_wrap_text", True)
    panel.text("DescriptionText", about, "", 18, dim, bold=False, slot={"horizontal_alignment": FILL}).set_editor_property("auto_wrap_text", True)
    button = panel.add("ReadButton", unreal.Button, about, {"background_color": color(0.5, 0.3, 0.08), "is_focusable": False},
                       {"horizontal_alignment": CENTER, "padding": unreal.Margin(0, 22, 0, 0)})
    caption = panel.text("ReadText", button, "Прочети", 20, pale)
    caption.get_editor_property("slot").set_editor_property("padding", unreal.Margin(46, 6, 46, 6))
    panel.text("Help", rows, "Мишка: избор     E: прочети или вземи в ръка     I: затвори", 16, dim, bold=False, slot={"horizontal_alignment": CENTER})
    panel.finish()
    unreal.get_default_object(panel.bp.generated_class()).set_editor_property("item_slot_class", slot_class)
    save(panel.bp)


WARNING = ("Играта има мигащи светлини, искри, въртящи се сигнални лампи и резки звуци.\n\n"
           "При хора с фоточувствителна епилепсия те могат да предизвикат пристъп. Ако усетиш замайване, "
           "потрепване на очите или загуба на ориентация, спри веднага и потърси лекар.\n\n"
           "Мигането и тресенето могат да се намалят тук или по-късно от „Настройки“.")

CREDITS = (
    ("НЕРЕЙ", "Идея и дизайн: Борис Велинов\nРазработка: с помощта на Claude Code"),
    ("МОДЕЛИ И ТЕКСТУРИ, CC0", "Poly Haven (polyhaven.com)\nHuman Base Meshes: Blender Studio, „Hand - Realistic“ от Dan Ulrich"),
    ("РЪКАВИЦИТЕ, CC BY 4.0", "„military glove“ от alixor22 (sketchfab.com/alixor22), променени: цвят, форма, кости\nЛиценз: creativecommons.org/licenses/by/4.0"),
    ("ЗВУЦИ, CC0", "Записи от архива на USC, качени от Craig Smith в Internet Archive\n100 CC0 metal and wood SFX, OpenGameArt\nМузика на края: „Emotional Piano“ от Centurion_of_war, OpenGameArt"),
    ("ГЛАСЪТ НА КАПИТАНА", "Синтезиран глас „dimitar“ от проекта Piper"),
    ("ШРИФТОВЕ", "Roboto, Apache License 2.0\nBad Script, SIL Open Font License 1.1"),
    ("ЕНДЖИН", "„Нерей“ ползва Unreal® Engine. Unreal® е търговска марка или регистрирана търговска марка на Epic Games, Inc. "
               "в САЩ и другаде.\nUnreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. Всички права запазени."),
    ("", "Подводницата, екипажът и ЦЕРБЕР са измислени."))


def flat(r, g, b, a=1.0):
    """Плосък цвят за бутон, без заоблени ъгли."""
    return struct(unreal.SlateBrush, draw_as=unreal.SlateBrushDrawType.IMAGE, tint_color=unreal.SlateColor(color(r, g, b, a)))


def build_menu():
    """Предупреждение, главно меню, записи, настройки и автори. Редът на страниците е като в EMenuPage."""
    amber, pale, dim = (0.88, 0.58, 0.2), (0.93, 0.91, 0.85), (0.6, 0.59, 0.54)
    left = unreal.HorizontalAlignment.H_ALIGN_LEFT
    style = struct(unreal.ButtonStyle, normal=flat(0.05, 0.055, 0.055, 0.82), hovered=flat(0.42, 0.24, 0.05, 0.95), pressed=flat(0.6, 0.36, 0.08), disabled=flat(0.03, 0.03, 0.03, 0.5))

    def button(owner, name, parent, title, size=24, width=430, align=left, gap=10):
        """Бутон и текст в него. Връща текста."""
        box = owner.sized(f"{name}Size", parent, width, None, {"horizontal_alignment": align, "padding": unreal.Margin(0, 0, 0, gap)})
        one = owner.add(name, unreal.Button, box, {"widget_style": style})
        caption = owner.text(f"{name}Caption", one, title, size, pale, center=False)
        caption.get_editor_property("slot").set_editor_properties({"horizontal_alignment": left, "padding": unreal.Margin(22, 9, 22, 9)})
        return caption

    row = Widget("WBP_SaveRow", unreal.SaveRowWidget)
    size = row.sized("Size", None, 900)
    frame = row.add("RowButton", unreal.Button, size, {"widget_style": style})
    column = row.add("Column", unreal.VerticalBox, frame)
    column.get_editor_property("slot").set_editor_properties({"horizontal_alignment": left, "padding": unreal.Margin(22, 9, 22, 9)})
    row.text("TitleText", column, "", 23, pale, center=False)
    row.text("DetailsText", column, "", 18, dim, center=False, bold=False)
    row.finish()

    menu = Widget("WBP_Menu", unreal.MenuWidget)
    shade = menu.add("Shade", unreal.Border, None, {"brush_color": color(0, 0, 0, 1), "horizontal_alignment": FILL, "vertical_alignment": VFILL, "padding": unreal.Margin(0, 0, 0, 0)})
    pages = menu.add("Pages", unreal.WidgetSwitcher, shade)

    def page(name, title, width=1000):
        """Страница с голямо заглавие вляво. Връща колоната ѝ."""
        middle = menu.add(f"{name}Page", unreal.Border, pages, {"brush_color": color(0, 0, 0, 0), "horizontal_alignment": CENTER, "vertical_alignment": VCENTER})
        box = menu.sized(f"{name}Size", middle, width)
        column = menu.add(f"{name}Column", unreal.VerticalBox, box)
        menu.text(f"{name}Title", column, title, 44, amber, center=False, slot={"padding": unreal.Margin(0, 0, 0, 26)})
        return column

    column = page("Warning", "ПРЕДУПРЕЖДЕНИЕ")
    menu.text("WarningBody", column, WARNING, 25, pale, center=False, bold=False, slot={"padding": unreal.Margin(0, 0, 0, 40)}).set_editor_property("auto_wrap_text", True)
    button(menu, "WarningButton", column, "Разбрах", width=560)
    button(menu, "WarningCalmButton", column, "Разбрах, намали мигането", width=560)

    # Името е вляво, а вдясно се вижда корабът.
    side = menu.add("MainPage", unreal.Border, pages, {"brush_color": color(0, 0, 0, 0), "horizontal_alignment": left, "vertical_alignment": VCENTER, "padding": unreal.Margin(150, 0, 0, 0)})
    column = menu.add("MainColumn", unreal.VerticalBox, side)
    menu.text("GameTitle", column, "НЕРЕЙ", 118, pale, center=False)
    menu.text("GameSubtitle", column, "Ядрена подводница. Един оцелял. 60 минути.", 22, dim, center=False, bold=False, slot={"padding": unreal.Margin(6, 0, 0, 56)})
    for name, title in (("NewGameButton", "Нова игра"), ("ContinueButton", "Продължи"), ("SettingsButton", "Настройки"), ("CreditsButton", "Автори"), ("QuitButton", "Изход")):
        button(menu, name, column, title, 27)

    column = page("Saves", "ЗАПИСИ", 920)
    menu.text("SavesHelp", column, "Играта се записва сама след всяка загадка. Избери откъде да продължиш.", 20, dim, center=False, bold=False, slot={"padding": unreal.Margin(0, 0, 0, 20)})
    box = menu.sized("SavesBox", column, 920, 560)
    menu.add("SavesList", unreal.ScrollBox, box)
    button(menu, "SavesBackButton", column, "Назад", gap=0)

    column = page("Settings", "НАСТРОЙКИ", 1110)

    def setting(name, title):
        """Ред: вляво името, вдясно мястото за бутон или плъзгач."""
        line = menu.add(f"{name}Line", unreal.HorizontalBox, column, None, {"padding": unreal.Margin(0, 0, 0, 14)})
        label = menu.sized(f"{name}LabelSize", line, 500, None, {"vertical_alignment": VCENTER})
        menu.text(f"{name}Label", label, title, 24, pale, center=False, bold=False)
        return line

    def choice(name, title):
        line = setting(name, title)
        box = menu.sized(f"{name}ButtonSize", line, 600)
        one = menu.add(f"{name}Button", unreal.Button, box, {"widget_style": style})
        value = menu.text(f"{name}Text", one, "", 23, amber, center=False)
        value.get_editor_property("slot").set_editor_properties({"horizontal_alignment": left, "padding": unreal.Margin(22, 7, 22, 7)})

    def slider(name, title):
        line = setting(name, title)
        box = menu.sized(f"{name}SliderSize", line, 480, 44, {"vertical_alignment": VCENTER})
        menu.add(f"{name}Slider", unreal.Slider, box, {"slider_bar_color": color(0.2, 0.2, 0.19), "slider_handle_color": color(*amber), "step_size": 0.05})
        menu.text(f"{name}Text", line, "", 23, amber, center=False, slot={"vertical_alignment": VCENTER, "padding": unreal.Margin(24, 0, 0, 0)})

    choice("Graphics", "Графика")
    slider("Volume", "Сила на звука")
    slider("Mouse", "Скорост на мишката")
    choice("Subtitles", "Субтитри")
    choice("Calm", "Намалено мигане и тресене")
    button(menu, "SettingsBackButton", column, "Назад", gap=0)

    column = page("Credits", "АВТОРИ", 1100)
    for number, (title, text) in enumerate(CREDITS):
        if title:
            menu.text(f"Credit{number}Title", column, title, 17, amber, center=False)
        menu.text(f"Credit{number}Text", column, text, 20, pale, center=False, bold=False, slot={"padding": unreal.Margin(0, 2, 0, 18)}).set_editor_property("auto_wrap_text", True)
    button(menu, "CreditsBackButton", column, "Назад", gap=0)
    menu.finish()
    cdo = unreal.get_default_object(menu.bp.generated_class())
    cdo.set_editor_properties({"row_class": bp_class("WBP_SaveRow", "UI"), "ambience": asset("Audio/S_Rumble")})
    save(menu.bp)


def build_ui():
    remove_old_ui()

    label = Widget("WBP_Label", unreal.LabelWidget)
    back = label.add("Background", unreal.Border, None, {
        "horizontal_alignment": CENTER, "vertical_alignment": VCENTER, "padding": unreal.Margin(0, 0, 0, 0)})
    label.text("LabelText", back, "НАДПИС", 40, (0.02, 0.02, 0.02))
    label.finish()

    watch = Widget("WBP_Watch", unreal.WatchWidget)
    back = watch.add("Back", unreal.Border, None, {
        "brush_color": color(0.004, 0.008, 0.007), "horizontal_alignment": FILL, "vertical_alignment": VCENTER,
        "padding": unreal.Margin(10, 6, 10, 6)})
    column = watch.add("Column", unreal.VerticalBox, back)
    watch.text("TimeText", column, "60:00", 124, (1.0, 0.12, 0.05), slot={"horizontal_alignment": CENTER})
    message = watch.text("MessageText", column, "ЦЕРБЕР", 26, (1.0, 0.45, 0.1), slot={"horizontal_alignment": FILL})
    message.set_editor_property("auto_wrap_text", True)
    watch.finish()

    entry = Widget("WBP_ItemSlot", unreal.ItemSlotWidget)
    size = entry.sized("Size", None, 92, 92)
    frame = entry.add("Frame", unreal.Border, size, {"padding": unreal.Margin(3, 3, 3, 3), "horizontal_alignment": FILL, "vertical_alignment": VFILL})
    inner = entry.add("Inner", unreal.Border, frame, {
        "brush_color": color(0.013, 0.015, 0.016, 0.94), "padding": unreal.Margin(5, 5, 5, 5), "horizontal_alignment": FILL, "vertical_alignment": VFILL})
    layers = entry.add("Layers", unreal.Overlay, inner)
    entry.add("Icon", unreal.Image, layers, None, {"horizontal_alignment": FILL, "vertical_alignment": VFILL})
    entry.text("LabelText", layers, "", 15, (0.95, 0.93, 0.86), slot={
        "horizontal_alignment": unreal.HorizontalAlignment.H_ALIGN_RIGHT, "vertical_alignment": unreal.VerticalAlignment.V_ALIGN_BOTTOM})
    entry.finish()
    slot_class = bp_class("WBP_ItemSlot", "UI")

    hud = Widget("WBP_HUD", unreal.HUDWidget)
    canvas = hud.add("Canvas", unreal.CanvasPanel)
    canvas.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    hud.add("Crosshair", unreal.Image, canvas, {"color_and_opacity": color(1, 1, 1, 0.75)},
            anchored(0.5, 0.5, 0.5, 0.5, 0, 0, 4, 4, (0.5, 0.5)))
    shadow = {"shadow_offset": unreal.Vector2D(1.5, 1.5), "shadow_color_and_opacity": color(0, 0, 0, 0.9)}
    for name, x, y, size in (("PromptText", 0.5, 0.57, 22), ("HintText", 0.5, 0.08, 20)):
        hud.text(name, canvas, "", size, (0.95, 0.95, 0.9),
                 slot=anchored(x, y, x, y, align=(0.5, 0.5), auto=True)).set_editor_properties(shadow)
    hud.text("SubtitleText", canvas, "", 27, (0.97, 0.96, 0.9), slot=anchored(0.5, 0.8, 0.5, 0.8, align=(0.5, 0.5), auto=True)).set_editor_properties(shadow)
    hud.text("SaveText", canvas, "Играта е записана", 18, (0.88, 0.58, 0.2), bold=False,
             slot=anchored(1, 1, 1, 1, -46, -40, 0, 0, (1.0, 1.0), True)).set_editor_properties({**shadow, "render_opacity": 0.0})
    hud.add("ItemsBox", unreal.HorizontalBox, canvas, None, anchored(0.5, 1, 0.5, 1, 0, -30, 0, 0, (0.5, 1.0), True))
    hud.text("SelectedText", canvas, "", 17, (0.92, 0.9, 0.84),
             slot=anchored(0.5, 1, 0.5, 1, 0, -130, 0, 0, (0.5, 1.0), True)).set_editor_properties(shadow)
    # Клепачите покриват по половин екран и се свиват към ръба.
    for name, y0, y1, pivot in (("UpperEyelid", 0.0, 0.5, 0.0), ("LowerEyelid", 0.5, 1.0, 1.0)):
        hud.add(name, unreal.Image, canvas, {
            "color_and_opacity": color(0, 0, 0), "render_transform_pivot": unreal.Vector2D(0.5, pivot)},
            anchored(0, y0, 1, y1, 0, 0, 0, 0))
    hud.finish()
    unreal.get_default_object(hud.bp.generated_class()).set_editor_property("item_slot_class", slot_class)
    save(hud.bp)

    build_inventory(slot_class)

    document = Widget("WBP_Document", unreal.DocumentWidget)
    back = document.add("Back", unreal.Border, None, {
        "brush_color": color(0, 0, 0, 0.72), "horizontal_alignment": CENTER, "vertical_alignment": VCENTER})
    page = document.add("Page", unreal.Border, back, {
        "brush_color": color(0.62, 0.56, 0.42), "padding": unreal.Margin(70, 46, 70, 40)})
    column = document.add("Column", unreal.VerticalBox, page)
    document.text("TitleText", column, "Дневник", 34, (0.05, 0.04, 0.03), slot={"horizontal_alignment": CENTER})
    body = document.text("BodyText", column, "", 25, (0.05, 0.04, 0.03), center=False, bold=False,
                         slot={"padding": unreal.Margin(0, 26, 0, 30)})
    body.set_editor_property("wrap_text_at", 860.0)
    document.text("CloseText", column, "E: затвори", 18, (0.2, 0.16, 0.11), slot={"horizontal_alignment": CENTER})
    document.finish()

    screen = Widget("WBP_Screen", unreal.ScreenWidget)
    back = screen.add("Back", unreal.Border, None, {
        "brush_color": color(0, 0, 0, 0.88), "horizontal_alignment": CENTER, "vertical_alignment": VCENTER})
    column = screen.add("Column", unreal.VerticalBox, back)
    screen.text("TitleText", column, "Пауза", 64, (0.95, 0.93, 0.88), slot={"horizontal_alignment": CENTER})
    screen.text("BodyText", column, "", 28, (0.75, 0.73, 0.68), bold=False,
                slot={"horizontal_alignment": CENTER, "padding": unreal.Margin(0, 14, 0, 44)})
    for name, title in (("ResumeButton", "Продължи"), ("SavesButton", "Записи"), ("SettingsButton", "Настройки"), ("RestartButton", "Рестарт"),
                        ("MenuButton", "Главно меню"), ("QuitButton", "Изход")):
        box = screen.sized(f"{name}Size", column, 410, None, {"horizontal_alignment": CENTER, "padding": unreal.Margin(0, 7, 0, 7)})
        button = screen.add(name, unreal.Button, box, {"background_color": color(0.16, 0.17, 0.17)})
        caption = screen.text(f"{name}Text", button, title, 24)
        caption.get_editor_property("slot").set_editor_property("padding", unreal.Margin(20, 9, 20, 9))
    screen.finish()

    build_menu()
    build_ending()

    intro = Widget("WBP_Intro", unreal.IntroWidget)
    back = intro.add("Back", unreal.Border, None, {"brush_color": color(0, 0, 0, 1), "horizontal_alignment": FILL, "vertical_alignment": VFILL, "padding": unreal.Margin(0, 0, 0, 0)})
    canvas = intro.add("Canvas", unreal.CanvasPanel, back)
    intro.text("LineText", canvas, "", 36, (0.86, 0.84, 0.78), bold=False, slot=anchored(0.5, 0.5, 0.5, 0.5, align=(0.5, 0.5), auto=True))
    intro.text("SkipText", canvas, "Интервал: прескочи", 17, (0.34, 0.33, 0.31), bold=False, slot=anchored(0.5, 1, 0.5, 1, 0, -46, 0, 0, (0.5, 1.0), True))
    intro.finish()
    unreal.get_default_object(intro.bp.generated_class()).set_editor_property("sound", asset("Audio/S_Intro"))
    save(intro.bp)


def build_ending():
    """Краят: думи върху последната картина, резултат, автори и лицензи."""
    amber, pale, dim = (0.88, 0.58, 0.2), (0.93, 0.91, 0.85), (0.55, 0.54, 0.5)
    end = Widget("WBP_Ending", unreal.EndingWidget)
    shade = end.add("Shade", unreal.Border, None, {"brush_color": color(0, 0, 0, 0), "horizontal_alignment": FILL, "vertical_alignment": VFILL, "padding": unreal.Margin(0, 0, 0, 0)})
    canvas = end.add("Canvas", unreal.CanvasPanel, shade)
    shadow = {"shadow_offset": unreal.Vector2D(2, 2), "shadow_color_and_opacity": color(0, 0, 0, 0.85)}
    end.text("LineText", canvas, "", 44, pale, bold=False, slot=anchored(0.5, 0.5, 0.5, 0.5, align=(0.5, 0.5), auto=True)).set_editor_properties(shadow)
    box = end.add("ResultBox", unreal.VerticalBox, canvas, None, anchored(0.5, 0.45, 0.5, 0.45, align=(0.5, 0.5), auto=True))
    end.text("ResultTitle", box, "", 64, amber, slot={"horizontal_alignment": CENTER})
    end.text("ResultText", box, "", 28, pale, bold=False, slot={"horizontal_alignment": CENTER, "padding": unreal.Margin(0, 24, 0, 0)})
    roll = end.add("CreditsBox", unreal.VerticalBox, canvas, None, anchored(0.5, 0, 0.5, 0, align=(0.5, 0.0), auto=True))
    for number, (title, text) in enumerate(CREDITS):
        if title:
            end.text(f"Credit{number}Title", roll, title, 24 if number else 60, amber, slot={"horizontal_alignment": CENTER})
        line = end.text(f"Credit{number}Text", roll, text, 25, pale, bold=False, slot={"horizontal_alignment": CENTER, "padding": unreal.Margin(0, 6, 0, 54)})
        line.set_editor_property("wrap_text_at", 1100.0)
    end.text("SkipText", canvas, "Интервал: нататък", 17, dim, bold=False, slot=anchored(1, 1, 1, 1, -46, -40, 0, 0, (1.0, 1.0), True))
    end.finish()


# ---------------------------------------------------------------- Blueprints

def blueprint(name, parent):
    path = f"{ROOT}/Blueprints/{name}"
    if EAL.does_asset_exist(path):
        bp = unreal.load_asset(path)
    else:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", parent)
        bp = create(f"Blueprints/{name}", unreal.Blueprint, factory)
    return bp, unreal.get_default_object(bp.generated_class())


def bp_class(name, folder="Blueprints"):
    return unreal.load_object(None, f"{ROOT}/{folder}/{name}.{name}_C")


def finish_blueprint(bp):
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    save(bp)


def sounds(prefix):
    folder = os.path.join(SOURCE, "Audio")
    return [asset(f"Audio/{n[:-4]}") for n in sorted(os.listdir(folder)) if n.startswith(prefix)]


def shape_up(component, mesh, location=None):
    """Слага истински модел на част, която в C++ е прост куб."""
    component.set_static_mesh(asset(f"Models/{mesh}"))
    component.set_editor_property("override_materials", [])
    component.set_editor_property("relative_scale3d", unreal.Vector(1, 1, 1))
    if location:
        component.set_editor_property("relative_location", unreal.Vector(*location))


def build_radio_blueprints():
    """Загадка 4: модели от radio.py върху частите от C++."""
    def hide(component):
        component.set_static_mesh(None)
        component.set_editor_property("override_materials", [])

    def straight(component, mesh, location=None):
        shape_up(component, mesh, location)
        component.set_editor_property("relative_rotation", unreal.Rotator(0, 0, 0))

    screen = asset("Materials/M_Screen")
    bp, cdo = blueprint("BP_CerberusTerminal", unreal.CerberusTerminal)
    cdo.set_editor_properties({"button_sound": asset("Audio/S_Terminal_Key"), "wrong_sound": asset("Audio/S_Wrong"), "open_sound": asset("Audio/S_Terminal_Ok")})
    shape_up(cdo.get_editor_property("body"), "SM_Terminal", (0, 0, 0))
    shape_up(cdo.get_editor_property("lamp"), "SM_Safe_Lamp", (14.2, -22, -4))
    cdo.get_editor_property("display").set_material(0, screen)
    for button in cdo.get_editor_property("buttons"):
        shape_up(button, "SM_Safe_Button")
    for caption in cdo.get_editor_property("button_labels"):
        caption.set_editor_properties({"text_color": color(0.75, 0.74, 0.68), "back_color": color(0.018, 0.018, 0.018)})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_TapeRecorder", unreal.TapeRecorder)
    lines = list(cdo.get_editor_property("lines"))
    for i, line in enumerate(lines, 1):
        line.set_editor_property("sound", asset(f"Audio/S_Captain_{i}"))
    second = list(cdo.get_editor_property("second_lines"))
    for i, line in enumerate(second, 1):
        line.set_editor_property("sound", asset(f"Audio/S_Captain_B_{i}"))
    cdo.set_editor_properties({
        "second_lines": second, "second_item": asset("Items/DA_Tape_2"),
        "lines": lines, "tape_item": asset("Items/DA_Tape"), "dot_sound": asset("Audio/S_Morse_Dot"), "dash_sound": asset("Audio/S_Morse_Dash"),
        "button_sound": asset("Audio/S_Tape_Key"), "knob_sound": asset("Audio/S_Knob"), "tape_sound": asset("Audio/S_Tape_Insert")})
    cdo.get_editor_property("noise").set_editor_property("sound", asset("Audio/S_Tape_Noise"))
    straight(cdo.get_editor_property("body"), "SM_Recorder", (0, 0, 0))
    straight(cdo.get_editor_property("tape_path"), "SM_Recorder_Tape", (0, 0, 0))
    for part, mesh in zip(cdo.get_editor_property("reels"), ("SM_Reel_Full", "SM_Reel_Low")):
        straight(part, mesh)
    for part in cdo.get_editor_property("spindles"):
        straight(part, "SM_Recorder_Spindle")
    straight(cdo.get_editor_property("play_button"), "SM_Recorder_Button")
    straight(cdo.get_editor_property("knob"), "SM_Recorder_Knob", (0, 0, 0))
    hide(cdo.get_editor_property("knob_pointer"))
    straight(cdo.get_editor_property("lamp"), "SM_Pilot_Glass", (21.7, 4.5, 10))
    # Надписите са нарисувани върху панела.
    for caption in cdo.get_editor_property("labels"):
        caption.set_editor_property("visible", False)
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_RadioStation", unreal.RadioStation)
    cdo.set_editor_property("static_sound", asset("Audio/S_Radio_Static"))
    shape_up(cdo.get_editor_property("body"), "SM_Radio_Set", (0, 0, 0))
    cdo.get_editor_property("display").set_material(0, screen)
    finish_blueprint(bp)


def build_lock_blueprint():
    """Ключалката на реактора: модели от access.py върху частите от C++."""
    bp, cdo = blueprint("BP_ReactorLock", unreal.ReactorLock)
    cdo.set_editor_properties({"card_item": asset("Items/DA_ReactorCard"), "key_sound": asset("Audio/S_Terminal_Key"), "card_sound": asset("Audio/S_Terminal_Ok"),
                               "wrong_sound": asset("Audio/S_Wrong"), "open_sound": asset("Audio/S_Terminal_Ok")})
    shape_up(cdo.get_editor_property("body"), "SM_Reactor_Lock", (0, 0, 0))
    shape_up(cdo.get_editor_property("reader"), "SM_Reactor_Lock_Reader")
    shape_up(cdo.get_editor_property("lamp"), "SM_Pilot_Glass")
    for key in cdo.get_editor_property("keys"):
        shape_up(key, "SM_Reactor_Lock_Key")
    # Буквите светят слабо: в ракетния отсек още няма ток.
    for screen in [cdo.get_editor_property("display"), *cdo.get_editor_property("key_labels")]:
        screen.set_material(0, asset("Materials/M_Screen"))
    finish_blueprint(bp)


def build_reactor_blueprint():
    """Загадка 5: модели от reactor.py върху частите от C++."""
    bp, cdo = blueprint("BP_ReactorConsole", unreal.ReactorConsole)
    cdo.set_editor_properties({"lever_sounds": sounds("S_Reactor_Lever"), "warning_sound": asset("Audio/S_Reactor_Warning"), "shutdown_sound": asset("Audio/S_Reactor_Shutdown"),
                               "power_sound": asset("Audio/S_Reactor_Power")})
    cdo.get_editor_property("hum").set_editor_property("sound", asset("Audio/S_Reactor_Hum"))
    cdo.get_editor_property("pumps").set_editor_property("sound", asset("Audio/S_Reactor_Pumps"))
    shape_up(cdo.get_editor_property("core"), "SM_Reactor_Core")
    shape_up(cdo.get_editor_property("body"), "SM_Reactor_Console", (0, 0, 0))
    for part, name in zip(cdo.get_editor_property("dials"), reactor.DIALS):
        shape_up(part, f"SM_Reactor_Dial_{name.title()}")
    for part in cdo.get_editor_property("needles"):
        shape_up(part, "SM_Reactor_Needle")
    for part in cdo.get_editor_property("lamps"):
        shape_up(part, "SM_Pilot_Glass")
    for part in cdo.get_editor_property("lever_arms"):
        shape_up(part, "SM_Reactor_Lever", (0, 0, 0))
    # Табелите са нарисувани върху пулта.
    for caption in cdo.get_editor_property("plates"):
        caption.set_editor_property("visible", False)
    for screen in [cdo.get_editor_property("display"), *cdo.get_editor_property("counters")]:
        screen.set_material(0, asset("Materials/M_Screen"))
    finish_blueprint(bp)


def build_missile_blueprint():
    """Загадка 6: модели от missile.py върху частите от C++, и въздухът на отсека."""
    bp, cdo = blueprint("BP_MissileConsole", unreal.MissileConsole)
    cdo.set_editor_properties({
        "key_items": [asset("Items/DA_Key_1"), asset("Items/DA_Key_2")], "button_sound": asset("Audio/S_Terminal_Key"), "wrong_sound": asset("Audio/S_Wrong"), "open_sound": asset("Audio/S_Terminal_Ok"),
        "key_in_sound": asset("Audio/S_Launch_Key_In"), "key_turn_sound": asset("Audio/S_Launch_Key"), "key_back_sound": asset("Audio/S_Launch_Key_Back"), "guard_sound": asset("Audio/S_Launch_Guard"),
        "switch_sound": asset("Audio/S_Launch_Switch"), "strap_sound": asset("Audio/S_Launch_Strap"), "screwdriver_sound": asset("Audio/S_Launch_Driver"),
        "spring_sound": asset("Audio/S_Launch_Spring"), "cancel_sound": asset("Audio/S_Launch_Cancel")})
    cdo.get_editor_property("alarm").set_editor_property("sound", asset("Audio/S_Launch_Alarm"))
    shape_up(cdo.get_editor_property("body"), "SM_Launch_Console", (0, 0, 0))
    for parts, mesh in (("handles", "Handle"), ("key_parts", "Key"), ("switches", "Switch")):
        for part in cdo.get_editor_property(parts):
            shape_up(part, f"SM_Launch_{mesh}", (0, 0, 0))
    for part in cdo.get_editor_property("guards"):
        shape_up(part, "SM_Launch_Guard")
    for part, name in zip(cdo.get_editor_property("holder_parts"), ("Strap", "Driver", "Spring")):
        shape_up(part, f"SM_Launch_{name}")
    for part in [cdo.get_editor_property("lamp"), *cdo.get_editor_property("lock_lamps"), *cdo.get_editor_property("switch_lamps")]:
        shape_up(part, "SM_Pilot_Glass")
    for button in cdo.get_editor_property("buttons"):
        shape_up(button, "SM_Safe_Button")
    for caption in cdo.get_editor_property("button_labels"):
        caption.set_editor_properties({"text_color": color(0.75, 0.74, 0.68), "back_color": color(0.018, 0.018, 0.018)})
    for screen in (cdo.get_editor_property("display"), cdo.get_editor_property("status_screen")):
        screen.set_material(0, asset("Materials/M_Screen"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_MissileHall", unreal.MissileHall)
    cdo.set_editor_property("echo", asset("Audio/RE_Missile"))
    cdo.get_editor_property("hum").set_editor_property("sound", asset("Audio/S_Missile_Hum"))
    cdo.get_editor_property("mist").set_material(0, asset("Materials/M_Smoke"))
    finish_blueprint(bp)


def build_ballast_blueprints():
    """Загадка 7: моделите от ballast.py върху частите от C++, екранът с камерите, сцената отвън, стълбите, капките и прозорчетата на шахтите."""
    bp, cdo = blueprint("BP_BallastConsole", unreal.BallastConsole)
    cdo.set_editor_properties({
        "button_sound": asset("Audio/S_Ballast_Button"), "lever_sound": asset("Audio/S_Ballast_Lever"), "pull_sound": asset("Audio/S_Ballast_Pull"), "release_sound": asset("Audio/S_Ballast_Release"),
        "wrong_sound": asset("Audio/S_Wrong"), "hatch_sound": asset("Audio/S_Ballast_Hatch"), "air_sound": asset("Audio/S_Ballast_Air"), "impact_sound": asset("Audio/S_Ballast_Impact"),
        "emergency_sound": asset("Audio/S_Ballast_Emergency"), "done_sound": asset("Audio/S_Ballast_Done"), "creak_sounds": sounds("S_Ballast_Creak")})
    cdo.get_editor_property("pump_loop").set_editor_property("sound", asset("Audio/S_Ballast_Pump"))
    cdo.get_editor_property("water_loop").set_editor_property("sound", asset("Audio/S_Ballast_Water"))
    shape_up(cdo.get_editor_property("body"), "SM_Ballast_Console", (0, 0, 0))
    shape_up(cdo.get_editor_property("tilt_dial"), "SM_Ballast_Dial")
    shape_up(cdo.get_editor_property("release_lever"), "SM_Ballast_Release", (0, 0, 0))
    for part in cdo.get_editor_property("pump_levers"):
        shape_up(part, "SM_Ballast_Pump", (0, 0, 0))
    for part in [cdo.get_editor_property("tilt_point"), *cdo.get_editor_property("missile_lamps")]:
        shape_up(part, "SM_Pilot_Glass")
    for part in cdo.get_editor_property("missile_buttons"):
        shape_up(part, "SM_Ballast_Button")
    shape_up(cdo.get_editor_property("camera_button"), "SM_Ballast_Camera_Button")
    # Номерата на бутоните остават, другите табели са нарисувани по пулта.
    for k, plate_label in enumerate(cdo.get_editor_property("plates")):
        plate_label.set_editor_properties({"text_color": color(0.75, 0.74, 0.68), "back_color": color(0.018, 0.018, 0.018)} if k < 4 else {"visible": False})
    for screen in [cdo.get_editor_property("status_screen"), cdo.get_editor_property("tilt_screen"), *cdo.get_editor_property("pump_screens")]:
        screen.set_material(0, asset("Materials/M_Screen"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_CameraScreen", unreal.CameraScreen)
    cdo.get_editor_property("glass").set_static_mesh(asset("Models/SM_Camera_Screen"))
    for name in ("name_label", "date_label", "depth_label", "speed_label"):
        cdo.get_editor_property(name).set_material(0, asset("Materials/M_Screen"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_OuterSea", unreal.OuterSea)
    cdo.get_editor_property("seabed").set_static_mesh(asset("Models/SM_Outer_Seabed"))
    cdo.get_editor_property("hull_shape").set_static_mesh(asset("Models/SM_Outer_Hull"))
    for part, mesh in (("sea_floor", "SM_Sea_Floor"), ("propeller", "SM_Outer_Propeller"), ("tail", "SM_Outer_Tail"), ("rudder", "SM_Outer_Rudder")):
        cdo.get_editor_property(part).set_static_mesh(asset(f"Models/{mesh}"))
    for k, part in enumerate(cdo.get_editor_property("cliffs")):
        part.set_static_mesh(asset(f"Models/SM_Sea_Cliff_{k + 1}"))
    for parts, mesh in (("lids", "Lid"), ("missiles", "Missile")):
        for part in cdo.get_editor_property(parts):
            part.set_static_mesh(asset(f"Models/SM_Outer_{mesh}"))
    for part in cdo.get_editor_property("hull_lamps"):
        shape_up(part, "SM_Outer_Lamp")
    cdo.get_editor_property("detail").set_static_mesh(asset("Models/SM_Outer_Detail"))
    for name, look in (("snow", "M_SeaSpeck"), ("bubbles", "M_SeaSpeck"), ("silt", "M_SeaParticle"), ("wake", "MI_WakeBubble")):
        cdo.get_editor_property(name).set_material(0, asset(f"Materials/{look}"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_DripArea", unreal.DripArea)
    cdo.get_editor_property("drips").set_material(0, asset("Materials/M_Drop"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_ShaftGauge", unreal.ShaftGauge)
    cdo.get_editor_property("fill").set_static_mesh(asset("Models/SM_Shaft_Fill"))
    cdo.get_editor_property("label").set_material(0, asset("Materials/M_Screen"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_Ladder", unreal.Ladder)
    cdo.set_editor_property("step_sounds", sounds("S_Step"))
    finish_blueprint(bp)


def build_bridge_blueprints():
    """Загадка 8: моделите от bridge.py върху частите от C++ и звуците на мостика."""
    bp, cdo = blueprint("BP_HelmConsole", unreal.HelmConsole)
    cdo.set_editor_properties({
        "button_sound": asset("Audio/S_Ballast_Button"), "lever_sound": asset("Audio/S_Helm_Telegraph"), "wheel_sound": asset("Audio/S_Helm_Wheel"), "wrong_sound": asset("Audio/S_Wrong"),
        "ping_sound": asset("Audio/S_Helm_Ping"), "hit_sound": asset("Audio/S_Helm_Hit"), "lock_sound": asset("Audio/S_Helm_Lock"), "warning_sound": asset("Audio/S_Ballast_Emergency"),
        "done_sound": asset("Audio/S_Ballast_Done"), "creak_sounds": sounds("S_Ballast_Creak")})
    cdo.get_editor_property("engine_loop").set_editor_property("sound", asset("Audio/S_Helm_Engine"))
    cdo.get_editor_property("flow_loop").set_editor_property("sound", asset("Audio/S_Helm_Flow"))
    shape_up(cdo.get_editor_property("desk"), "SM_Helm_Console", (0, 0, 0))
    # Всичко е в един модел: останалите прости части от C++ не трябват.
    spare = [cdo.get_editor_property("back"), *list(cdo.get_editor_property("wheel_parts"))[1:]]
    for part in spare:
        part.set_static_mesh(None)
        part.set_editor_property("override_materials", [])
    shape_up(cdo.get_editor_property("wheel_parts")[0], "SM_Helm_Wheel", (0, 0, 0))
    shape_up(cdo.get_editor_property("speed_lever"), "SM_Ballast_Pump", (0, 0, 0))
    shape_up(cdo.get_editor_property("lock_lever"), "SM_Ballast_Release", (0, 0, 0))
    shape_up(cdo.get_editor_property("camera_button"), "SM_Ballast_Camera_Button")
    # Табелите са нарисувани по пулта.
    for plate_label in cdo.get_editor_property("plates"):
        plate_label.set_editor_property("visible", False)
    # Стъклото е същото като на камерите, но квадратно.
    glass = cdo.get_editor_property("sonar_glass")
    glass.set_static_mesh(asset("Models/SM_Camera_Screen"))
    glass.set_material(0, asset("Materials/M_Screen"))
    glass.set_editor_property("relative_scale3d", unreal.Vector(1, 72 / 128, 1))
    for name in ("distance_screen", "speed_screen", "wheel_screen", "status_screen"):
        cdo.get_editor_property(name).set_material(0, asset("Materials/M_Screen"))
    finish_blueprint(bp)


def build_tower_blueprints():
    """Загадка 9: моделите от tower.py върху частите от C++, звуците, илюминаторът и океанът."""
    def paint(parts, look):
        for part in parts if hasattr(parts, "__iter__") else [parts]:
            part.set_material(0, asset(f"Materials/{look}"))

    def put(component, mesh, location=None):
        """Истинският модел е вече с правилната посока и размер."""
        shape_up(component, mesh, location)
        component.set_editor_property("relative_rotation", unreal.Rotator(0, 0, 0))

    def hide(parts):
        for part in parts:
            part.set_static_mesh(None)
            part.set_editor_property("override_materials", [])

    captions = {"text_color": color(0.75, 0.74, 0.68), "back_color": color(0.018, 0.018, 0.018)}
    bp, cdo = blueprint("BP_PlanTable", unreal.PlanTable)
    cdo.set_editor_properties({"first_item": asset("Items/DA_Plan_1"), "second_item": asset("Items/DA_Plan_2"), "sheet_sound": asset("Audio/S_Knob"), "match_sound": asset("Audio/S_Terminal_Ok")})
    put(cdo.get_editor_property("board"), "SM_Plan_Board", (0, 0, 0))
    paint(cdo.get_editor_property("light"), "MI_LightBoard")
    for number, part in enumerate(cdo.get_editor_property("sheets"), 1):
        part.set_static_mesh(asset(f"Models/SM_Plan_{number}"))
        part.set_editor_property("override_materials", [])
        part.set_material(0, asset(f"Materials/MI_Plan{number}_Board"))
        part.set_editor_property("relative_scale3d", unreal.Vector(1, 1.9, 1.9))
    for part, y in ((cdo.get_editor_property("turn_button"), 13), (cdo.get_editor_property("flip_button"), -13)):
        put(part, "SM_Plan_Button", (4.6, y, -34))
    for k, caption in enumerate(cdo.get_editor_property("plates")):
        spot = caption.get_editor_property("relative_location")
        caption.set_editor_properties({**captions, "relative_location": unreal.Vector(3.6 if k else 1.2, spot.y, -41.4 if k else 34)})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_TowerHatch", unreal.TowerHatch)
    cdo.set_editor_properties({"blocked_sound": asset("Audio/S_Tower_Blocked"), "open_sound": asset("Audio/S_Tower_Open"), "valve_sound": asset("Audio/S_Valve_1"), "equal_sound": asset("Audio/S_Steam_Stop")})
    put(cdo.get_editor_property("ring"), "SM_Tower_Hatch_Frame", (0, 0, 0))
    put(cdo.get_editor_property("lid"), "SM_Tower_Hatch_Lid", (0, -32, 0))
    put(cdo.get_editor_property("inner_lid"), "SM_Tower_Hatch_Inner", (-4, 29, 0))
    for parts, mesh in (("wheel_parts", "SM_Tower_Hatch_Wheel"), ("valve_parts", "SM_Tower_Valve")):
        wheel = list(cdo.get_editor_property(parts))
        put(wheel[0], mesh, (0, 0, 0))
        hide(wheel[1:])
    cdo.get_editor_property("number_plate").set_editor_properties(captions)
    cdo.get_editor_property("status_plate").set_material(0, asset("Materials/M_Screen"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_EscapeCapsule", unreal.EscapeCapsule)
    cdo.set_editor_properties({
        "proof_items": [asset("Items/DA_Logbook"), asset("Items/DA_Telegram")], "button_sound": asset("Audio/S_Terminal_Key"), "wrong_sound": asset("Audio/S_Wrong"), "open_sound": asset("Audio/S_Terminal_Ok"),
        "belt_sound": asset("Audio/S_Escape_Belt"), "buckle_sound": asset("Audio/S_Escape_Buckle"), "lever_sound": asset("Audio/S_Helm_Lock"), "clamp_sound": asset("Audio/S_Escape_Clamp"), "boost_sound": asset("Audio/S_Escape_Boost"),
        "bubble_sound": asset("Audio/S_Escape_Bubbles"), "shock_sound": asset("Audio/S_Escape_Shock"), "second_shock_sound": asset("Audio/S_Escape_Shock_2"), "crack_sound": asset("Audio/S_Escape_Crack"),
        "splash_sound": asset("Audio/S_Escape_Splash"), "radio_sound": asset("Audio/S_Escape_Radio"), "voice_sound": asset("Audio/S_Radio_Voice"), "tick_sound": asset("Audio/S_Escape_Tick"), "creak_sounds": sounds("S_Creak")})
    for loop, name in (("breath_loop", "Breath"), ("water_loop", "Water"), ("ocean_loop", "Ocean")):
        cdo.get_editor_property(loop).set_editor_property("sound", asset(f"Audio/S_Escape_{name}"))
    cdo.get_editor_property("shell").set_static_mesh(asset("Models/SM_Capsule_Shell"))
    cdo.get_editor_property("services").set_static_mesh(asset("Models/SM_Capsule_Services"))
    paint(cdo.get_editor_property("window"), "M_Porthole")
    glass = cdo.get_editor_property("glass")
    shape_up(glass, "SM_Capsule_Glass")
    cracked = list(cdo.get_editor_property("cracks"))
    shape_up(cracked[0], "SM_Capsule_Cracks")
    # Нулата на пукнатината е в средата на стъклото, малко зад лицето му.
    spot = glass.get_editor_property("relative_location")
    cracked[0].set_editor_properties({"relative_location": unreal.Vector(spot.x + 2.4, spot.y, spot.z - 2.4), "relative_rotation": glass.get_editor_property("relative_rotation")})
    hide(cracked[1:])
    put(cdo.get_editor_property("terminal_body"), "SM_Capsule_Terminal", (0, 0, 0))
    chairs = list(cdo.get_editor_property("seats"))
    for k in range(0, len(chairs), 2):
        place = chairs[k].get_editor_property("relative_location")
        shape_up(chairs[k], "SM_Capsule_Seat", (place.x, place.y, 0))
    hide(chairs[1::2])
    for part in cdo.get_editor_property("loose_belts"):
        shape_up(part, "SM_Capsule_Belts_Loose")
    for part, side in zip(cdo.get_editor_property("belts"), ("Left", "Right")):
        shape_up(part, f"SM_Capsule_Belt_{side}")
    lever = cdo.get_editor_property("lever_pivot").get_editor_property("relative_location")
    put(cdo.get_editor_property("lever_box"), "SM_Capsule_Release", (lever.x, lever.y, lever.z))
    put(cdo.get_editor_property("lever"), "SM_Capsule_Release_Lever", (0, 0, 0))
    shape_up(cdo.get_editor_property("lamp"), "SM_Safe_Lamp", (5.8, -18.5, 0))
    for button in cdo.get_editor_property("buttons"):
        shape_up(button, "SM_Safe_Button")
    cdo.get_editor_property("display").set_material(0, asset("Materials/M_Screen"))
    for caption in cdo.get_editor_property("button_labels"):
        caption.set_editor_properties(captions)
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_SeaSurface", unreal.SeaSurface)
    paint(cdo.get_editor_property("sky"), "M_Dawn")
    finish_blueprint(bp)


def build_blueprints():
    bp, cdo = blueprint("BP_NereyCharacter", unreal.NereyCharacter)
    cdo.set_editor_properties({"flashlight_sound": asset("Audio/S_Switch"), "step_sounds": sounds("S_Step"), "soft_step_sounds": sounds("S_Soft")})
    cdo.get_editor_property("watch").set_editor_properties({
        "screen_class": bp_class("WBP_Watch", "UI"), "parts": [asset("Models/SM_Arm"), asset("Models/SM_Watch")],
        "grip_hands": [asset(f"Models/SM_Grip_{k}") for k in range(4)], "grip_sleeve": asset("Models/SM_Grip_Sleeve"), "point_hand": asset("Models/SM_Grip_Point"),
        "glove_mesh": asset("Models/SK_Arm"), "glove_watch": asset("Models/SM_Watch_Wide")})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_NereyPlayerController", unreal.NereyPlayerController)
    cdo.set_editor_properties({"hud_class": bp_class("WBP_HUD", "UI"), "screen_class": bp_class("WBP_Screen", "UI"),
                               "document_class": bp_class("WBP_Document", "UI"), "inventory_class": bp_class("WBP_Inventory", "UI"), "intro_class": bp_class("WBP_Intro", "UI"), "menu_class": bp_class("WBP_Menu", "UI"),
                               "ending_class": bp_class("WBP_Ending", "UI"), "blast_sound": asset("Audio/S_Escape_Shock"), "ending_music": asset("Audio/S_End_Music")})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_NereyGameMode", unreal.NereyGameMode)
    cdo.set_editor_properties({
        "default_pawn_class": bp_class("BP_NereyCharacter"),
        "player_controller_class": bp_class("BP_NereyPlayerController")})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_ItemPickup", unreal.ItemPickup)
    cdo.set_editor_property("pickup_sound", asset("Audio/S_Pickup"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_FusePanel", unreal.FusePanel)
    cdo.set_editor_properties({
        "fuse_sound": asset("Audio/S_Fuse"), "lever_sound": asset("Audio/S_Lever"), "spark_sound": asset("Audio/S_Spark"),
        "power_sound": asset("Audio/S_PowerUp")})
    shape_up(cdo.get_editor_property("cabinet"), "SM_Fuse_Panel", (0, 0, 0))
    for socket in cdo.get_editor_property("sockets"):
        shape_up(socket, "SM_Fuse_Socket")
    shape_up(cdo.get_editor_property("lever"), "SM_Fuse_Lever", (0, 0, 0))
    cdo.get_editor_property("sparks").set_material(0, asset("Materials/M_Spark"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_CodeSafe", unreal.CodeSafe)
    cdo.set_editor_properties({
        "button_sound": asset("Audio/S_Switch"), "wrong_sound": asset("Audio/S_Wrong"), "open_sound": asset("Audio/S_Locker")})
    # Корпусът е един модел, останалите четири кутии от C++ не трябват.
    body = cdo.get_editor_property("body")
    shape_up(body[0], "SM_Safe_Body", (0, 0, 0))
    for part in list(body)[1:]:
        part.set_static_mesh(None)
        part.set_editor_property("override_materials", [])
    shape_up(cdo.get_editor_property("door"), "SM_Safe_Door", (0, 0, 0))
    for button in cdo.get_editor_property("buttons"):
        shape_up(button, "SM_Safe_Button")
    for caption in cdo.get_editor_property("button_labels"):
        caption.set_editor_properties({"text_color": color(0.75, 0.74, 0.68), "back_color": color(0.018, 0.018, 0.018)})
    shape_up(cdo.get_editor_property("lamp"), "SM_Safe_Lamp", (4.3, -46, 17))
    cdo.get_editor_property("display").set_editor_property("relative_location", unreal.Vector(4.85, -22, 17))
    finish_blueprint(bp)

    build_radio_blueprints()
    build_reactor_blueprint()
    build_lock_blueprint()
    build_missile_blueprint()
    build_ballast_blueprints()
    build_bridge_blueprints()
    build_tower_blueprints()

    bp, cdo = blueprint("BP_Lamp", unreal.NereyLamp)
    shape_up(cdo.get_editor_property("glass"), "SM_Ceiling_Lamp_Glass")
    shape_up(cdo.get_editor_property("housing"), "SM_Ceiling_Lamp")
    cdo.get_editor_property("light").set_editor_properties({
        "relative_location": unreal.Vector(0, 0, -24), "relative_rotation": unreal.Rotator(0, 0, 0), "source_length": 100.0, "source_radius": 3.0})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_CabinLamp", unreal.NereyLamp)
    cdo.set_editor_properties({"color": color(1.0, 0.85, 0.66), "intensity": 11.0, "glass_glow": 7.0})
    shape_up(cdo.get_editor_property("glass"), "SM_Cabin_Lamp_Glass")
    shape_up(cdo.get_editor_property("housing"), "SM_Cabin_Lamp")
    cdo.get_editor_property("light").set_editor_properties({"relative_location": unreal.Vector(0, 0, -17), "source_radius": 11.0})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_Beacon", unreal.NereyLamp)
    cdo.set_editor_properties({
        "emergency": True, "color": color(1.0, 0.03, 0.016), "intensity": 7.0, "glass_glow": 60.0, "beam_intensity": 220.0, "spin_speed": 0.42})
    shape_up(cdo.get_editor_property("glass"), "SM_Beacon_Rotor")
    shape_up(cdo.get_editor_property("housing"), "SM_Beacon")
    shape_up(cdo.get_editor_property("cover"), "SM_Beacon_Dome")
    cdo.get_editor_property("light").set_editor_property("relative_location", unreal.Vector(0, 0, -26))
    cdo.get_editor_property("beam").set_editor_properties({
        "relative_location": unreal.Vector(2, 0, -11), "relative_rotation": unreal.Rotator(roll=0, pitch=-16, yaw=0),
        "volumetric_scattering_intensity": 0.55})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_Pilot", unreal.NereyLamp)
    cdo.set_editor_properties({"intensity": 0.05, "glass_glow": 9.0})
    shape_up(cdo.get_editor_property("glass"), "SM_Pilot_Glass")
    cdo.get_editor_property("light").set_editor_properties({
        "relative_location": unreal.Vector(5, 0, 0), "attenuation_radius": 60.0, "source_radius": 0.5, "cast_shadows": False})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_HingedDoor", unreal.HingedDoor)
    cdo.set_editor_property("open_sound", asset("Audio/S_Door"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_AlarmSpeaker", unreal.AlarmSpeaker)
    cdo.get_editor_property("audio").set_editor_property("sound", asset("Audio/S_Alarm"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_SparkSource", unreal.SparkSource)
    cdo.set_editor_property("sounds", sounds("S_Crackle"))
    cdo.get_editor_property("sparks").set_material(0, asset("Materials/M_Spark"))
    cdo.get_editor_property("smoke").set_material(0, asset("Materials/M_Smoke"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_SteamValves", unreal.SteamValves)
    cdo.set_editor_properties({"turn_sounds": sounds("S_Valve_1") + sounds("S_Valve_2") + sounds("S_Valve_3"), "jam_sound": asset("Audio/S_Valve_Jam"),
                               "burst_sound": asset("Audio/S_Steam_Burst")})
    for part, mesh in (("station", "SM_Steam_Station"), ("glass", "SM_Steam_Gauge_Glass"), ("needle", "SM_Steam_Needle")):
        shape_up(cdo.get_editor_property(part), mesh)
    for part in cdo.get_editor_property("wheels"):
        shape_up(part, "SM_Steam_Wheel")
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_SteamLeak", unreal.SteamLeak)
    cdo.set_editor_property("stop_sound", asset("Audio/S_Steam_Stop"))
    for steam in ("curtain", "jet", "burst"):
        cdo.get_editor_property(steam).set_material(0, asset("Materials/M_Steam"))
    cdo.get_editor_property("drips").set_material(0, asset("Materials/M_Drop"))
    cdo.get_editor_property("hiss").set_editor_property("sound", asset("Audio/S_Steam"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_Atmosphere", unreal.NereyAtmosphere)
    cdo.set_editor_properties({"creak_sounds": sounds("S_Creak"), "reverb": asset("Audio/RE_Compartment")})
    cdo.get_editor_property("rumble").set_editor_property("sound", asset("Audio/S_Rumble"))
    cdo.get_editor_property("hum").set_editor_property("sound", asset("Audio/S_Hum"))
    cdo.get_editor_property("fog").set_editor_properties({
        "fog_height_falloff": 0.001, "fog_max_opacity": 1.0, "fog_inscattering_luminance": color(0, 0, 0), "enable_volumetric_fog": True, "volumetric_fog_distance": 1400.0,
        "volumetric_fog_scattering_distribution": 0.45, "volumetric_fog_extinction_scale": 1.0})
    finish_blueprint(bp)


# ---------------------------------------------------------------- Нивото
# Подредбата е в docs/LAYOUT.md: +X е към носа, +Y е десният борд, Z = 0 е подът на средната палуба.
# Електроотсекът (Tools/models/room.py) е направен със своя нула: X от 0 до 700, Y от -200 до 200. Мести го ELECTRICAL.

ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def vec(v):
    return unreal.Vector(*v)


ELECTRICAL = (-420, 0, -300)
SHIFT = [0, 0, 0]


@contextmanager
def moved(offset):
    """Всичко, сложено вътре, се мести с offset."""
    before = SHIFT[:]
    SHIFT[:] = offset
    try:
        yield
    finally:
        SHIFT[:] = before


def place(actor_class, label, location, rotation=(0, 0, 0), folder="Gameplay"):
    pitch, yaw, roll = rotation
    actor = ACTORS.spawn_actor_from_class(actor_class, vec([a + b for a, b in zip(location, SHIFT)]), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


def model(name, location=(0, 0, 0), rotation=(0, 0, 0), folder="Room", solid=True, scale=1.0, label=None):
    actor = place(unreal.StaticMeshActor, label or name, location, rotation, folder)
    component = actor.static_mesh_component
    component.set_static_mesh(asset(f"Models/{name}"))
    if not solid:
        component.set_collision_profile_name("NoCollision")
    if scale != 1.0:
        actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    return actor


def lamp(blueprint_name, label, location, rotation=(0, 0, 0), **props):
    actor = place(bp_class(blueprint_name), label, location, rotation, "Lights")
    if props:
        actor.set_editor_properties(props)
    return actor


def door(label, hinge, leaf_model, yaw=0, leaf=(0, 0, 0), **props):
    """leaf: крилото спрямо пантата. Дебелите врати имат панта пред касата, за да излизат изцяло от нея."""
    actor = place(bp_class("BP_HingedDoor"), label, hinge, (0, yaw, 0))
    shape_up(actor.get_editor_property("leaf"), leaf_model, leaf)
    actor.set_editor_properties(props)
    return actor


# Модели, направени направо на мястото си.
ROOM = ("Hull_Left", "Hull_Right", "Ceiling", "Ribs", "Floor", "Wall_Back", "Wall_Door", "Pipes_Left", "Pipes_Right", "Bench", "Tool_Board",
        "Locker", "Control_Cabinet", "Broken_Box", "Junction_Box", "Extinguisher")
HALL = ("Hall_Ceiling", "Hall_Ribs", "Hall_Floor", "Hall_Pipes")
ROOM_THIN = ("Cables", "Signs")

# Предмети от Poly Haven: (модел, място, завъртане pitch/yaw/roll)
PROPS = (
    ("metal_toolbox", (262, -168, 84.7), (0, 4, 0)), ("vintage_spacecraft_instrument", (322, -180, 84.7), (0, -6, 0)),
    ("retro_multimeter", (292, -150, 84.7), (0, 14, 0)), ("clipboard", (228, -146, 84.7), (0, 74, 0)), ("binder_notebook", (196, -150, 84.7), (0, -12, 0)),
    ("pipe_wrench", (229, -191, 108.5), (0, 0, 0)), ("combination_wrench", (262, -191, 115), (0, 0, 0)), ("flathead_screwdriver", (283, -190.6, 122), (0, 0, 0)),
    ("metal_stool_02", (62, -160, 0), (0, 25, 0)), ("life_jacket", (62, -188, 72), (0, 180, 0)),
    ("Case", (612, -150, 0.2), (0, 90, 0)), ("Case_Body", CRATE["center"], (0, CRATE["yaw"], 0)),
    ("metal_jerrycan", (34, 168, 0), (0, 32, 0)), ("old_gas_mask", (194, -58, 8), (0, 60, 84)),
)


def sign(label, location, yaw, mesh, text, title="", document=""):
    actor = place(unreal.ReadableSign, label, location, (0, yaw, 0), "Signs")
    actor.set_editor_properties({"model": asset(f"Models/{mesh}"), "text": text, "title": title, "document": document})
    return actor


def ambient(label, sound, location):
    actor = place(unreal.AmbientSound, label, location, folder="Sounds")
    actor.audio_component.set_sound(asset(f"Audio/{sound}"))


# Загадка 2. Формите са от Tools/models/cabin.py и вече са в координатите на нивото. Коридорът е по X от 714 до 1020,
# столовата е при отрицателно Y, каютата при положително. Крайната врата е копие на вратата на електроотсека, преместено с NEXT_DOOR по X.
NEXT_DOOR = 314
CABIN = {
    "Hall": ("Hall_Canteen", "Hall_Cabin", "Hall_Signs"),
    "Canteen": ("Canteen_Walls", "Canteen_Floor", "Canteen_Ceiling", "Canteen_Table", "Canteen_Dishes", "Canteen_Galley"),
    "Cabin": ("Cabin_Walls", "Cabin_Floor", "Cabin_Ceiling", "Cabin_Bunk", "Cabin_Desk", "Cabin_Cabinets", "Cabin_Books", "Cabin_Photos"),
}
CABIN_PROPS = (
    ("Canteen", (
        ("chess_set", (792, -262, 75.8), (0, 90, 0)), ("pot_enamel_01", (986, -356, 96.4), (0, 0, 0)), ("vintage_electric_kettle", (986, -328, 96.4), (0, 200, 0)),
        ("metal_jug", (986, -414, 90), (0, 40, 0)), ("wooden_cutting_board", (984, -386, 90), (0, 6, 0)), ("lemon", (992, -384, 92.6), (0, 0, 80)),
        ("wooden_spoon", (977, -388, 92.4), (0, 70, 0)), ("metal_stool_02", (778, -150, 18), (0, 25, 90)))),
    ("Cabin", (
        ("bronze_whale_statue", (904, 318, 167.2), (0, 200, 0)),
        ("vintage_binocular", (820, 318, 167.2), (0, 170, 0)), ("desk_lamp_arm_01", (992, 218, 75), (0, -114, 0)), ("alarm_clock_01", (992, 258, 75), (0, 75, 0)),
        ("round_spectacles", (962, 274, 75.8), (0, 65, 0)), ("seadogs_compass", (965, 226, 75.8), (0, 100, 0)), ("modified_thermos", (990, 284, 75), (0, 20, 0)),
        ("painted_wooden_chair_01", (930, 256, 0), (0, -78, 0)))),
)


def blocker(label, low, high, folder="Steam"):
    """Невидима кутия, която спира само играча. Решетката и тръбите са твърде накъсани, за да се ходи по самите тях."""
    actor = place(unreal.StaticMeshActor, label, [(a + b) / 2 for a, b in zip(low, high)], folder=folder)
    component = actor.static_mesh_component
    component.set_static_mesh(CUBE)
    component.set_collision_profile_name("InvisibleWall")
    actor.set_actor_scale3d(vec([(b - a) / 100 for a, b in zip(low, high)]))
    actor.set_actor_hidden_in_game(True)
    component.set_editor_property("cast_shadow", False)
    return actor


# Загадка 3: коридорът с пара е по X от 1034 до 2086 и е широк 160 см. Формите са от Tools/models/steam.py и вече са на мястото си.
# Радиорубката е по X от 2100 до 2426 (Tools/models/radio.py), а вратите ѝ са с отместване RADIO_DOOR и BYPASS_DOOR.
RADIO_DOOR = 1380
BYPASS_DOOR = 1720
# Преградите между отсеците са дебели 30 см: стената на вратата е 14, останалото е SM_Bulkhead_Collar.
COLLAR = 16
STEAM_X = 1580
STEAM_SOLID = ("Steam_Left", "Steam_Right", "Steam_Ceiling")
RADIO = tuple(f"Radio_{part}" for part in ("Left", "Right", "Ceiling", "Ribs", "Floor"))
RADIO_FURNITURE = ("Radio_Desk", "Radio_Things", "Radio_Rack", "Radio_Services")
STEAM_THIN = ("Steam_Ribs", "Steam_Floor", "Steam_Bilge", "Steam_Pipes_Left", "Steam_Pipes_Right", "Steam_Signs")


def build_steam_hall():
    """Коридорът с пара. Връща лампите, които чакат тока."""
    for name in STEAM_SOLID + STEAM_THIN:
        model(f"SM_{name}", folder="Steam", solid=name in STEAM_SOLID)
    end = 706 + RADIO_DOOR
    blocker("Block_Floor", (1016, -80, -20), (end, 80, 0))
    blocker("Block_Left", (1140, -82, 0), (end, -56, 240))
    blocker("Block_Right", (1034, 52, 0), (end, 82, 240))

    leak = place(bp_class("BP_SteamLeak"), "Steam_Leak", (STEAM_X, 0, 0))
    beacon = lamp("BP_Beacon", "Lamp_Steam_Beacon", (STEAM_X + 105, 0, 239.5), intensity=9.0)
    valves = place(bp_class("BP_SteamValves"), "Steam_Valves", (1420, -80, 122), (0, 90, 0))
    valves.set_editor_property("receivers", [leak, beacon])
    ambient("Steam_Drip_Sound", "S_Drip", (1240, 30, 5))
    ambient("Steam_Drip_Sound_2", "S_Drip", (1880, -30, 5))

    model("SM_Wall_Door", (RADIO_DOOR, 0, 0), folder="Steam", label="Radio_Wall_Door")
    model("SM_Bulkhead_Collar", (RADIO_DOOR, 0, 0), folder="Steam", label="Radio_Collar")
    door("Radio_Door", (713 + RADIO_DOOR + COLLAR, -50, 0), "SM_Door_Leaf", leaf=(-7, 0, 0), open_angle=-90.0, open_duration=2.8)
    lamps = [lamp("BP_Lamp", label, (x, 0, 239.5), intensity=power) for label, x, power in (
        ("Lamp_Steam", 1220, 5.5), ("Lamp_Steam_Valves", 1420, 7.0), ("Lamp_Steam_End", 1960, 6.5))]
    # Сенките са най-скъпото тук: лампите да не се застъпват по целия коридор.
    for one, reach in zip(lamps + [beacon], (480, 480, 480, 560)):
        one.get_editor_property("light").set_editor_property("attenuation_radius", reach)
    beacon.get_editor_property("beam").set_editor_property("attenuation_radius", 650.0)
    # Сенките идват от въртящия се лъч.
    beacon.get_editor_property("light").set_editor_property("cast_shadows", False)
    return lamps


def build_radio_room():
    """Загадка 4: радиорубката. Връща лампите, които чакат тока."""
    for name in RADIO:
        model(f"SM_{name}", folder="Radio")

    for name in RADIO_FURNITURE:
        model(f"SM_{name}", folder="Radio", solid=name != "Radio_Things")
    model("SM_metal_stool_02", (2286, 58, 0), (0, 40, 0), "Radio", label="Radio_Stool")
    model("SM_desk_lamp_arm_01", (2391, 82, RADIO_DESK["top"]), (0, -69, 0), "Radio", label="Radio_Desk_Lamp")
    back, top = RADIO_DESK["y"][1] - 1, RADIO_DESK["top"]
    place(bp_class("BP_RadioStation"), "Radio_Station", (2246, back, top), (0, -90, 0), "Radio")
    place(bp_class("BP_TapeRecorder"), "Tape_Recorder", (2352, back, top), (0, -90, 0), "Radio")
    lay("DA_Telegram", (2292, 80, top), (90, -82, 0))
    # Старият телефон е пред слушалките, с лице нагоре.
    # Мястото е точно същото като на предишния модел: така старите записи на играча остават годни.
    pickup("DA_Phone", (2322.01, 85.96, top + 1.22), (90, -76, 0))
    table = "\n".join(f"{digit}    {MORSE[digit]}" for digit in range(10))
    sign("Morse_Table", (2300, 116.6, 152), -90, "SM_Morse_Table", table, "Морзов код", table)
    ambient("Radio_Idle_Sound", "S_Radio_Idle", (2246, 96, 90))

    way_out = door("Bypass_Door", (713 + BYPASS_DOOR, -50, 0), "SM_Door_Leaf", leaf=(-7, 0, 0), locked=True, open_angle=-90.0, open_duration=2.8,
                   locked_text="Заключена. Управлява се от терминала.")
    model("SM_Wall_Door", (BYPASS_DOOR, 0, 0), folder="Radio", label="Bypass_Wall_Door")
    plate("stern", (705.9 + BYPASS_DOOR, 0, 227), 180)
    terminal = place(bp_class("BP_CerberusTerminal"), "Cerberus_Terminal", (2340, -116.5, 135), (0, 90, 0), "Radio")
    terminal.set_editor_property("receivers", [way_out])

    ceiling_lamp = lamp("BP_Lamp", "Lamp_Radio", (2275, 0, 239.5), intensity=3.2)
    ceiling_lamp.get_editor_property("light").set_editor_property("attenuation_radius", 330)
    desk_lamp = lamp("BP_Pilot", "Radio_Desk_Lamp_Light", (2381, 77, top + 46.5), (-90, 0, 0), color=color(1.0, 0.68, 0.36), intensity=1.8, glass_glow=12.0)
    desk_lamp.get_editor_property("light").set_editor_properties({"attenuation_radius": 230.0, "source_radius": 3.0, "cast_shadows": True})
    pilots = [lamp("BP_Pilot", f"Radio_Rack_Pilot_{i}", (x, -77.6, z), (0, 90, 0), color=color(*tint)) for i, (x, z, tint) in enumerate((
        (2264, 76, (0.1, 1.0, 0.25)), (2264, 128, (1.0, 0.45, 0.06)), (2260, 178, (1.0, 0.05, 0.03))))]
    return [ceiling_lamp, desk_lamp, *pilots]


# Табелите: име в Tools/models/passage_layout.py.
def plate(name, location, yaw, label=None):
    text = {"map": "НЕРЕЙ: ОТСЕЦИ"}.get(name) or passage.TEXTS[name]
    return sign(label or f"Plate_{name}_{len(ACTORS.get_all_level_actors())}", location, yaw, f"SM_Sign_{name.title()}", text)


def heavy_door(label, x, y, thick, aft=False, **props):
    """Херметична врата в преграда с лице на x и дебелина thick. aft: отваря се към кърмата."""
    way = -1 if aft else 1
    return door(label, (x + way * (thick - 7), y - way * 50, 0), "SM_Door_Leaf", yaw=180 if aft else 0, leaf=(-7, 0, 0), open_angle=-90.0, open_duration=2.8, **props)


def build_stairs():
    """Стълбището от долната до средната палуба."""
    for name in ("Stair_Walls", "Stair_Floor", "Stair_Steps"):
        model(f"SM_{name}", folder="Stairs", solid=name != "Stair_Steps")
    # Отворът към коридора на каютите е без крило.
    model("SM_Wall_Door", folder="Hall", label="Hall_Wall_Door")
    stair = passage.STAIR
    foot, top, low = stair["first"] - stair["tread"], passage.TOP, stair["low"]
    run, rise = top - foot, -low
    length, angle = math.hypot(run, rise), math.degrees(math.atan2(rise, run))
    ramp = blocker("Block_Ramp", (-length / 2, -56, -5), (length / 2, 56, 5), "Stairs")
    ramp.set_actor_location_and_rotation(vec(((foot + top) / 2 + 5 * rise / length, 0, low / 2 - 5 * run / length)), unreal.Rotator(roll=0, pitch=angle, yaw=0), False, True)
    # Стълбата е по-стръмна от това, което героят може да изкачи сам.
    ramp.static_mesh_component.set_walkable_slope_override(unreal.WalkableSlopeOverride(unreal.WalkableSlopeBehavior.WALKABLE_SLOPE_INCREASE, 60.0))
    for side, name in ((-1, "Left"), (1, "Right")):
        y = sorted((side * 55, side * 100))
        blocker(f"Block_Stair_{name}", (foot, y[0], low), (top + 5, y[1], 200), "Stairs")
    plate("living", (672, -99.9, 178), 90)
    plate("map", (672, -99.9, 148), 90)
    plate("starboard", (672, 99.9, 160), -90)
    plate("starboard", (345, 99.9, -140), -90)
    return [lamp("BP_Lamp", "Lamp_Stairs", (520, 0, 239.5), intensity=22.0)]


def ladder(label, foot, shaft, top_step, low_step, height, over):
    """Стълба през люк. foot: на долния под, другите места са спрямо него."""
    actor = place(bp_class("BP_Ladder"), label, foot)
    actor.set_editor_properties({"height": height, "shaft": vec(shaft), "top_step": vec(top_step), "low_step": vec(low_step), "hatch": over})
    return actor


def bridge_hatch():
    """Люкът към мостика: отключва го загадка 7 и се отваря нагоре, до левия борд."""
    x, y = ballast.BRIDGE
    # Лежи върху пода на мостика, с колелото надолу в отвора.
    r = ballast.BRIDGE_RADIUS
    lid = door("Bridge_Hatch", (x, y - r, bridge.LOW + 3.2), "SM_Missile_Hatch", leaf=(r, 0, 0), locked=True, lid=True, opens_after_puzzle=7, open_angle=-88.0, open_duration=2.0,
               blocks_player=False, open_sound=asset("Audio/S_Door"), locked_text="Люкът към мостика е заключен.")
    lid.set_actor_rotation(unreal.Rotator(roll=180, pitch=0, yaw=90), False)
    model("SM_Bridge_Well", folder="Vestibule")
    # Горе слиза от стълбата към десния борд: оттам се заобикаля пултът.
    ladder("Bridge_Ladder", (x, y - ballast.BRIDGE_HOLE, 0), (0, ballast.BRIDGE_HOLE, 0), (0, 145, bridge.LOW), (0, 60, 0), bridge.LOW, lid)


def build_bridge():
    """Загадка 8: мостикът с прости форми, пултът, екранът с камерите и люкът към капсулата. Връща лампите, които чакат тока."""
    x0, x1, half = bridge.ROOM
    low = bridge.LOW
    for name in ("Bridge_Walls", "Bridge_Floor", "Bridge_Ceiling"):
        model(f"SM_{name}", folder="Bridge")
    for name in ("Ladder", "Racks", "Screens", "Periscope", "Services"):
        model(f"SM_Bridge_{name}", folder="Bridge", solid=False)
    px, py = bridge.PERISCOPE
    sx, sy = bridge.CHAIR
    model("SM_Bridge_Chair", (sx, sy, low), (0, 14, 0), "Bridge", solid=False)
    # Играчът се движи между прости невидими кутии: не се закача в копчета и дръжки.
    r0, r1 = bridge.RACKS[0], bridge.RACKS[0] + bridge.RACK * bridge.RACKS[1]
    for label, corner, other in (("Port", (r0, -half, low), (r1, -half + 45, low + 200)), ("Starboard", (r0, half - 45, low), (r1, half, low + 200)), ("Charts", (x0, -80, low), (x0 + 63, 80, low + 160)),
                                 ("Periscope", (px - 20, py - 19, low), (px + 15, py + 19, low + 215)), ("Chair", (sx - 32, sy - 30, low), (sx + 27, sy + 30, low + 130))):
        blocker(f"Block_Bridge_{label}", corner, other, "Bridge")
    for name, spot, turn in (("binder_notebook", (x0 + 28, 62, low + 85.8), (0, 100, 0)), ("vintage_binocular", (x0 + 46, -60, low + 85.8), (0, 35, 0)), ("seadogs_compass", (x0 + 52, 40, low + 85.8), (0, 20, 0))):
        model(f"SM_{name}", spot, turn, "Bridge", solid=False, label=f"Bridge_{name}")
    hx, hy = bridge.HELM
    helm = place(bp_class("BP_HelmConsole"), "Helm_Console", (hx, hy, low), (0, 180, 0), "Bridge")
    across, up = bridge.SCREEN
    # Пултът е обърнат: +Y по него е към левия борд. Сцената отвън е същата като на баластната палуба.
    screen = place(bp_class("BP_CameraScreen"), "Bridge_Screen", (hx - bridge.HELM_WALL - 1.6, hy - across, low + up), (0, 180, 0), "Bridge")
    sea = next(a for a in ACTORS.get_all_level_actors() if isinstance(a, unreal.OuterSea))
    screen.set_editor_properties({"sea": sea, "show_speed": True})
    helm.set_editor_property("screen", screen)

    # Люкът към кулата се отключва след загадка 8. Опира до десния борд, за да остане пътят до люк 4 свободен.
    cx, cy = bridge.CAPSULE
    r = bridge.CAPSULE_RADIUS
    lid = door("Capsule_Hatch", (cx, cy + r, tower.LOW + 3.2), "SM_Missile_Hatch", leaf=(r, 0, 0), locked=True, lid=True, opens_after_puzzle=8, open_angle=-85.0, open_duration=2.0,
               blocks_player=False, open_sound=asset("Audio/S_Door"), locked_text="Люкът към капсулата е заключен.")
    lid.set_actor_rotation(unreal.Rotator(roll=180, pitch=0, yaw=-90), False)
    height, hole = tower.LOW - low, bridge.CAPSULE_HOLE
    steps = ladder("Capsule_Ladder", (cx - hole, cy, low), (hole, 0, 0), (-42, -90, height), (hole + 22, 0, 0), height, lid)
    # Завърта се само мястото, което се хваща: стъпалата са напречно на корпуса.
    steps.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=90), False)
    tower_lamp = build_tower(helm, sea)
    # Върху самата карта прозрачният лист не личи: лежи на тъмното дърво до нея.
    lay("DA_Plan_1", (x0 + 42, -36, low + 85.8), (90, 16, 0))
    plate("bridge", (x0 + 0.1, 0, low + 170), 0, label="Plate_bridge_room")
    # Чашата е оставена набързо и се плъзга при завой.
    loose("Bridge_Mug", (hx - 47, hy - 116, low + 84.1), (0, 70, 0), reach=(9, 11), hold_angle=1.7)
    # Свети най-вече от екраните. Червеното е слабо, колкото да не се спъне човек.
    lamps = [lamp("BP_Lamp", "Lamp_Bridge_0", (2470, -120, bridge.TOP - 0.5), (0, 0, 0), intensity=1.9, color=color(1.0, 0.07, 0.035), glass_glow=3.0),
             lamp("BP_Lamp", "Lamp_Bridge_1", (2300, 178, bridge.TOP - 0.5), (0, 0, 0), intensity=1.9, color=color(1.0, 0.07, 0.035), glass_glow=3.0),
             lamp("BP_Lamp", "Lamp_Bridge_2", (2640, 150, bridge.TOP - 0.5), (0, 0, 0), intensity=2.0, color=color(1.0, 0.07, 0.035), glass_glow=3.0),
             # Над масата с картите: слаба топла лампа.
             lamp("BP_CabinLamp", "Lamp_Bridge_Charts", (2146, 0, bridge.TOP - 0.5), intensity=1.3, color=color(1.0, 0.52, 0.26), glass_glow=2.0)]
    for one in lamps:
        one.get_editor_property("light").set_editor_property("attenuation_radius", 340)
    lamps.append(tower_lamp)
    # Отблясъкът на светещите екрани по шкафовете.
    screens = {-1: ((0, (0.2, 1.0, 0.5)), (2, (1.0, 0.6, 0.2)), (3, (0.2, 1.0, 0.5))), 1: ((0, (0.2, 1.0, 0.5)), (1, (1.0, 0.6, 0.2)), (3, (0.2, 1.0, 0.5)), (4, (0.2, 1.0, 0.5)))}
    for side, places in screens.items():
        for k, tint in places:
            glow = place(unreal.PointLight, f"Glow_Bridge_{side}_{k}", (r0 + bridge.RACK * (k + 0.5) + 14 * side, side * (half - 52), low + 144), folder="Lights")
            glow.point_light_component.set_editor_properties({"mobility": unreal.ComponentMobility.MOVABLE, "intensity_units": unreal.LightUnits.CANDELAS, "intensity": 0.3, "light_color": unreal.Color(r=int(tint[0] * 255), g=int(tint[1] * 255), b=int(tint[2] * 255), a=255),
                                                               "attenuation_radius": 210.0, "source_radius": 14.0, "cast_shadows": False, "specular_scale": 0.2, "volumetric_scattering_intensity": 0.4})
    return lamps


def build_tower(helm, sea):
    """Загадка 9: площадката в кулата с шестте люка и таблото, капсулата и повърхността на океана."""
    low = tower.LOW
    model("SM_Tower_Landing", folder="Tower")
    model("SM_Tower_Services", folder="Tower", solid=False)
    x0, x1, half = tower.LANDING
    drips = place(bp_class("BP_DripArea"), "Tower_Drips", ((x0 + x1) / 2, 0, low), folder="Tower")
    drips.get_editor_property("drips").set_editor_properties({"count": 18, "area": unreal.Vector2D(128, 98), "height": unreal.Vector2D(208, 196), "end_height": 1.0, "pause": unreal.Vector2D(0.8, 5.0)})
    # Играчът ходи между невидими стени: не се закача в тръбите, колелата и ръкохватките.
    for label, a, b in (("Port", (x0, -half, low), (x1, -half + 12, low + 210)), ("Starboard", (x0, half - 12, low), (x0 + 138, half, low + 210)), ("Aft", (x0, -half, low), (x0 + 9, 34, low + 210))):
        blocker(f"Block_Tower_{label}", a, b, "Tower")
    hatches = {}
    for number, (x, y, yaw) in tower.HATCHES.items():
        hatches[number] = place(bp_class("BP_TowerHatch"), f"Tower_Hatch_{number}", (x, y, low + tower.HATCH_UP), (0, yaw, 0), "Tower")
        hatches[number].set_editor_property("number", number)
    tx, ty, up = tower.TABLE
    place(bp_class("BP_PlanTable"), "Plan_Table", (tx, ty, low + up), (0, 0, 0), "Tower")
    sx, sy, shelf = tower.SHELF
    lay("DA_Plan_2", (sx + 14, sy, low + shelf), (90, 6, 0))
    # Океанът е високо над нивото: вижда го само илюминаторът.
    surface = place(bp_class("BP_SeaSurface"), "Sea_Surface", (0, 0, 60000), folder="Tower")
    capsule = place(bp_class("BP_EscapeCapsule"), "Escape_Capsule", tower.CAPSULE, folder="Tower")
    capsule.set_editor_properties({"helm": helm, "sea": sea, "surface": surface, "hatch": hatches[4]})
    # Под наклонената стена няма под: героят да не стига до нея.
    x, y, z = tower.CAPSULE
    hx, hy = tower.HALF
    blocker("Block_Capsule_Slope", (x + 6, y - hy, z), (x + hx, y + hy, z + tower.HIGH), "Tower")
    light = lamp("BP_Lamp", "Lamp_Tower", (2300, -20, tower.TOP - 0.5), intensity=4.6, color=color(1.0, 0.72, 0.5), glass_glow=3.0)
    light.get_editor_property("light").set_editor_property("attenuation_radius", 320)
    return light


def build_vestibule():
    """Тамбурът зад радиорубката и обходният проход към кърмата. Връща лампите, които чакат тока."""
    for name in ("Vestibule_Left", "Vestibule_Right", "Vestibule_Ceiling", "Vestibule_Floor", "Vestibule_End"):
        model(f"SM_{name}", folder="Vestibule")
    for name in ("Vestibule_Services", "Vestibule_Ribs"):
        model(f"SM_{name}", folder="Vestibule", solid=False)
    model("SM_Bypass_Services", folder="Bypass", solid=False)
    # Играчът ходи между невидими стени: така не минава през тръбите, перилата и кутиите.
    y0, y1, _ = passage.SIDE
    blocker("Block_Bypass_Port", (passage.SIDE_X[0], y0, 0), (passage.DOORWAY - 72, y0 + 14, 200), "Bypass")
    blocker("Block_Bypass_Starboard", (passage.SIDE_X[0], y1 - 13, 0), (passage.SIDE_X[1], y1, 200), "Bypass")
    blocker("Block_Vestibule_Bench", (2524, -150, 0), (2612, -112, 200), "Vestibule")
    for name, spot, turn in (("life_jacket", (2541, -138, 86), (0, 180, 0)), ("life_jacket", (2585, -138, 86), (0, 180, 0)),
                             ("metal_jerrycan", (2538, -128, 0), (0, 80, 0)), ("metal_toolbox", (2590, -130, 47), (0, 4, 0))):
        model(f"SM_{name}", spot, turn, "Vestibule", solid=False, label=f"Vestibule_{name}_{spot[0]}")
    for name in ("Bypass_Walls", "Bypass_Floor", "Bypass_Pipes"):
        model(f"SM_{name}", folder="Bypass")
    heavy_door("Torpedo_Door", 2740, 0, passage.THICK, locked=True, locked_text="Запечатана отвътре. Никой не отговаря.")
    bridge_hatch()
    plate("torpedo", (2739.4, 0, 228), 180)
    plate("sealed", (2739.4, 96, 150), 180)
    plate("command", (2466, 149.9, 166), -90)
    plate("bridge", (2625, -149.9, 166), 90)
    plate("bypass", (passage.DOORWAY, 149.9, 228), -90)
    plate("starboard", (passage.DOORWAY + 98, 149.9, 150), -90)
    wall = passage.SIDE[1] - 0.1
    plate("stern", (passage.DOORWAY, wall, 150), -90)
    for x, name in ((2230, "command"), (1615, "steam"), (386, "living")):
        plate(name, (x, wall, 160), -90)
        plate("starboard", (x, wall, 148), -90)
    middle = sum(passage.SIDE[:2]) / 2
    lamps = [lamp("BP_Lamp", "Lamp_Vestibule", (2580, 20, 239.5), intensity=13.0)]
    lamps += [lamp("BP_Lamp", f"Lamp_Bypass_{i}", (x, middle, 224.5), intensity=7.0) for i, x in enumerate((2560, 2010, 1460, 910, 360, -190))]
    for one in lamps:
        one.get_editor_property("light").set_editor_property("attenuation_radius", 330)
    return lamps


def red_lamp(label, location, intensity, reach, delay):
    """Аварийна лампа, която загадка 5 гаси."""
    one = lamp("BP_Lamp", label, location, emergency=True, color=color(1.0, 0.05, 0.025), intensity=intensity, glass_glow=10.0, solved_delay=delay)
    one.get_editor_property("light").set_editor_property("attenuation_radius", reach)
    return one


def late_lamp(label, location, intensity, reach, delay, yaw=0):
    """Обикновена лампа, която загадка 5 включва след толкова секунди."""
    one = lamp("BP_Lamp", label, location, (0, yaw, 0), intensity=intensity, solved_delay=delay)
    one.get_editor_property("light").set_editor_property("attenuation_radius", reach)
    return one


def build_reactor(waiting):
    """Загадка 5: контролната зала и реакторът зад дебелото стъкло. waiting: какво още чака тока ѝ."""
    x0, x1, half = reactor.ROOM
    for name in ("Walls", "Floor", "Glass", "Vessel", "Bank", "Side_Console"):
        model(f"SM_Reactor_{name}", folder="Reactor")
    for name in ("Services", "Hall"):
        model(f"SM_Reactor_{name}", folder="Reactor", solid=False)
    model("SM_metal_stool_02", (-1955, -205, 0), (0, 30, 0), "Reactor", label="Reactor_Stool")
    for name, spot, turn in (("binder_notebook", (-1916, -290, 151), (0, 8, 0)), ("modified_thermos", (-2024, -292, 150.8), (0, 60, 0)), ("clipboard", (-2010, 278, 188), (0, 70, 0))):
        model(f"SM_{name}", spot, turn, "Reactor", solid=False, label=f"Reactor_{name}")
    console = place(bp_class("BP_ReactorConsole"), "Reactor_Console", (reactor.WINDOW["x"], 0, 0), folder="Reactor")
    plate("missile", (x1 - 0.6, 0, 228), 180)
    plate("reactor", (-1790, -half + 0.1, 166), 90)
    plate("port", (-1790, -half + 0.1, 154), 90)
    lamps = [red_lamp("Lamp_Reactor_Red_0", (-1800, 0, 239.5), 8.0, 520, 0.8), red_lamp("Lamp_Reactor_Red_1", (-2010, 150, 239.5), 5.0, 420, 1.6),
             red_lamp("Lamp_Reactor_Red_2", (-2200, -170, 239.5), 14.0, 520, 2.4),
             late_lamp("Lamp_Reactor_0", (-1800, -120, 239.5), 11.0, 480, 0.8), late_lamp("Lamp_Reactor_1", (-1975, 60, 239.5), 11.0, 480, 1.6, 90),
             late_lamp("Lamp_Reactor_2", (-2200, 170, 239.5), 14.0, 520, 2.4), late_lamp("Lamp_Reactor_3", (-2515, -120, 239.5), 14.0, 520, 3.0)]
    # По шкафовете: жълтите са на батерия и гаснат, зелените светват с тока.
    for i, x in enumerate((-1805, -1870, -1935, -2000)):
        for k, side in enumerate((-25, 25)):
            battery = k == 0
            lamps.append(lamp("BP_Pilot", f"Reactor_Pilot_{i}_{k}", (x + side, half - 43.2, 173.5), (0, -90, 0), color=color(1.0, 0.42, 0.05) if battery else color(0.1, 1.0, 0.25),
                              emergency=battery, solved_delay=1.0 + 0.25 * i))
    console.set_editor_property("receivers", lamps + waiting)


def loose(name, location, rotation=(0, 0, 0), **props):
    """Дребен предмет, който се плъзга при наклон. reach: докъде стига, по X и Y."""
    actor = place(unreal.LooseItem, f"Loose_{name}_{location[0]}", location, rotation, "Ballast")
    actor.get_editor_property("shape").set_static_mesh(asset(f"Models/SM_{name}"))
    reach = props.pop("reach", None)
    if reach:
        props["range"] = unreal.Vector2D(*reach)
    actor.set_editor_properties({"stop_sound": asset("Audio/S_Launch_Driver"), **props})
    return actor


def build_ballast_room():
    """Загадка 7: баластната палуба под ракетния отсек, пултът с камерите и сцената отвън. Връща лампите, които чакат загадка 5."""
    x0, x1, half = ballast.ROOM
    low, top = ballast.LOW, ballast.TOP - 0.5
    for name in ("Walls", "Floor", "Shafts", "Machines"):
        model(f"SM_Ballast_{name}", folder="Ballast")
    for name in ("Pipes", "Puddles"):
        model(f"SM_Ballast_{name}", folder="Ballast", solid=False)
    # Колекторът по десния борд и помпите са зад невидими стени: играчът не се закача в тях.
    blocker("Block_Ballast_Starboard", (x0, half - 72, low), (x1, half, low + 220), "Ballast")
    blocker("Block_Ballast_Pump_1", (x0, 118, low), (x0 + 106, half - 72, low + 200), "Ballast")
    blocker("Block_Ballast_Pump_2", (x0, -180, low), (x0 + 106, 14, low + 200), "Ballast")
    # Капе най-вече откъм бордовете и между шахтите.
    drips = place(bp_class("BP_DripArea"), "Ballast_Drips", ((x0 + x1) / 2, 0, low), folder="Ballast")
    drips.get_editor_property("drips").set_editor_properties({"count": 46, "area": unreal.Vector2D(490, 385), "height": unreal.Vector2D(226, 196), "end_height": 1.0, "pause": unreal.Vector2D(0.8, 6.0)})
    # Сцената отвън е далеч под нивото. Вижда я само екранът.
    sea = place(bp_class("BP_OuterSea"), "Outer_Sea", (0, 0, -60000), folder="Ballast")
    screen = place(bp_class("BP_CameraScreen"), "Camera_Screen", (x1 - ballast.WALL - 1.6, 0, low + ballast.SCREEN[2]), (0, 180, 0), "Ballast")
    screen.set_editor_property("sea", sea)
    console = place(bp_class("BP_BallastConsole"), "Ballast_Console", (x1, 0, low), (0, 180, 0), "Ballast")
    console.set_editor_property("screen", screen)
    # Прозорчетата на шахтите са горе, в ракетния отсек.
    for k, (sx, sy) in enumerate(passage.SHAFTS):
        window = place(bp_class("BP_ShaftGauge"), f"Shaft_Gauge_{k + 1}", (sx, sy + passage.SHAFT + 4.2, 116), (0, 90, 0), "Missile")
        window.set_editor_properties({"console": console, "missile": k + 1})
    desk = low + ballast.DESK
    loose("modified_thermos", (x1 - 42, -68, desk), (0, 30, 0), reach=(14, 12), hold_angle=2.2)
    loose("small_oil_can_01", (x1 - 46, 40, desk), (0, 80, 0), reach=(14, 10), hold_angle=1.6)
    loose("modified_thermos", (x1 - 158, 120, low + 4), (0, 0, 90), reach=(60, 70), hold_angle=0.6, roll_radius=4.0)
    loose("pipe_wrench", (x1 - 190, -150, low + 1), (0, 40, 0), reach=(40, 70), hold_angle=3.0)
    for y in (-205, 205):
        loose("Ballast_Hook", (x1 - 130, y, top), hanging=True)
    ambient("Ballast_Drip_Sound", "S_Drip", (-1240, -330, low + 5))
    ambient("Ballast_Drip_Sound_2", "S_Drip", (-700, 60, low + 5))
    plate("ballast", (-1130, -half + 0.1, low + 176), 90)
    plate("bow", (x1 - 0.1, 290, low + 186), 180)
    plate("stern", (x0 + 0.6, 0, low + 160), 0)
    lamps = [late_lamp(f"Lamp_Ballast_{i}", (x, y, top), power, 370, 4.0 + 0.3 * i)
            for i, (x, y, power) in enumerate(((-1480, -240, 13.0), (-1000, 0, 13.0), (-590, -120, 10.0), (-590, 140, 10.0), (-1500, 90, 11.0), (-1290, -342, 4.0), (-1130, 306, 9.0), (-760, 306, 8.0)))]
    # Двете по десния борд са без сенки: там тръбите ги закриват, а сенките са най-скъпи.
    for one in lamps[-2:]:
        one.get_editor_property("light").set_editor_property("cast_shadows", False)
    return lamps


def build_missile_room():
    """Ракетният отсек и загадка 6. До загадка 5 е без ток: светят само аварийните лампи. Под люка е баластната палуба.

    Връща това, което чака загадка 5.
    """
    x0, x1, half = passage.MISSILE
    for name in ("Missile_Bay", "Missile_Marks", "Missile_Grating", "Missile_Pit", "Missile_Catwalk", "Missile_Services"):
        model(f"SM_{name}", folder="Missile", solid=False)
    # По решетката се ходи върху невидима плоскост, а тръбите и маркучът по десния борд са зад невидима стена.
    blocker("Block_Missile_Floor", (missile.BAY[0], -missile.BAY[2], -10), (missile.BAY[1], missile.BAY[2], 0), "Missile")
    blocker("Block_Missile_Starboard", (-1500, half - 18, 0), (-620, half, 200), "Missile")
    for name in ("Missile_Walls", "Missile_Floor", "Missile_Shafts", "Grille", "Missile_Well", "Missile_Lockers", "Missile_Crate", "Duty_Bunk"):
        model(f"SM_{name}", folder="Missile")
    heavy_door("Missile_Door", x1 + passage.THICK, sum(passage.SIDE[:2]) / 2, passage.THICK, aft=True)
    reactor_door = heavy_door("Reactor_Door", x0, 0, passage.THICK, aft=True, locked=True, unlock_delay=1.2, locked_text="Заключена. Трябват карта и дума на таблото.")
    lock = place(bp_class("BP_ReactorLock"), "Reactor_Lock", (x0, -104, 132), folder="Missile")
    lock.set_editor_property("receivers", [reactor_door])
    # Отваря се към шахтите: навътре би преградила пътя между двата ключа.
    grille = door("Grille_Door", (passage.GRILLE_DOOR[0], passage.GRILLE[2] + 6, 0), "SM_Grille_Door", yaw=-90, leaf=(6, 0, 0), locked=True, opens_after_puzzle=5, open_angle=90.0, open_duration=1.4, unlock_delay=5.0,
         open_sound=asset("Audio/S_Locker"), locked_text="Заключена. Няма ток.")
    hx, hy = passage.HATCH
    ballast_lid = door("Ballast_Hatch", (hx - passage.HATCH_RADIUS, hy, 0), "SM_Missile_Hatch", leaf=(passage.HATCH_RADIUS, 0, 0), locked=True, lid=True, open_angle=85.0, open_duration=2.2, unlock_delay=3.0,
                   open_sound=asset("Audio/S_Door"), locked_text="Люкът към баласта е заключен.")
    place(bp_class("BP_MissileHall"), "Missile_Hall", (-1000, 0, 0), folder="Missile")
    # Стълбата е до борда. Горе се стъпва пред люка, откъм ключ 1.
    side = -passage.WELL + 2.5
    ladder("Ballast_Ladder", (hx, hy + side, ballast.LOW), (0, -side, 0), (92, -side + 5, 300), (0, -side + 75, 0), 300, ballast_lid)
    console = place(bp_class("BP_MissileConsole"), "Missile_Console", (-1080, -half, 0), (0, 90, 0), "Missile")
    console.set_editor_property("receivers", [ballast_lid])
    # Помощник-капитанът седи в дъното на отсека с гръб до стената, а фуражката е върху лицето му. Ключът с етикета е в лявата му длан.
    for name in ("First_Officer", "Officer_Cap"):
        model(f"SM_{name}", (-1556, -492, 0), folder="Missile")
    lay("DA_Locker_Tag", (-1535, -450, 38), (90, 60, 0))
    shelf = MISSILE_LOCKERS["first"] + 3 * MISSILE_LOCKERS["step"]
    lay("DA_Key_2", (-492, shelf + 6, 8), (0, 20, 0))
    lay("DA_Officer_Note", (-492, shelf - 7, 8), (90, 180, 0))
    # С какво да се закрепи ключ 1: само пружината е вярната.
    lay("DA_Bunk_Spring", (-700, -452, 41.2), (0, 70, 0))
    lay("DA_Strap", (-1582, 455, 44), (0, 0, 0))
    lay("DA_Long_Screwdriver", (-1540, 458, 44), (0, 60, 0))
    plate("missile", (x1 - 0.1, 270, 160), 180)
    plate("bypass", (x1 - 0.1, 430, 228), 180)
    plate("missile", (-663, half - 0.1, 160), -90)
    plate("port", (-663, -half + 0.1, 160), 90)
    plate("starboard", (-663, half - 0.1, 148), -90)
    plate("starboard", (-1461, half - 0.1, 148), -90)
    sign("Reactor_Sign", (x0 + 0.1, 0, 228), 0, "SM_Reactor_Sign", "РЕАКТОР")
    plate("reactor", (x0 + 0.6, 100, 150), 0)
    plate("console", (sum(passage.GRILLE_DOOR) / 2, passage.GRILLE[2] + 2.6, 222), 90)
    plate("ballast", (-1392, -half + 0.1, 160), 90)
    # Гаси ги загадка 5, а белите светват една след друга от реактора към носа.
    waiting = [grille, lamp("BP_Beacon", "Lamp_Missile_Beacon", (-1000, 0, 291.5), intensity=8.0, solved_delay=4.4)]
    waiting += [red_lamp(f"Lamp_Missile_Red_{i}", (x, y, 239.5), power, 650, delay)
                for i, (x, y, power, delay) in enumerate(((-620, 400, 9.0, 5.0), (-1420, 330, 8.0, 3.8), (-1190, -375, 14.0, 4.4), (-1540, 0, 7.0, 3.4)))]
    waiting += [late_lamp(f"Lamp_Missile_{i}", (x, y, 239.5), power, 560, delay)
                for i, (x, y, power, delay) in enumerate(((-1540, -60, 13.0, 3.4), (-1420, 420, 13.0, 3.8), (-1000, -400, 11.0, 4.7), (-640, 320, 13.0, 5.0), (-620, -300, 13.0, 5.4), (-1290, -390, 10.0, 4.6), (-1575, -330, 12.0, 3.6)))]
    # Високо над шахтите и слаба светлина изпод решетките.
    waiting += [late_lamp(f"Lamp_Missile_High_{i}", (x, y, z), power, 580, delay, 90)
                for i, (x, y, z, power, delay) in enumerate(((-1290, 0, 462, 17.0, 3.9), (-1000, 97, 501, 26.0, 4.4), (-1000, -97, 501, 26.0, 4.6), (-710, 0, 462, 17.0, 4.9)))]
    waiting += [lamp("BP_Pilot", f"Lamp_Missile_Pit_{i}", (x, y, -46), (90, 0, 0), color=color(0.62, 0.85, 1.0), intensity=2.6, solved_delay=4.4) for i, (x, y) in enumerate(((-1235, 5), (-1000, 210), (-1000, -210), (-765, 5)))]
    waiting += build_ballast_room()
    for one in waiting[1:]:
        if one.get_actor_label().startswith("Lamp_Missile_Pit"):
            one.get_editor_property("light").set_editor_properties({"attenuation_radius": 330.0, "source_radius": 6.0})
        elif not one.get_editor_property("emergency"):
            # Студена светлина: токът се е върнал, но тук няма никой.
            one.set_editor_property("color", color(0.74, 0.88, 1.0))
            if "High" in one.get_actor_label():
                one.get_editor_property("light").set_editor_property("volumetric_scattering_intensity", 0.35)
    return waiting


def build_next_rooms():
    """Коридорът, столовата, каютата, коридорът с пара и радиорубката. Връща лампите, които чакат тока."""
    for folder, names in CABIN.items():
        for name in names:
            actor = model(f"SM_{name}", folder=folder, solid=name != "Hall_Signs")
            if name in ("Canteen_Floor", "Cabin_Floor"):
                actor.set_editor_property("tags", ["SoftFloor"])
    for folder, props in CABIN_PROPS:
        for i, (name, location, rotation) in enumerate(props):
            model(f"SM_{name}", location, rotation, folder, label=f"{folder}_{name}_{i}")

    # Вратата към коридора с пара
    model("SM_Wall_Door", (NEXT_DOOR, 0, 0), folder="Hall", label="Steam_Wall_Door")
    model("SM_Bulkhead_Collar", (NEXT_DOOR, 0, 0), folder="Hall", label="Steam_Collar")
    door("Steam_Door", (713 + NEXT_DOOR + COLLAR, -50, 0), "SM_Door_Leaf", leaf=(-7, 0, 0), locked=True, open_angle=-90.0, open_duration=2.8,
         required_item=asset("Items/DA_AccessCard"), locked_text="Заключена. Трябва карта за достъп.")
    far_lamps = build_steam_hall() + build_radio_room() + build_vestibule()
    build_reactor(build_missile_room())
    # След баластната палуба: екранът на мостика ползва нейната сцена отвън.
    far_lamps += build_bridge()
    plate("starboard", (964, 99.9, 161), -90)
    cabin_door = door("Cabin_Door", (909, 115.5, 0), "SM_Cabin_Door", yaw=180, leaf=(0, 9.5, 0), open_angle=-90.0, open_duration=0.9, open_sound=asset("Audio/S_Locker"))

    # Табели. Лицето на табелата е по +X, затова yaw показва накъде гледа.
    sign("Launch_Plate", (866, -429.9, 150), 90, "SM_Launch_Plate", "НЕРЕЙ\nСпусната на вода 14.09.2019\nЕкипаж 84")
    sign("Patrol_Schedule", (1007.9, -170, 150), 180, "SM_Schedule", "ГРАФИК\nНачало на патрула: 15.10")
    sign("Captain_Photo", (1007.9, 230, 157), 180, "SM_Captain_Photo", "Рожден ден на капитана, 22.03")
    pickup("DA_Safe_Note", (962, 329.9, 135), (0, -90, 0))
    leaves = build_cabinets()
    # Докато се движи, вратата минава през мястото на първото чекмедже под леглото.
    cabin_door.set_editor_property("close_first", [leaves["Bunk_Drawer_1"]])

    # Сейфът и трите неща в него
    place(bp_class("BP_CodeSafe"), "Safe", (866, 329.8, 115), (0, -90, 0))
    lay("DA_Logbook", (856, 311, 94.6), (0, -84, 0))
    lay("DA_Key_1", (879, 304, 94.6), (0, -70, 0))
    pickup("DA_AccessCard", (881, 321, 97.4), (14, -90, 0))

    ambient("Clock_Sound", "S_Clock", (992, 258, 82))
    ambient("Drip_Sound", "S_Drip", (982, -270, 95))
    reader = lamp("BP_Pilot", "Pilot_Reader", (1014.6, 79, 131), (0, 180, 0), color=color(1.0, 0.45, 0.06))
    desk_lamp = lamp("BP_Pilot", "Desk_Lamp", (981, 221.7, 121.5), (-90, 0, 0), color=color(1.0, 0.68, 0.36), intensity=2.2, glass_glow=12.0)
    desk_lamp.get_editor_property("light").set_editor_properties({"attenuation_radius": 260.0, "source_radius": 3.0, "cast_shadows": True})
    return [reader, desk_lamp, lamp("BP_Lamp", "Lamp_Canteen", (866, -270, 239.5), (0, 90, 0), intensity=13.0, color=color(1.0, 0.95, 0.84)),
            lamp("BP_CabinLamp", "Lamp_Cabin", (866, 222, 239.5)), *far_lamps]


def build_cabinets():
    """Вратички, чекмеджета и предметите в тях. Описани са в Tools/models/cabinets.py."""
    wood = {"open_sound": asset("Audio/S_Wood_Open"), "close_sound": asset("Audio/S_Wood_Close")}
    metal = {"open_sound": asset("Audio/S_Locker")}
    leaves = {}
    for c in CABINETS:
        with moved(ELECTRICAL if c.folder == "Room" else (0, 0, 0)):
            leaves[c.name] = door(c.name, c.hinge, c.model, yaw=c.yaw, open_angle=c.open_angle, slide_offset=unreal.Vector(c.slide, 0, 0), open_duration=0.7,
                                  start_open=c.start_open, blocks_player=False, **(wood if c.style == "Wood" else metal))
        leaves[c.name].set_folder_path(c.folder)
        if c.folder == "Missile":
            fourth = c.name.endswith("_4")
            leaves[c.name].set_editor_properties({"locked": True, "required_item": asset("Items/DA_Locker_Tag") if fourth else None, "locked_text": f"Шкаф {c.name[-1]} е заключен."})
    floors = {"Metal": 9.7, "Vent": 6.4}

    def put(name, cabinet, right, inside, turn):
        pitch, yaw, roll = turn
        c = BY_NAME[cabinet]
        # Височината на дъното: в чекмеджето е малко над долния му ръб, в шкафа зависи от корпуса.
        floor = c.z - c.height / 2 + 2.4 if c.is_drawer else floors.get(c.style, 91.9 if "Top" in cabinet else 8.3)
        x, y, _ = c.point(right, 0, inside)
        with moved(ELECTRICAL if c.folder == "Room" else (0, 0, 0)):
            actor = lay(name, (x, y, floor), (pitch, c.yaw + yaw, roll))
        if c.is_drawer:
            keep = unreal.AttachmentRule.KEEP_WORLD
            actor.attach_to_component(leaves[cabinet].get_editor_property("leaf"), "", keep, keep, keep, False)

    for name, _, _, _, cabinet, (right, inside), turn, _ in DECOYS:
        put(name, cabinet, right, inside, turn)
    put("DA_Tape", "Radio_Drawer_2", 0, 14, (90, 15, 0))
    # За вратата на реактора: картата е горе, втората лента долу.
    put("DA_ReactorCard", "Radio_Drawer_1", 2, 13, (90, 12, 0))
    put("DA_Tape_2", "Radio_Drawer_3", 0, 14, (90, -10, 0))
    with moved(ELECTRICAL):
        x, y, z = CRATE["center"]
        lid = door("Crate_Lid", (x + 25.4, y + 1.8, z + 22.7), "SM_Case_Lid", yaw=CRATE["yaw"] + 90, lid=True, open_angle=98.0, open_duration=1.0, blocks_player=False, **metal)
        lid.set_folder_path("Room")
        for name, _, _, _, (along, across), turn in CRATE_DECOYS:
            lay(name, (x + across, y + along, z + 2.2), turn)
    return leaves


def lay(item, spot, rotation):
    """Слага предмет да легне точно върху повърхност. spot е средата му и височината на повърхността."""
    pitch, yaw, roll = rotation
    turn = unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)
    box = asset(f"Items/{item}").get_editor_property("mesh").get_bounding_box()
    corners = [unreal.MathLibrary.greater_greater_vector_rotator(unreal.Vector(a, b, c), turn)
               for a in (box.min.x, box.max.x) for b in (box.min.y, box.max.y) for c in (box.min.z, box.max.z)]
    middle = [(min(p) + max(p)) / 2 for p in ([c.x for c in corners], [c.y for c in corners])]
    return pickup(item, (spot[0] - middle[0], spot[1] - middle[1], spot[2] + 0.12 - min(c.z for c in corners)), rotation)


def pickup(item, location, rotation):
    actor = place(bp_class("BP_ItemPickup"), item.replace("DA_", "Item_"), location, rotation, "Items")
    actor.set_editor_property("item", asset(f"Items/{item}"))
    return actor


def save_layout():
    """Къде е всичко в нивото. Чете го Tools/check_layout.py, за да намери какво в какво влиза."""
    def where(actor, component):
        spot, turn = component.get_world_location(), component.get_world_rotation()
        return {"label": actor.get_actor_label(), "location": [spot.x, spot.y, spot.z], "rotation": [turn.pitch, turn.yaw, turn.roll]}

    data = {"static": [], "doors": [], "items": []}
    for actor in ACTORS.get_all_level_actors():
        if isinstance(actor, unreal.StaticMeshActor):
            component = actor.static_mesh_component
            scale = actor.get_actor_scale3d()
            data["static"].append({**where(actor, component), "mesh": component.static_mesh.get_name(), "scale": [scale.x, scale.y, scale.z]})
        elif isinstance(actor, unreal.HingedDoor):
            slide = actor.get_editor_property("slide_offset")
            data["doors"].append({
                **where(actor, actor.root_component), "leaf": [getattr(actor.get_editor_property("leaf").get_editor_property("relative_location"), a) for a in "xyz"],
                "close_first": [d.get_actor_label() for d in actor.get_editor_property("close_first")], "mesh": actor.get_editor_property("leaf").static_mesh.get_name(), "slide": [slide.x, slide.y, slide.z],
                "angle": 0.0 if slide.length() else actor.get_editor_property("open_angle"), "lid": actor.get_editor_property("lid")})
        elif isinstance(actor, unreal.ItemPickup):
            parent = actor.get_attach_parent_actor()
            data["items"].append({**where(actor, actor.root_component), "mesh": actor.get_editor_property("item").get_editor_property("mesh").get_name(),
                                  "parent": parent.get_actor_label() if parent else ""})
        elif isinstance(actor, unreal.CodeSafe):
            data["static"].append({**where(actor, actor.root_component), "mesh": "SM_Safe_Body", "scale": 1.0})
            hinge = where(actor, actor.get_editor_property("hinge"))
            data["doors"].append({**hinge, "label": "Safe_Door", "mesh": "SM_Safe_Door", "leaf": [0, 0, 0], "close_first": [], "slide": [0, 0, 0], "angle": 115.0, "lid": False})
    path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "layout.json")
    with open(path, "w", encoding="utf-8") as file:
        json.dump(data, file, ensure_ascii=False, indent=1)


def build_electrical():
    """Загадка 1. Всичко е в координатите на стаята, а moved(ELECTRICAL) я слага на долната палуба. Връща това, което чака тока."""
    for name in ROOM:
        model(f"SM_{name}")
    for name in ROOM_THIN:
        model(f"SM_{name}", solid=False)
    for i, (name, location, rotation) in enumerate(PROPS):
        # Маската лежи до самия играч: ако го допира, го избутва под пода.
        model(f"SM_{name}", location, rotation, "Props", label=f"{name}_{i}", solid=name != "old_gas_mask")
    door("Locker_Door", (88, 155, 0), "SM_Locker_Door", open_angle=-105.0, open_duration=0.9, open_sound=asset("Audio/S_Locker"))

    # Светлина
    # Двете сигнални лампи се въртят в противофаза.
    receivers = [lamp("BP_Beacon", "Lamp_Emergency", (604, 0, 239.5)),
                 lamp("BP_Beacon", "Lamp_Emergency_Back", (72, 0, 239.5), (0, 180, 0), intensity=3.5, beam_intensity=130.0)]
    for label, x in (("Lamp_Main_1", 190), ("Lamp_Main_2", 480)):
        receivers.append(lamp("BP_Lamp", label, (x, 0, 239.5), intensity=14.0))
    for label, x, tint in (("Pilot_Mains", 546, (0.1, 1.0, 0.25)), ("Pilot_Load", 529, (0.1, 1.0, 0.25)), ("Pilot_Isolation", 512, (1.0, 0.5, 0.08))):
        receivers.append(lamp("BP_Pilot", label, (x, 161.6, 116), (0, -90, 0), color=color(*tint)))

    # Искри от изгорялата кутия
    receivers.append(place(bp_class("BP_SparkSource"), "Sparks_Broken_Box", (622, 172, 134)))

    # Врата, табло, предмети
    exit_door = door("Exit_Door", (713, -50, 0), "SM_Door_Leaf", leaf=(-7, 0, 0), locked=True, open_angle=-90.0, open_duration=2.8)
    receivers.append(exit_door)

    # Надписът е върху +X. С наклон 90 той гледа нагоре.
    pickup("DA_Flashlight", (245, 38, 5.0), (90, 35, 0))
    pickup("DA_Fuse_10", (212, -178, 86.8), (90, 70, 0))
    pickup("DA_Fuse_20", (318, -153, 2.15), (90, 110, 0))
    lay("DA_Fuse_35", (134, 172, 113.0), (90, -80, 0))
    pickup("DA_Fuse_45", (668, -158, 2.15), (90, 20, 0))
    pickup("DA_Fuse_60", (16, -132, 133.15), (90, 15, 0))
    # Дихателният апарат на Виктор лежи до мястото, където се събужда.
    sign("Breather", (232, -68, 0), 90, "SM_Breather", "В. ДАНЕВ", "Дихателен апарат",
         "В. Данев, електроотсек.\n\nБутилката е празна.\nИндикаторът за газ е зелен: вентилацията е изчистила въздуха.")
    plate("bow", (705.9, 79, 136), 180)
    plate("stern", (0.1, -10, 145), 0)
    return receivers


def build_level():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    path = f"{ROOT}/Maps/L_Electrical"
    if EAL.does_asset_exist(path):
        levels.load_level(path)
        ACTORS.destroy_actors([a for a in ACTORS.get_all_level_actors()
                               if not isinstance(a, (unreal.WorldSettings, unreal.Brush))])
    else:
        levels.new_level(path)

    for name in HALL:
        model(f"SM_{name}", folder="Hall")
    with moved(ELECTRICAL):
        receivers = build_electrical()
    receivers.append(lamp("BP_Lamp", "Lamp_Hall", (870, 0, 239.5), intensity=14.0))
    # Въздухът е общ за цялата подводница.
    receivers.append(place(bp_class("BP_Atmosphere"), "Atmosphere", (350, 0, 0)))
    receivers += build_stairs() + build_next_rooms()
    with moved(ELECTRICAL):
        panel = place(bp_class("BP_FusePanel"), "Fuse_Panel", (430, 199, 138), (0, -90, 0))
        place(unreal.PlayerStart, "Player_Start", (150, -20, 90))
    panel.set_editor_property("receivers", receivers)

    alarm = place(bp_class("BP_AlarmSpeaker"), "Alarm", (350, 0, 230))
    alarm.set_editor_property("quiet_range", unreal.Vector2D(2110, 2430))

    volume = place(unreal.PostProcessVolume, "Post_Process", (350, 0, 120), folder="Lights")
    volume.set_editor_property("unbound", True)
    settings = volume.get_editor_property("settings")
    # Тъмното си остава тъмно. Окото свиква само малко и само със силна светлина.
    for name, value in {
        "auto_exposure_min_brightness": 0.0, "auto_exposure_max_brightness": 1.4, "auto_exposure_speed_up": 2.5, "auto_exposure_speed_down": 1.2, "auto_exposure_bias": 0.0,
        "bloom_intensity": 0.6, "vignette_intensity": 0.45, "motion_blur_amount": 0.0, "film_grain_intensity": 0.25}.items():
        settings.set_editor_property(f"override_{name}", True)
        settings.set_editor_property(name, value)
    volume.set_editor_property("settings", settings)

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", bp_class("BP_NereyGameMode"))
    levels.save_current_level()
    save_layout()


BUILDERS = {"textures": build_textures, "materials": build_materials, "steam_materials": build_steam_materials, "radio_materials": build_radio_materials, "passage_materials": build_passage_materials, "reactor_materials": build_reactor_materials, "missile_materials": build_missile_materials, "ballast_materials": build_ballast_materials, "ballast_blueprints": build_ballast_blueprints, "bridge_blueprints": build_bridge_blueprints, "bridge_materials": build_bridge_materials, "access_materials": build_access_materials, "tower_materials": build_tower_materials, "tower_blueprints": build_tower_blueprints, "arm_materials": build_arm_materials, "hands": build_hands, "models": build_models, "sounds": build_sounds, "icons": build_icons, "items": build_items,
            "ui": build_ui, "blueprints": build_blueprints, "level": build_level}
for step in STEPS:
    BUILDERS[step]()
    unreal.log(f"Prototype step done: {step}")
