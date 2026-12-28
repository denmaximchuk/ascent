"""Run in the PythonScript commandlet after ImportSUV and ascentEditor build."""
import unreal as u

folder = "/Game/Vehicles/LuxurySUV"
lib = u.EditorAssetLibrary
mesh = lib.load_asset(folder+"/Meshes/SKM_LuxurySUV")
pawn = u.load_class(None, "/Script/ascent.LuxurySUV")
if not mesh.get_editor_property("skeleton") or not lib.does_asset_exist(folder+"/Meshes/PA_LuxurySUV"):
    physics = u.LuxurySUV.create_chassis(mesh)
    assert physics
    assert lib.save_loaded_asset(mesh.get_editor_property("skeleton"), False)
    assert lib.save_loaded_asset(physics, False)
    assert lib.save_loaded_asset(mesh, False)
name = "BP_LuxurySUV_Pawn"
if not lib.does_asset_exist(folder+"/"+name):
    factory = u.BlueprintFactory()
    factory.set_editor_property("parent_class", pawn)
    bp = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Blueprint, factory)
    assert bp
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    assert lib.save_loaded_asset(bp, False)
assert lib.load_blueprint_class(folder+"/"+name)
u.log("SUV pawn ready")

# Verify persisted assignments in a fresh editor process.
for part in ("Body", "Glass", "Steering", "Wheel"):
    model = lib.load_asset(folder+"/Meshes/SM_LuxurySUV_"+part)
    for i, slot in enumerate(model.static_materials):
        expected = "M_Gorn_"+part+"_"+str(slot.material_slot_name)
        actual = model.get_material(i)
        assert actual and actual.get_name() == expected, (expected, actual)
    u.log("SUV verified "+part+" slots: "+str(len(model.static_materials)))
