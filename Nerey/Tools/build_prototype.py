"""Сглобява прототипа на загадка 1: материали, звуци, предмети, интерфейс, Blueprints и нивото.

ВНИМАНИЕ: пренаписва L_Electrical и WBP_*. Ръчните промени в тях се губят.
Пускане в редактора: Tools > Execute Python Script. Етапите се избират със STEPS.
"""
import os

import unreal

STEPS = globals().get("STEPS", ("materials", "sounds", "items", "ui", "blueprints", "level"))

ROOT = "/Game/Nerey"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
WBE = unreal.WidgetBlueprintEditorSubsystem
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
CYLINDER = unreal.load_asset("/Engine/BasicShapes/Cylinder")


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


# ---------------------------------------------------------------- Материали

SURFACES = {
    # име: (цвят, грапавост, металност)
    "Wall": ((0.17, 0.21, 0.19), 0.6, 0.0),
    "Ceiling": ((0.22, 0.23, 0.22), 0.7, 0.0),
    "Floor": ((0.11, 0.115, 0.12), 0.45, 0.0),
    "Metal": ((0.32, 0.33, 0.34), 0.38, 1.0),
    "DarkMetal": ((0.07, 0.075, 0.08), 0.45, 0.6),
    "Panel": ((0.14, 0.17, 0.2), 0.5, 0.2),
    "Pipe": ((0.24, 0.2, 0.12), 0.5, 0.3),
    "Cable": ((0.012, 0.012, 0.012), 0.6, 0.0),
    "Red": ((0.45, 0.02, 0.015), 0.4, 0.0),
    "Wood": ((0.16, 0.09, 0.045), 0.7, 0.0),
    "Fuse": ((0.62, 0.58, 0.5), 0.35, 0.0),
    "Flashlight": ((0.75, 0.42, 0.03), 0.4, 0.0),
    "Sleeve": ((0.03, 0.045, 0.07), 0.9, 0.0),
}


def new_material(name):
    material = create(f"Materials/{name}", unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(material)
    return material


def build_materials():
    prop = unreal.MaterialProperty

    base = new_material("M_Surface")
    for i, (param, target, default) in enumerate((
            ("Color", prop.MP_BASE_COLOR, None), ("Roughness", prop.MP_ROUGHNESS, 0.5), ("Metallic", prop.MP_METALLIC, 0.0))):
        kind = unreal.MaterialExpressionVectorParameter if default is None else unreal.MaterialExpressionScalarParameter
        node = MEL.create_material_expression(base, kind, -400, i * 200)
        node.set_editor_property("parameter_name", param)
        node.set_editor_property("default_value", color(0.5, 0.5, 0.5) if default is None else default)
        MEL.connect_material_property(node, "", target)
    MEL.recompile_material(base)
    save(base)

    glow = new_material("M_Glow")
    glow.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    tint = MEL.create_material_expression(glow, unreal.MaterialExpressionVectorParameter, -600, 0)
    tint.set_editor_property("parameter_name", "Color")
    tint.set_editor_property("default_value", color(1, 1, 1))
    power = MEL.create_material_expression(glow, unreal.MaterialExpressionScalarParameter, -600, 250)
    power.set_editor_property("parameter_name", "Glow")
    power.set_editor_property("default_value", 1.0)
    # Угасената лампа остава леко видима като стъкло.
    floor = MEL.create_material_expression(glow, unreal.MaterialExpressionAdd, -400, 250)
    floor.set_editor_property("const_b", 0.004)
    MEL.connect_material_expressions(power, "", floor, "A")
    mul = MEL.create_material_expression(glow, unreal.MaterialExpressionMultiply, -200, 0)
    MEL.connect_material_expressions(tint, "", mul, "A")
    MEL.connect_material_expressions(floor, "", mul, "B")
    MEL.connect_material_property(mul, "", prop.MP_EMISSIVE_COLOR)
    MEL.recompile_material(glow)
    save(glow)

    label = new_material("M_Label")
    texture = MEL.create_material_expression(label, unreal.MaterialExpressionTextureSampleParameter2D, -400, 0)
    texture.set_editor_property("parameter_name", "SlateUI")
    MEL.connect_material_property(texture, "RGB", prop.MP_BASE_COLOR)
    rough = MEL.create_material_expression(label, unreal.MaterialExpressionConstant, -400, 300)
    rough.set_editor_property("r", 0.55)
    MEL.connect_material_property(rough, "", prop.MP_ROUGHNESS)
    MEL.recompile_material(label)
    save(label)

    for name, (rgb, roughness, metallic) in SURFACES.items():
        inst = create(f"Materials/MI_{name}", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(inst, base)
        MEL.set_material_instance_vector_parameter_value(inst, "Color", color(*rgb))
        MEL.set_material_instance_scalar_parameter_value(inst, "Roughness", roughness)
        MEL.set_material_instance_scalar_parameter_value(inst, "Metallic", metallic)
        MEL.update_material_instance(inst)
        save(inst)

    spark = create("Materials/MI_Spark", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(spark, glow)
    MEL.set_material_instance_vector_parameter_value(spark, "Color", color(0.55, 0.75, 1.0))
    MEL.set_material_instance_scalar_parameter_value(spark, "Glow", 60.0)
    MEL.update_material_instance(spark)
    save(spark)


# ---------------------------------------------------------------- Звуци

def build_sounds():
    source = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceAssets", "Audio")
    tasks = []
    for name in sorted(os.listdir(source)):
        task = unreal.AssetImportTask()
        task.filename = os.path.join(source, name)
        task.destination_path = f"{ROOT}/Audio"
        task.automated = True
        task.replace_existing = True
        task.save = True
        tasks.append(task)
    TOOLS.import_asset_tasks(tasks)
    alarm = asset("Audio/S_Alarm")
    alarm.set_editor_property("looping", True)
    alarm.set_editor_property("volume", 0.35)
    save(alarm)


# ---------------------------------------------------------------- Предмети

def build_items():
    def item(name, title, kind, value, label, mesh, material, scale):
        data = create(f"Items/{name}", unreal.ItemDefinition, unreal.DataAssetFactory())
        data.set_editor_properties({
            "display_name": title, "kind": kind, "value": value, "label": label, "mesh": mesh,
            "material": asset(f"Materials/{material}"), "mesh_scale": unreal.Vector(*scale)})
        save(data)

    for amps in (10, 20, 35, 45, 60):
        item(f"DA_Fuse_{amps}", f"Бушон {amps} A", "Fuse", amps, f"{amps} A", CUBE, "MI_Fuse", (0.04, 0.06, 0.12))
    item("DA_Flashlight", "Фенер", "Flashlight", 0, "", CYLINDER, "MI_Flashlight", (0.05, 0.05, 0.2))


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
    for name in ("WBP_HUD", "WBP_ItemSlot", "WBP_Screen", "WBP_Watch", "WBP_Label"):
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


def paint(component, material):
    component.set_material(0, asset(f"Materials/{material}"))


def build_blueprints():
    bp, cdo = blueprint("BP_NereyCharacter", unreal.NereyCharacter)
    cdo.set_editor_property("flashlight_sound", asset("Audio/S_Switch"))
    watch = cdo.get_editor_property("watch")
    watch.set_editor_properties({
        "screen_class": bp_class("WBP_Watch", "UI"),
        "forearm_material": asset("Materials/MI_Sleeve"), "casing_material": asset("Materials/MI_DarkMetal")})
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_NereyPlayerController", unreal.NereyPlayerController)
    cdo.set_editor_properties({"hud_class": bp_class("WBP_HUD", "UI"), "screen_class": bp_class("WBP_Screen", "UI")})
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
        "fuse_sound": asset("Audio/S_Fuse"), "lever_sound": asset("Audio/S_Lever"), "spark_sound": asset("Audio/S_Spark")})
    paint(cdo.get_editor_property("cabinet"), "MI_Panel")
    for socket in cdo.get_editor_property("sockets"):
        paint(socket, "MI_DarkMetal")
    paint(cdo.get_editor_property("lever"), "MI_Red")
    paint(cdo.get_editor_property("spark_mesh"), "MI_Spark")
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_Lamp", unreal.NereyLamp)
    glass = cdo.get_editor_property("glass")
    glass.set_static_mesh(CUBE)
    paint(glass, "M_Glow")
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_HingedDoor", unreal.HingedDoor)
    cdo.set_editor_property("open_sound", asset("Audio/S_Door"))
    leaf = cdo.get_editor_property("leaf")
    leaf.set_static_mesh(CUBE)
    paint(leaf, "MI_Metal")
    finish_blueprint(bp)

    bp, cdo = blueprint("BP_AlarmSpeaker", unreal.AlarmSpeaker)
    cdo.get_editor_property("audio").set_editor_property("sound", asset("Audio/S_Alarm"))
    finish_blueprint(bp)


# ---------------------------------------------------------------- Нивото
# Стаята е по X от 0 до 700, по Y от -200 до 200 и висока 240 см. Вратата е в края, при X = 700.

ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def vec(v):
    return unreal.Vector(*v)


def place(actor_class, label, location, rotation=(0, 0, 0), folder="Gameplay"):
    pitch, yaw, roll = rotation
    actor = ACTORS.spawn_actor_from_class(actor_class, vec(location), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


def shape(label, center, size, material, mesh=None, rotation=(0, 0, 0), folder="Room"):
    actor = place(unreal.StaticMeshActor, label, center, rotation, folder)
    component = actor.static_mesh_component
    component.set_static_mesh(mesh or CUBE)
    component.set_material(0, asset(f"Materials/MI_{material}"))
    actor.set_actor_scale3d(vec([s / 100.0 for s in size]))
    return actor


def pipe(label, start, end, radius, material="Pipe"):
    """Тръба по една от осите."""
    center = [(a + b) / 2 for a, b in zip(start, end)]
    delta = [abs(b - a) for a, b in zip(start, end)]
    axis = delta.index(max(delta))
    rotation = ((90, 0, 0), (0, 0, 90), (0, 0, 0))[axis]
    shape(label, center, (radius * 2, radius * 2, delta[axis]), material, CYLINDER, rotation, "Pipes")


def lamp(label, center, size, emergency=False, tint=None, intensity=None, glow=None, drop=25):
    actor = place(bp_class("BP_Lamp"), label, center, folder="Lights")
    actor.set_actor_scale3d(vec([s / 100.0 for s in size]))
    props = {"emergency": emergency}
    if tint:
        props["color"] = color(*tint)
    if intensity:
        props["intensity"] = intensity
    if glow:
        props["glass_glow"] = glow
    # Светлината е малко под стъклото, за да не прави ярко петно на тавана.
    actor.get_editor_property("light").set_editor_property("relative_location", unreal.Vector(0, 0, -drop / (size[2] / 100.0)))
    actor.set_editor_properties(props)
    return actor


def door(label, hinge, leaf_center, leaf_size, material, **props):
    actor = place(bp_class("BP_HingedDoor"), label, hinge)
    leaf = actor.get_editor_property("leaf")
    leaf.set_editor_property("relative_location", vec(leaf_center))
    leaf.set_editor_property("relative_scale3d", vec([s / 100.0 for s in leaf_size]))
    paint(leaf, f"MI_{material}")
    actor.set_editor_properties(props)
    return actor


def build_level():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    path = f"{ROOT}/Maps/L_Electrical"
    if EAL.does_asset_exist(path):
        levels.load_level(path)
        ACTORS.destroy_actors([a for a in ACTORS.get_all_level_actors()
                               if not isinstance(a, (unreal.WorldSettings, unreal.Brush))])
    else:
        levels.new_level(path)

    # Стаята
    shape("Floor", (350, 0, -10), (740, 440, 20), "Floor")
    shape("Ceiling", (350, 0, 250), (740, 440, 20), "Ceiling")
    shape("Wall_Left", (350, -210, 120), (740, 20, 240), "Wall")
    shape("Wall_Right", (350, 210, 120), (740, 20, 240), "Wall")
    shape("Wall_Back", (-10, 0, 120), (20, 400, 240), "Wall")
    shape("Wall_Door_L", (710, -125, 120), (20, 150, 240), "Wall")
    shape("Wall_Door_R", (710, 125, 120), (20, 150, 240), "Wall")
    shape("Wall_Door_Top", (710, 0, 222.5), (20, 100, 35), "Wall")
    for y in (-54, 54):
        shape(f"Door_Frame_{'L' if y < 0 else 'R'}", (698, y, 104), (10, 8, 208), "DarkMetal")
    shape("Door_Frame_Top", (698, 0, 209), (10, 116, 8), "DarkMetal")
    for x in (120, 350, 580):
        shape(f"Rib_{x}_L", (x, -196, 120), (12, 8, 240), "DarkMetal")
        shape(f"Rib_{x}_Top", (x, 0, 236), (12, 400, 8), "DarkMetal")

    # Работна маса и кутия с инструменти
    shape("Table_Top", (270, -164, 82), (180, 68, 5), "Wood", folder="Furniture")
    for x in (185, 355):
        for y in (-192, -136):
            shape(f"Table_Leg_{x}_{-y}", (x, y, 40), (6, 6, 80), "DarkMetal", folder="Furniture")
    shape("Toolbox", (262, -166, 96), (46, 22, 22), "Red", folder="Furniture")
    shape("Toolbox_Handle", (262, -166, 109), (20, 3, 4), "DarkMetal", folder="Furniture")

    # Шкаф до дясната стена
    shape("Locker_Back", (130, 198, 97), (84, 3, 190), "Panel", folder="Furniture")
    for x in (89, 171):
        shape(f"Locker_Side_{x}", (x, 178, 97), (3, 42, 190), "Panel", folder="Furniture")
    for z in (3, 60, 112, 191):
        shape(f"Locker_Shelf_{z}", (130, 178, z), (80, 40, 3), "Panel", folder="Furniture")
    door("Locker_Door", (88, 155, 0), (42, 0, 97), (84, 3, 188), "Panel", open_angle=-105.0, open_duration=0.9)

    # Сандък в ъгъла и ниска кутия на задната стена
    shape("Crate", (618, -155, 26), (56, 56, 52), "Wood", folder="Furniture")
    shape("Junction_Box", (14, -115, 116), (28, 80, 30), "DarkMetal", folder="Furniture")

    # Тръби, вентили и кабели
    pipe("Pipe_Main", (0, -182, 216), (700, -182, 216), 9)
    pipe("Pipe_Thin", (0, -190, 192), (700, -190, 192), 5, "Metal")
    pipe("Pipe_Right", (0, 186, 222), (700, 186, 222), 8, "Metal")
    pipe("Pipe_Vertical", (470, -188, 0), (470, -188, 216), 6)
    pipe("Pipe_Back", (10, 60, 0), (10, 60, 240), 8)
    pipe("Valve_Stem", (470, -182, 125), (470, -164, 125), 2, "Metal")
    pipe("Valve_Wheel", (470, -166, 125), (470, -163, 125), 14, "Red")
    for i, x in enumerate((412, 422, 432, 442)):
        pipe(f"Cable_{i}", (x, 196, 178), (x, 196, 240), 1.5, "Cable")
    pipe("Cable_Ceiling", (0, 150, 236), (700, 150, 236), 2, "Cable")
    pipe("Cable_Box", (6, -90, 131), (6, -90, 240), 1.5, "Cable")

    # Коридорът зад вратата
    shape("Hall_Floor", (870, 0, -10), (300, 220, 20), "Floor", folder="Hall")
    shape("Hall_Ceiling", (870, 0, 250), (300, 220, 20), "Ceiling", folder="Hall")
    for y in (-110, 110):
        shape(f"Hall_Wall_{'L' if y < 0 else 'R'}", (870, y, 120), (300, 20, 240), "Wall", folder="Hall")
    shape("Hall_End", (1030, 0, 120), (20, 240, 240), "Wall", folder="Hall")
    shape("Hall_Next_Door", (1017, 0, 102), (8, 100, 204), "Metal", folder="Hall")

    # Светлина
    emergency = lamp("Lamp_Emergency", (690, 0, 224), (12, 30, 10), True, (1.0, 0.035, 0.02), 20.0, 14.0, 12)
    receivers = [emergency]
    for label, center in (("Lamp_Main_1", (190, 0, 237)), ("Lamp_Main_2", (490, 0, 237)), ("Lamp_Hall", (870, 0, 237))):
        receivers.append(lamp(label, center, (110, 14, 6), intensity=14.0))

    # Врата, табло, предмети
    exit_door = door("Exit_Door", (706, -50, 0), (0, 50, 102.5), (8, 100, 205), "Metal",
                     locked=True, open_angle=-95.0, open_duration=2.4)
    receivers.append(exit_door)
    panel = place(bp_class("BP_FusePanel"), "Fuse_Panel", (430, 199, 138), (0, -90, 0))
    panel.set_editor_property("receivers", receivers)

    def pickup(item, location, rotation):
        actor = place(bp_class("BP_ItemPickup"), item.replace("DA_", "Item_"), location, rotation, "Items")
        actor.set_editor_property("item", asset(f"Items/{item}"))

    # Надписът е върху +X. С наклон 90 той гледа нагоре.
    pickup("DA_Flashlight", (245, 38, 2.6), (90, 35, 0))
    pickup("DA_Fuse_10", (212, -178, 86.6), (90, 70, 0))
    pickup("DA_Fuse_20", (318, -160, 2.1), (90, 110, 0))
    pickup("DA_Fuse_35", (140, 178, 115.7), (90, -80, 0))
    pickup("DA_Fuse_45", (668, -158, 2.1), (90, 20, 0))
    pickup("DA_Fuse_60", (16, -132, 133.2), (90, 15, 0))

    place(unreal.PlayerStart, "Player_Start", (150, -20, 90))
    place(bp_class("BP_AlarmSpeaker"), "Alarm", (350, 0, 230))
    zone = place(unreal.EndZone, "End_Zone", (850, 0, 100))
    zone.set_actor_scale3d(unreal.Vector(0.8, 2.2, 2.4))

    volume = place(unreal.PostProcessVolume, "Post_Process", (350, 0, 120), folder="Lights")
    volume.set_editor_property("unbound", True)
    settings = volume.get_editor_property("settings")
    # Постоянна експозиция: тъмното си остава тъмно и връщането на тока се усеща.
    for name, value in {
        "auto_exposure_min_brightness": 0.0, "auto_exposure_max_brightness": 0.0, "auto_exposure_bias": 0.0,
        "bloom_intensity": 0.5, "vignette_intensity": 0.5, "motion_blur_amount": 0.0}.items():
        settings.set_editor_property(f"override_{name}", True)
        settings.set_editor_property(name, value)
    volume.set_editor_property("settings", settings)

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", bp_class("BP_NereyGameMode"))
    levels.save_current_level()


BUILDERS = {"materials": build_materials, "sounds": build_sounds, "items": build_items,
            "ui": build_ui, "blueprints": build_blueprints, "level": build_level}
for step in STEPS:
    BUILDERS[step]()
    unreal.log(f"Prototype step done: {step}")
