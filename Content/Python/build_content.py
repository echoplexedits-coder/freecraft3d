"""Run in a freshly built UE 5.7 Editor via Tools > Execute Python Script."""
import unreal as ue

assets = ue.AssetToolsHelpers.get_asset_tools()
library = ue.EditorAssetLibrary
editor = ue.MaterialEditingLibrary


def make(name, kind, factory):
    path = "/Game/Frontier/" + name
    if library.does_asset_exist(path):
        return library.load_asset(path), False
    obj = assets.create_asset(name, "/Game/Frontier", kind, factory)
    if not obj:
        raise RuntimeError(path)
    return obj, True


def surface(name, water):
    mat, fresh = make(name, ue.Material, ue.MaterialFactoryNew())
    if not fresh:
        return

    def node(kind, x, y):
        return editor.create_material_expression(mat, kind, x, y)

    def scalar(value, x, y):
        obj = node(ue.MaterialExpressionConstant, x, y)
        obj.set_editor_property("r", value)
        return obj

    def wire(src, dest, pin):
        if not editor.connect_material_expressions(src, "", dest, pin):
            raise RuntimeError(pin)

    color = node(ue.MaterialExpressionVectorParameter, -700, -200)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", ue.LinearColor(.3, .5, .3, 1))
    world = node(ue.MaterialExpressionWorldPosition, -1500, 200)
    custom = node(ue.MaterialExpressionCustom, -1100, 200)
    pos = ue.CustomInput()
    pos.set_editor_property("input_name", "P")
    custom.set_editor_property("inputs", [pos])
    custom.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT1)
    custom.set_editor_property("code", """
float3 q = P * 0.075;
float grain = frac(sin(dot(floor(q*6),float3(13.1,71.7,31.5)))*4375.1);
return .78 + .13*sin(q.x+sin(q.y)+q.z) + .18*grain;
""")
    wire(world, custom, "P")
    tint = node(ue.MaterialExpressionMultiply, -360, -120)
    wire(color, tint, "A")
    wire(custom, tint, "B")
    prop = ue.MaterialProperty
    editor.connect_material_property(tint, "", prop.MP_BASE_COLOR)
    if water:
        mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("two_sided", True)
        mat.set_editor_property("translucency_lighting_mode",
                                ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        editor.connect_material_property(scalar(.57, -300, 400), "", prop.MP_OPACITY)
        wave = node(ue.MaterialExpressionCustom, -650, 680)
        clock = ue.CustomInput()
        clock.set_editor_property("input_name", "T")
        wave.set_editor_property("inputs", [pos, clock])
        wave.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
        wave.set_editor_property("code",
            "return float3(0,0,2*sin(P.x*.012+T)+1.6*cos(P.y*.016+T*1.4));")
        wire(world, wave, "P")
        wire(node(ue.MaterialExpressionTime, -1120, 850), wave, "T")
        editor.connect_material_property(wave, "", prop.MP_WORLD_POSITION_OFFSET)
    editor.connect_material_property(scalar(.17 if water else .83, -300, 240),
                                     "", prop.MP_ROUGHNESS)
    editor.recompile_material(mat)
    library.save_loaded_asset(mat)


def build():
    factory = ue.BlueprintFactory()
    factory.set_editor_property("parent_class", ue.load_class(None, "/Script/FreeCraft3D.Ranger"))
    bp, fresh = make("BP_Ranger", ue.Blueprint, factory)
    if fresh:
        ue.BlueprintEditorLibrary.compile_blueprint(bp)
        library.save_loaded_asset(bp)
    surface("M_Strata", False)
    surface("M_Tide", True)
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    path = "/Game/Frontier/Highlands"
    if not library.does_asset_exist(path):
        if not levels.new_level(path) or not levels.save_current_level():
            raise RuntimeError("Unable to create Highlands")
    ue.log("FreeCraft content generated. Restart the editor to load runtime overrides.")


if __name__ == "__main__":
    build()
    for asset in ("BP_Ranger", "M_Strata", "M_Tide", "Highlands"):
        if not library.does_asset_exist("/Game/Frontier/" + asset):
            raise RuntimeError("Missing generated asset " + asset)
