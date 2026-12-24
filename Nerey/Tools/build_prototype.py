"""Сглобява загадки 1 и 2: текстури, материали, модели, звуци, предмети, интерфейс, Blueprints и нивото.

ВНИМАНИЕ: пренаписва L_Electrical и WBP_*. Ръчните промени в тях се губят.
Пускане в редактора: Tools > Execute Python Script. Етапите се избират с променливата на средата NEREY_STEPS,
например items,ui,blueprints,level. Без нея минават всички.
"""
import os

import unreal

STEPS = os.environ.get("NEREY_STEPS", "textures,materials,models,sounds,items,ui,blueprints,level").split(",")

ROOT = "/Game/Nerey"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
WBE = unreal.WidgetBlueprintEditorSubsystem
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
SOURCE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceAssets")
DOWNLOADS = os.path.join(SOURCE, "Downloads")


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


def color(r, g, b, a=1.0):
    return unreal.LinearColor(r, g, b, a)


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
        folder = os.path.join(root, model, "textures")
        for name in sorted(os.listdir(folder)):
            stem = name.rsplit(".", 1)[0]
            for kind in ("diff", "nor_gl", "arm"):
                if f"_{kind}_" in stem:
                    found.setdefault(stem.split(f"_{kind}_")[0], {})[kind] = os.path.join(folder, name)
    return found


def build_textures():
    files = {}
    folder = os.path.join(DOWNLOADS, "textures")
    for name in os.listdir(folder):
        files["T_" + name.rsplit(".", 1)[0]] = os.path.join(folder, name)
    for model, kinds in library_textures().items():
        for kind, path in kinds.items():
            files[f"T_{model}_{kind}"] = path
    for name in ("T_Signs", "T_Signs_ARM"):
        files[name] = os.path.join(SOURCE, "Textures", f"{name}.png")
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
    "Rubber": ("scuffed_cement", (0.018, 0.018, 0.019), 0.85, 0.0, 0.0, {"Normal": 0.3, "Tiling": 3.0}),
    "RubberMat": ("scuffed_cement", (0.028, 0.04, 0.034), 0.9, 0.0, 0.0, {"Normal": 0.6, "Tiling": 2.0}),
    "CableGrey": ("scuffed_cement", (0.12, 0.12, 0.115), 0.8, 0.0, 0.0, {"Normal": 0.3, "Tiling": 3.0}),
    "Ceramic": ("scuffed_cement", (0.56, 0.51, 0.41), 0.45, 0.0, 0.0, {"Normal": 0.35, "Tiling": 4.0, "Dirt": 0.7}),
    "Bakelite": ("scuffed_cement", (0.03, 0.016, 0.011), 0.5, 0.0, 0.0, {"Normal": 0.4, "Tiling": 2.0}),
    "Burnt": ("scuffed_cement", (0.014, 0.012, 0.011), 1.1, 0.0, 0.3, {"Tiling": 4.0, "Normal": 1.4}),
    "WatchBody": ("scuffed_cement", (0.03, 0.034, 0.03), 0.6, 0.0, 0.0, {"Normal": 0.5, "Tiling": 10.0}),
    "Strap": ("scuffed_cement", (0.016, 0.016, 0.016), 0.85, 0.0, 0.0, {"Normal": 0.6, "Tiling": 10.0}),
    "Glove": ("scuffed_cement", (0.022, 0.021, 0.02), 0.7, 0.0, 0.0, {"Normal": 1.2, "Tiling": 6.0}),
    "Sleeve": ("denim_fabric_05", (0.028, 0.045, 0.075), 1.0, 0.0, 0.0, {"Normal": 1.3, "Tiling": 6.0}),
}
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


def surface_material():
    """Боя или метал, които се износват: по ръбовете и на петна излиза ръжда, а по ниското има прах и мокри петна."""
    g = Graph("M_Surface")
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
    g.output(g.mul(final, g.lerp(1.0, 0.55, wet)), "BASE_COLOR")
    rough = g.clamp(g.mul((arm[0], "G"), g.scalar("Roughness", 1.0)))
    rough = g.lerp(rough, (rust_arm[0], "G"), mask)
    rough = g.clamp(g.add(rough, g.mul(dirt, 0.14)))
    g.output(g.lerp(rough, 0.06, wet), "ROUGHNESS")
    g.output(g.mul(g.scalar("Metallic", 0.0), g.invert(mask)), "METALLIC")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    flat = g.node("Constant3Vector", constant=color(0, 0, 1))
    detail = g.lerp(flat, (normal[0], "RGB"), g.scalar("Normal", 1.0))
    detail = g.lerp(detail, (rust_normal[0], "RGB"), mask)
    g.output(g.lerp(detail, flat, g.mul(wet, 0.85)), "NORMAL")
    return g.finish(nanite=True)


def prop_material():
    g = Graph("M_Prop")
    diffuse = g.texture("BaseColor", "Textures/T_Signs")
    normal = g.texture("Normal", "/Engine/EngineMaterials/DefaultNormal", None, SAMPLER.SAMPLERTYPE_NORMAL)
    arm = g.texture("ARM", "Textures/T_Signs_ARM", None, SAMPLER.SAMPLERTYPE_MASKS)
    g.output(g.mul((diffuse[0], "RGB"), g.vector("Tint", 1, 1, 1)), "BASE_COLOR")
    g.output((normal[0], "RGB"), "NORMAL")
    g.output((arm[0], "R"), "AMBIENT_OCCLUSION")
    g.output((arm[0], "G"), "ROUGHNESS")
    g.output((arm[0], "B"), "METALLIC")
    return g.finish(nanite=True)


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
DETAIL_GAIN = {"green_metal_rust": 16.0, "scuffed_cement": 6.6, "denim_fabric_05": 7.6, "metal_plate": 28.0}


def surface_instance(name, simple=False):
    """simple: за кубове. Те нямат цвят по върховете и иначе ръждясват целите."""
    texture, rgb, roughness, metallic, wear, extra = SURFACES[name]
    path = f"Textures/T_{texture}"
    title = f"MI_Simple_{name}" if simple else f"MI_{name}"
    instance(title, asset("Materials/M_Surface"),
             {"BaseColor": f"{path}_diffuse", "BaseNormal": f"{path}_nor_dx", "BaseARM": f"{path}_arm"}, {"Color": rgb},
             {"Roughness": roughness, "Metallic": metallic, "Wear": wear * 0.5 if simple else wear,
              "EdgeWear": 0.42 if wear > 0.1 and not simple else 0.0, "DetailGain": DETAIL_GAIN[texture], **extra})


SIMPLE = ("Steel", "DarkSteel", "PaintLower", "PaintUpper", "PaintGrey", "PaintDoor", "PaintStripe", "Galvanized", "Ceramic", "Sleeve",
          "PipeBrown", "RubberMat", "Rubber", "Floor", "Brass")


def build_simple():
    """Материалите на простите форми от етап А."""
    for name in SIMPLE:
        surface_instance(name, simple=True)


def build_materials():
    surface_material()
    prop, glass = prop_material(), glass_material()
    for make in (glow_material, spark_material, label_material, smoke_material):
        make()
    for name in SURFACES:
        surface_instance(name)
    build_simple()
    instance("MI_Signs", prop)
    for name in library_textures():
        path = f"Textures/T_{name}"
        instance(f"MI_PH_{name}", prop, {"BaseColor": f"{path}_diff", "Normal": f"{path}_nor_gl", "ARM": f"{path}_arm"})
    instance("MI_RedGlass", glass, None, {"Color": (0.6, 0.012, 0.008)}, {"Opacity": 0.3})
    instance("MI_ClearGlass", glass)


# ---------------------------------------------------------------- Модели

def slot_material(slot):
    if slot == "Glow":
        return asset("Materials/M_Glow")
    if slot.endswith("_glass"):
        return asset("Materials/MI_ClearGlass")
    return asset(f"Materials/MI_{slot}")


def build_models():
    folder = os.path.join(SOURCE, "Models")
    files = {name[:-4]: os.path.join(folder, name) for name in sorted(os.listdir(folder)) if name.endswith(".fbx")}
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
        mesh.set_editor_property("nanite_settings", nanite)
        save(mesh)


# ---------------------------------------------------------------- Звуци

LOOPS = {"S_Alarm": 0.35, "S_Rumble": 1.0, "S_Hum": 1.0}
FLAT = ("S_Step", "S_Switch")


def build_sounds():
    folder = os.path.join(SOURCE, "Audio")
    names = [n[:-4] for n in sorted(os.listdir(folder)) if n.endswith(".wav")]
    import_files({n: os.path.join(folder, f"{n}.wav") for n in names}, "Audio")

    room = create("Audio/SA_Compartment", unreal.SoundAttenuation, unreal.SoundAttenuationFactory())
    settings = room.get_editor_property("attenuation")
    settings.set_editor_properties({
        "attenuate": True, "spatialize": True, "falloff_distance": 1400.0, "attenuation_shape_extents": unreal.Vector(120, 0, 0),
        "distance_algorithm": unreal.AttenuationDistanceModel.NATURAL_SOUND, "enable_reverb_send": True})
    room.set_editor_property("attenuation", settings)
    save(room)

    reverb = create("Audio/RE_Compartment", unreal.ReverbEffect, unreal.ReverbEffectFactory())
    reverb.set_editor_properties({"gain": 0.3, "decay_time": 1.1, "density": 1.0, "diffusion": 0.7, "decay_hf_ratio": 0.6, "reflections_gain": 0.15})
    save(reverb)

    for name in names:
        wave = asset(f"Audio/{name}")
        if name in LOOPS:
            wave.set_editor_properties({"looping": True, "volume": LOOPS[name]})
        elif not name.startswith(FLAT):
            wave.set_editor_property("attenuation_settings", room)
        save(wave)


# ---------------------------------------------------------------- Предмети

LOGBOOK = """Ден 58
ЦЕРБЕР за втори път прие учение за истинска война.

Ден 63
Докладвах за дефекта. Чакам отговор от щаба.

Ден 70
Ако нещо се случи с нас, оставих запис в радиорубката. Не вярвайте на машината."""


def build_items():
    def item(name, title, kind, value, label, mesh):
        data = create(f"Items/{name}", unreal.ItemDefinition, unreal.DataAssetFactory())
        data.set_editor_properties({
            "display_name": title, "kind": kind, "value": value, "label": label, "mesh": asset(f"Models/{mesh}"),
            "material": None, "mesh_scale": unreal.Vector(1, 1, 1), "label_offset": 2.12 if kind == "Fuse" else 0.0})
        save(data)

    for amps in (10, 20, 35, 45, 60):
        item(f"DA_Fuse_{amps}", f"Бушон {amps} A", "Fuse", amps, f"{amps} A", "SM_Fuse")
    # Загадка 2. Ключът и картата още са прости кутии.
    def simple(name, title, kind, value, size, material):
        data = create(f"Items/{name}", unreal.ItemDefinition, unreal.DataAssetFactory())
        data.set_editor_properties({
            "display_name": title, "kind": kind, "value": value, "mesh": CUBE, "material": asset(f"Materials/{material}"),
            "mesh_scale": vec([s / 100 for s in size])})
        save(data)

    simple("DA_Key_1", "Ключ 1", "Key", 1, (3, 9, 1.5), "MI_Simple_Brass")
    simple("DA_AccessCard", "Карта за достъп", "Card", 0, (0.4, 8.6, 5.4), "MI_Simple_PaintStripe")
    item("DA_Logbook", "Дневник на капитана", "Document", 0, "", "SM_binder_notebook")
    logbook = asset("Items/DA_Logbook")
    logbook.set_editor_property("document", LOGBOOK)
    save(logbook)
    item("DA_Flashlight", "Фенер", "Flashlight", 0, "", "SM_small_plastic_torch")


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
    for name in ("WBP_HUD", "WBP_ItemSlot", "WBP_Screen", "WBP_Watch", "WBP_Label", "WBP_Document"):
        if EAL.does_asset_exist(f"{ROOT}/UI/{name}"):
            EAL.delete_asset(f"{ROOT}/UI/{name}")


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
    watch.text("TimeText", column, "60:00", 104, (1.0, 0.12, 0.05), slot={"horizontal_alignment": CENTER})
    message = watch.text("MessageText", column, "ЦЕРБЕР", 19, (1.0, 0.45, 0.1), slot={"horizontal_alignment": FILL})
    message.set_editor_property("auto_wrap_text", True)
    watch.finish()

    entry = Widget("WBP_ItemSlot", unreal.ItemSlotWidget)
    frame = entry.add("Frame", unreal.Border, None, {"padding": unreal.Margin(18, 9, 18, 9)})
    entry.text("NameText", frame, "Бушон", 18)
    entry.finish()

    hud = Widget("WBP_HUD", unreal.HUDWidget)
    canvas = hud.add("Canvas", unreal.CanvasPanel)
    canvas.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    hud.add("Crosshair", unreal.Image, canvas, {"color_and_opacity": color(1, 1, 1, 0.75)},
            anchored(0.5, 0.5, 0.5, 0.5, 0, 0, 4, 4, (0.5, 0.5)))
    shadow = {"shadow_offset": unreal.Vector2D(1.5, 1.5), "shadow_color_and_opacity": color(0, 0, 0, 0.9)}
    for name, x, y, size in (("PromptText", 0.5, 0.57, 22), ("HintText", 0.5, 0.08, 20)):
        hud.text(name, canvas, "", size, (0.95, 0.95, 0.9),
                 slot=anchored(x, y, x, y, align=(0.5, 0.5), auto=True)).set_editor_properties(shadow)
    hud.add("ItemsBox", unreal.HorizontalBox, canvas, None, anchored(0.5, 1, 0.5, 1, 0, -36, 0, 0, (0.5, 1.0), True))
    # Клепачите покриват по половин екран и се свиват към ръба.
    for name, y0, y1, pivot in (("UpperEyelid", 0.0, 0.5, 0.0), ("LowerEyelid", 0.5, 1.0, 1.0)):
        hud.add(name, unreal.Image, canvas, {
            "color_and_opacity": color(0, 0, 0), "render_transform_pivot": unreal.Vector2D(0.5, pivot)},
            anchored(0, y0, 1, y1, 0, 0, 0, 0))
    hud.finish()
    slot_class = unreal.load_object(None, f"{ROOT}/UI/WBP_ItemSlot.WBP_ItemSlot_C")
    unreal.get_default_object(hud.bp.generated_class()).set_editor_property("item_slot_class", slot_class)
    save(hud.bp)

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
    for name, title in (("ResumeButton", "Продължи"), ("RestartButton", "Рестарт"), ("QuitButton", "Изход")):
        button = screen.add(name, unreal.Button, column, {"background_color": color(0.16, 0.17, 0.17)},
                            {"horizontal_alignment": FILL, "padding": unreal.Margin(0, 7, 0, 7)})
        caption = screen.text(f"{name}Text", button, title, 24)
        caption.get_editor_property("slot").set_editor_property("padding", unreal.Margin(90, 9, 90, 9))
    screen.finish()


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


def build_blueprints():
    bp, cdo = blueprint("BP_NereyCharacter", unreal.NereyCharacter)
    cdo.set_editor_properties({"flashlight_sound": asset("Audio/S_Switch"), "step_sounds": sounds("S_Step")})
    cdo.get_editor_property("watch").set_editor_properties({
        "screen_class": bp_class("WBP_Watch", "UI"), "parts": [asset("Models/SM_Arm"), asset("Models/SM_Watch")]})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_NereyPlayerController", unreal.NereyPlayerController)
    cdo.set_editor_properties({"hud_class": bp_class("WBP_HUD", "UI"), "screen_class": bp_class("WBP_Screen", "UI"),
                               "document_class": bp_class("WBP_Document", "UI")})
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
    for part in cdo.get_editor_property("body"):
        part.set_material(0, asset("Materials/MI_Simple_DarkSteel"))
    cdo.get_editor_property("door").set_material(0, asset("Materials/MI_Simple_PaintGrey"))
    for button in cdo.get_editor_property("buttons"):
        button.set_material(0, asset("Materials/MI_Simple_Rubber"))
    cdo.get_editor_property("lamp").set_material(0, asset("Materials/M_Glow"))
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_Lamp", unreal.NereyLamp)
    shape_up(cdo.get_editor_property("glass"), "SM_Ceiling_Lamp_Glass")
    shape_up(cdo.get_editor_property("housing"), "SM_Ceiling_Lamp")
    cdo.get_editor_property("light").set_editor_properties({
        "relative_location": unreal.Vector(0, 0, -24), "relative_rotation": unreal.Rotator(0, 0, 0), "source_length": 100.0, "source_radius": 3.0})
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

    bp, cdo = blueprint("BP_Atmosphere", unreal.NereyAtmosphere)
    cdo.set_editor_properties({"creak_sounds": sounds("S_Creak"), "reverb": asset("Audio/RE_Compartment")})
    cdo.get_editor_property("rumble").set_editor_property("sound", asset("Audio/S_Rumble"))
    cdo.get_editor_property("hum").set_editor_property("sound", asset("Audio/S_Hum"))
    cdo.get_editor_property("fog").set_editor_properties({
        "fog_height_falloff": 0.001, "fog_max_opacity": 1.0, "fog_inscattering_luminance": color(0, 0, 0), "enable_volumetric_fog": True, "volumetric_fog_distance": 1400.0,
        "volumetric_fog_scattering_distribution": 0.45, "volumetric_fog_extinction_scale": 1.0})
    finish_blueprint(bp)


# ---------------------------------------------------------------- Нивото
# Стаята е по X от 0 до 700, по Y от -200 до 200 и висока 240 см. Вратата е в края, при X = 700.
# Формите идват от Tools/models/room.py и вече са в тези координати.

ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def vec(v):
    return unreal.Vector(*v)


def place(actor_class, label, location, rotation=(0, 0, 0), folder="Gameplay"):
    pitch, yaw, roll = rotation
    actor = ACTORS.spawn_actor_from_class(actor_class, vec(location), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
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


def door(label, hinge, leaf_model, **props):
    actor = place(bp_class("BP_HingedDoor"), label, hinge)
    shape_up(actor.get_editor_property("leaf"), leaf_model, (0, 0, 0))
    actor.set_editor_properties(props)
    return actor


# Модели, направени направо на мястото си.
ROOM = ("Hull_Left", "Hull_Right", "Ceiling", "Ribs", "Floor", "Wall_Back", "Wall_Door", "Pipes_Left", "Pipes_Right", "Bench", "Tool_Board",
        "Locker", "Control_Cabinet", "Broken_Box", "Junction_Box", "Extinguisher",
        "Hall_Ceiling", "Hall_Ribs", "Hall_Floor", "Hall_Pipes")
ROOM_THIN = ("Cables", "Signs")

# Предмети от Poly Haven: (модел, място, завъртане pitch/yaw/roll)
PROPS = (
    ("metal_toolbox", (262, -168, 84.7), (0, 4, 0)), ("vintage_spacecraft_instrument", (322, -180, 84.7), (0, -6, 0)),
    ("retro_multimeter", (292, -150, 84.7), (0, 14, 0)), ("clipboard", (228, -146, 84.7), (0, 74, 0)), ("binder_notebook", (196, -150, 84.7), (0, -12, 0)),
    ("pipe_wrench", (229, -191, 108.5), (0, 0, 0)), ("combination_wrench", (262, -191, 115), (0, 0, 0)), ("flathead_screwdriver", (283, -190.6, 122), (0, 0, 0)),
    ("metal_stool_02", (62, -160, 0), (0, 25, 0)), ("life_jacket", (62, -188, 72), (0, 180, 0)),
    ("Case", (612, -150, 0.2), (0, 90, 0)), ("Case", (610, -149, 30.6), (0, 86, 0)),
    ("metal_jerrycan", (34, 168, 0), (0, 32, 0)), ("old_gas_mask", (196, -92, 8), (0, 60, 84)),
)


def box(label, center, size, material, folder):
    """Проста форма за етап А."""
    actor = place(unreal.StaticMeshActor, label, center, folder=folder)
    actor.static_mesh_component.set_static_mesh(CUBE)
    actor.static_mesh_component.set_material(0, asset(f"Materials/MI_Simple_{material}"))
    actor.set_actor_scale3d(vec([s / 100 for s in size]))
    return actor


def sign(label, location, yaw, size, font_size, text, title="", document="", ink=(0.02, 0.02, 0.02), paper=(0.62, 0.58, 0.46)):
    actor = place(unreal.ReadableSign, label, location, (0, yaw, 0), "Signs")
    actor.get_editor_property("label").set_editor_properties({"text_color": color(*ink), "back_color": color(*paper)})
    actor.get_editor_property("board").set_material(0, asset("Materials/MI_Simple_DarkSteel"))
    actor.set_editor_properties({"text": text, "title": title, "document": document, "size": unreal.Vector2D(*size), "font_size": font_size})
    return actor


# Загадка 2. Коридорът е по X от 714 до 1020 и по Y от -100 до 100. Столовата е при отрицателно Y, каютата при положително.
# Крайната врата е копие на вратата на електроотсека, преместено с NEXT_DOOR по X.
NEXT_DOOR = 314
ROOMS = (("Canteen", -1, 430), ("Cabin", 1, 330))
FURNITURE = (
    ("Canteen_Table", (775, -300, 74), (70, 190, 4), "Steel"), ("Canteen_Table_Leg_1", (775, -225, 36), (50, 6, 72), "DarkSteel"),
    ("Canteen_Table_Leg_2", (775, -375, 36), (50, 6, 72), "DarkSteel"), ("Canteen_Bench", (835, -300, 44), (30, 190, 4), "PaintLower"),
    ("Canteen_Bench_Leg_1", (835, -225, 21), (24, 6, 42), "DarkSteel"), ("Canteen_Bench_Leg_2", (835, -375, 21), (24, 6, 42), "DarkSteel"),
    ("Canteen_Counter", (985, -335, 45), (46, 180, 90), "Galvanized"), ("Canteen_Mug_1", (760, -260, 81), (8, 8, 10), "Ceramic"),
    ("Canteen_Mug_2", (788, -330, 80), (8, 8, 8), "Ceramic"), ("Canteen_Tray", (780, -295, 77), (28, 38, 2), "Steel"),
    ("Cabin_Bunk", (763, 230, 22), (74, 192, 44), "PaintLower"), ("Cabin_Mattress", (763, 230, 50), (68, 186, 12), "Sleeve"),
    ("Cabin_Pillow", (763, 302, 60), (52, 34, 9), "Ceramic"), ("Cabin_Desk", (975, 262, 73), (66, 124, 4), "PipeBrown"),
    ("Cabin_Desk_Side_1", (975, 204, 35), (60, 5, 71), "PipeBrown"), ("Cabin_Desk_Side_2", (975, 320, 35), (60, 5, 71), "PipeBrown"),
    ("Cabin_Safe_Stand", (866, 310, 45), (58, 38, 90), "PaintGrey"),
)


def build_next_rooms():
    """Коридорът, столовата, каютата и краят. Връща лампите, които чакат тока."""
    for name, side, depth in ROOMS:
        # Стена към коридора с отвор 90 x 200 между двете ребра.
        y = side * 106
        box(f"{name}_Wall_Hall_1", (767, y, 121), (106, 12, 250), "PaintUpper", name)
        box(f"{name}_Wall_Hall_2", (966, y, 121), (112, 12, 250), "PaintUpper", name)
        box(f"{name}_Wall_Hall_Top", (865, y, 223), (90, 12, 46), "PaintUpper", name)
        middle, length = side * (100 + depth) / 2, depth - 100
        box(f"{name}_Floor", (866, middle, -5), (306, length, 10), "RubberMat", name)
        box(f"{name}_Ceiling", (866, middle, 246), (306, length, 12), "PaintUpper", name)
        box(f"{name}_Wall_Back", (719, middle, 121), (12, length, 250), "PaintUpper", name)
        box(f"{name}_Wall_Front", (1014, middle, 121), (12, length, 250), "PaintUpper", name)
        box(f"{name}_Wall_Far", (866, side * (depth + 6), 121), (306, 12, 250), "PaintUpper", name)
    for label, center, size, material in FURNITURE:
        box(label, center, size, material, label.split("_")[0])

    # Началото на коридора с пара: играта свършва тук.
    model("SM_Wall_Door", (NEXT_DOOR, 0, 0), folder="Hall", label="Steam_Wall_Door")
    box("Steam_Floor", (1158, 0, -5), (284, 224, 10), "Floor", "Hall")
    box("Steam_Ceiling", (1167, 0, 246), (266, 224, 12), "PaintUpper", "Hall")
    for side in (-1, 1):
        box(f"Steam_Wall_{side}", (1167, side * 106, 121), (266, 12, 250), "PaintLower", "Hall")
    box("Steam_Wall_End", (1306, 0, 121), (12, 224, 250), "PaintLower", "Hall")
    door("Steam_Door", (706 + NEXT_DOOR, -50, 0), "SM_Door_Leaf", locked=True, open_angle=-95.0, open_duration=2.8,
         required_item=asset("Items/DA_AccessCard"), locked_text="Заключена. Трябва карта за достъп.")
    zone = place(unreal.EndZone, "End_Zone", (850 + NEXT_DOOR, 0, 100))
    zone.set_actor_scale3d(unreal.Vector(0.8, 2.2, 2.4))

    cabin_door = door("Cabin_Door", (821, 106, 0), "SM_Locker_Door", open_angle=95.0, open_duration=0.9, open_sound=asset("Audio/S_Locker"))
    leaf = cabin_door.get_editor_property("leaf")
    leaf.set_static_mesh(CUBE)
    leaf.set_material(0, asset("Materials/MI_Simple_PaintDoor"))
    leaf.set_editor_properties({"relative_location": unreal.Vector(44, 0, 99.5), "relative_scale3d": unreal.Vector(0.88, 0.05, 1.98)})

    # Табели. Лицето на табелата е по +X, затова yaw показва накъде гледа.
    dark, light = (0.012, 0.014, 0.016), (0.7, 0.68, 0.6)
    sign("Sign_Cabin", (772, 99.8, 150), -90, (34, 10), 72, "КАПИТАН", ink=light, paper=dark)
    sign("Sign_Canteen", (965, -99.8, 150), 90, (34, 10), 72, "СТОЛОВА", ink=light, paper=dark)
    sign("Sign_Steam", (1019.5, 79, 150), 180, (27, 14), 34, "КОРИДОР С ПАРА\nДостъп с карта", ink=light, paper=(0.3, 0.025, 0.02))
    sign("Launch_Plate", (906, -429.8, 150), 90, (64, 32), 50, "НЕРЕЙ\nСпусната на вода 14.09.2019\nЕкипаж 84", paper=(0.5, 0.36, 0.14))
    sign("Patrol_Schedule", (1007.8, -190, 150), 180, (36, 44), 66, "ГРАФИК\n\nНачало на\nпатрула:\n15.10")
    sign("Captain_Photo", (1007.8, 165, 150), 180, (34, 26), 46, "[снимка]\n\nРожден ден на\nкапитана, 22.03")
    clue = "Кодът е денят, в който „Нерей“ за пръв път докосна водата."
    sign("Safe_Note", (965, 329.8, 135), -90, (32, 20), 34, "Кодът е денят, в който\n„Нерей“ за пръв път\nдокосна водата.", "Бележка", clue)

    # Сейфът и трите неща в него
    place(bp_class("BP_CodeSafe"), "Safe", (866, 329.8, 115), (0, -90, 0))
    pickup("DA_Logbook", (852, 311, 94.3), (0, 0, 0))
    pickup("DA_Key_1", (880, 303, 95.0), (0, -90, 0))
    pickup("DA_AccessCard", (880, 321, 97.2), (0, -90, 0))
    return [lamp("BP_Lamp", f"Lamp_{name}", (866, y, 239.5), intensity=14.0) for name, y in (("Canteen", -270), ("Cabin", 215))]


def pickup(item, location, rotation):
    actor = place(bp_class("BP_ItemPickup"), item.replace("DA_", "Item_"), location, rotation, "Items")
    actor.set_editor_property("item", asset(f"Items/{item}"))


def build_level():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    path = f"{ROOT}/Maps/L_Electrical"
    if EAL.does_asset_exist(path):
        levels.load_level(path)
        ACTORS.destroy_actors([a for a in ACTORS.get_all_level_actors()
                               if not isinstance(a, (unreal.WorldSettings, unreal.Brush))])
    else:
        levels.new_level(path)

    for name in ROOM:
        model(f"SM_{name}")
    for name in ROOM_THIN:
        model(f"SM_{name}", solid=False)
    for i, (name, location, rotation) in enumerate(PROPS):
        model(f"SM_{name}", location, rotation, "Props", label=f"{name}_{i}")
    door("Locker_Door", (88, 155, 0), "SM_Locker_Door", open_angle=-105.0, open_duration=0.9, open_sound=asset("Audio/S_Locker"))

    # Светлина
    # Двете сигнални лампи се въртят в противофаза.
    receivers = [lamp("BP_Beacon", "Lamp_Emergency", (604, 0, 239.5)),
                 lamp("BP_Beacon", "Lamp_Emergency_Back", (72, 0, 239.5), (0, 180, 0), intensity=3.5, beam_intensity=130.0)]
    for label, x in (("Lamp_Main_1", 190), ("Lamp_Main_2", 480), ("Lamp_Hall", 870)):
        receivers.append(lamp("BP_Lamp", label, (x, 0, 239.5), intensity=14.0))
    for label, x, tint in (("Pilot_Mains", 546, (0.1, 1.0, 0.25)), ("Pilot_Load", 529, (0.1, 1.0, 0.25)), ("Pilot_Isolation", 512, (1.0, 0.5, 0.08))):
        receivers.append(lamp("BP_Pilot", label, (x, 161.6, 116), (0, -90, 0), color=color(*tint)))

    # Въздух: дим, фон, скърцане, искри от изгорялата кутия
    receivers.append(place(bp_class("BP_Atmosphere"), "Atmosphere", (350, 0, 0)))
    receivers.append(place(bp_class("BP_SparkSource"), "Sparks_Broken_Box", (622, 172, 134)))

    # Врата, табло, предмети
    exit_door = door("Exit_Door", (706, -50, 0), "SM_Door_Leaf", locked=True, open_angle=-95.0, open_duration=2.8)
    receivers.append(exit_door)
    receivers += build_next_rooms()
    panel = place(bp_class("BP_FusePanel"), "Fuse_Panel", (430, 199, 138), (0, -90, 0))
    panel.set_editor_property("receivers", receivers)

    # Надписът е върху +X. С наклон 90 той гледа нагоре.
    pickup("DA_Flashlight", (245, 38, 5.0), (90, 35, 0))
    pickup("DA_Fuse_10", (212, -178, 86.8), (90, 70, 0))
    pickup("DA_Fuse_20", (318, -153, 2.15), (90, 110, 0))
    pickup("DA_Fuse_35", (132, 172, 115.05), (90, -80, 0))
    pickup("DA_Fuse_45", (668, -158, 2.15), (90, 20, 0))
    pickup("DA_Fuse_60", (16, -132, 133.15), (90, 15, 0))

    place(unreal.PlayerStart, "Player_Start", (150, -20, 90))
    place(bp_class("BP_AlarmSpeaker"), "Alarm", (350, 0, 230))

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


BUILDERS = {"textures": build_textures, "materials": build_materials, "simple": build_simple, "models": build_models, "sounds": build_sounds, "items": build_items,
            "ui": build_ui, "blueprints": build_blueprints, "level": build_level}
for step in STEPS:
    BUILDERS[step]()
    unreal.log(f"Prototype step done: {step}")
