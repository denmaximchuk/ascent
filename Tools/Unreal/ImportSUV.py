import unreal as u
from pathlib import Path
import json

src = Path(__file__).resolve().parents[2] / "SourceAssets/Vehicles/LuxurySUV"
dest = "/Game/Vehicles/LuxurySUV/"
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
tasks = []
for file in sorted(src.glob("FBX/*.fbx")) + sorted(src.glob("Textures/*/*.*")):
    folder = dest + ("Meshes" if file.suffix == ".fbx" else "Textures")
    if lib.does_asset_exist(folder+"/"+file.stem):
        continue
    task = u.AssetImportTask()
    task.filename = str(file)
    task.destination_path = folder
    task.automated = True
    task.save = True
    if file.suffix == ".fbx":
        sk = file.stem.startswith("SKM")
        ui = u.FbxImportUI()
        ui.automated_import_should_detect_type = False
        ui.import_as_skeletal = sk
        ui.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH if sk else u.FBXImportType.FBXIT_STATIC_MESH
        ui.import_materials = ui.import_textures = ui.import_animations = ui.create_physics_asset = False
        data = ui.skeletal_mesh_import_data if sk else ui.static_mesh_import_data
        data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
        if not sk:
            data.generate_lightmap_u_vs = False
            data.auto_generate_collision = False
        task.options = ui
    tasks.append(task)
if tasks:
    tools.import_asset_tasks(tasks)
for asset in lib.list_assets(dest):
    obj = lib.load_asset(asset)
    if isinstance(obj, u.StaticMesh):
        u.log("SUVINFO %s %s %s" % (asset,obj.get_bounding_box(), [str(s.material_slot_name) for s in obj.static_materials]))
    if isinstance(obj, u.SkeletalMesh):
        u.log("SUVINFO %s %s" % (asset,obj.get_bounds()))

clean = json.loads((src/"Clean.json").read_text())
gorn = json.loads((src/"Gorn.json").read_text())
materials = {m["name"]: m for m in clean["materials"]}
mel = u.MaterialEditingLibrary
prop = u.MaterialProperty
tex = {}
for path in lib.list_assets(dest+"Textures"):
    t = lib.load_asset(path)
    name = t.get_name()
    tex[name] = t
    if name in ("Exterior", "Cabin", "Grip", "Wheel"):
        t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS)
        t.set_editor_property("srgb", False)
    elif name.endswith("_normal"):
        t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
        t.set_editor_property("srgb", False)
        t.set_editor_property("flip_green_channel", True)
    lib.save_loaded_asset(t)


def texture_name(ref):
    return Path(clean["images"][clean["textures"][ref["index"]]["source"]]["uri"]).stem


def make_material(part, slot):
    name = "M_Gorn_"+part+"_"+slot
    folder = dest+"Materials"
    if lib.does_asset_exist(folder+"/"+name):
        return lib.load_asset(folder+"/"+name)
    mat = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    data = materials[slot]
    recipe = gorn["recipes"][part].get(slot) or {}
    pbr = data["pbrMetallicRoughness"]
    alpha = data.get("alphaMode")
    if alpha:
        mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT if alpha=="BLEND" else u.BlendMode.BLEND_MASKED)
    mat.set_editor_property("two_sided", data.get("doubleSided", False))

    def node(kind, **kwargs):
        n = mel.create_material_expression(mat, getattr(u, "MaterialExpression"+kind))
        for key, value in kwargs.items():
            n.set_editor_property(key, value)
        return n

    def link(a, b, pin, out=""):
        assert mel.connect_material_expressions(a, out, b, pin), pin

    def output(a, key, out=""):
        assert mel.connect_material_property(a, out, getattr(prop, "MP_"+key)), key

    def sample(key):
        sampler = "MASKS" if key in ("Exterior","Cabin","Wheel","Grip") else ("NORMAL" if key.endswith("_normal") else "COLOR")
        return node("TextureSample", texture=tex[key], sampler_type=getattr(u.MaterialSamplerType, "SAMPLERTYPE_"+sampler))

    def color(v):
        return node("Constant3Vector", constant=u.LinearColor(*v[:3], 1))

    factor = pbr.get("baseColorFactor", [1]*4)
    base = color(gorn["parameters"]["PaintColor"] if recipe.get("paint") else factor)
    if "baseColorTexture" in pbr:
        img = sample(texture_name(pbr["baseColorTexture"]))
        base = node("Multiply")
        link(img, base, "A", "RGB")
        link(color(factor), base, "B")
        if alpha == "MASK":
            output(img, "OPACITY_MASK", "A")
    if alpha == "BLEND":
        output(node("Constant", r=factor[3]), "OPACITY")
    if "emissiveTexture" in data:
        output(sample(texture_name(data["emissiveTexture"])), "EMISSIVE_COLOR", "RGB")
    if alpha != "BLEND":
        if "normalTexture" in data:
            output(sample(texture_name(data["normalTexture"])), "NORMAL", "RGB")
        output(node("Constant", r=recipe.get("roughness",pbr.get("roughnessFactor",1))), "ROUGHNESS")
        output(node("Constant", r=pbr.get("metallicFactor",1)), "METALLIC")
    if recipe.get("layers"):
        mask = sample(recipe["mask"])
        link(node("TextureCoordinate", coordinate_index=1), mask, "UVs")
        for channel, param, weight, tint in recipe["layers"]:
            mix = node("LinearInterpolate")
            link(base, mix, "A")
            link(color(tint), mix, "B")
            scale = node("Multiply", const_b=weight*gorn["parameters"][param])
            link(mask, scale, "A", channel)
            link(scale, mix, "Alpha")
            base = mix
    output(base, "BASE_COLOR")
    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    assert lib.save_loaded_asset(mat, False)
    return mat


for part in ("Glass", "Body", "Wheel", "Steering"):
    mesh = lib.load_asset(dest+"Meshes/SM_LuxurySUV_"+part)
    for i, slot in enumerate(mesh.static_materials):
        mesh.set_material(i, make_material(part, str(slot.material_slot_name)))
    assert lib.save_loaded_asset(mesh, False)
u.log("SUV materials complete")
