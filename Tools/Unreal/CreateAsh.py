"""Run in the PythonScript commandlet after DriveBrush and ascentEditor build."""
import unreal as u

folder = "/Game/Vehicles/GornMuscleCar"
lib = u.EditorAssetLibrary
pawn = u.load_class(None, "/Script/ascent.GornMuscleCar")
name = "BP_GornMuscleCar_Pawn"
if not lib.does_asset_exist(folder+"/"+name):
    factory = u.BlueprintFactory()
    factory.set_editor_property("parent_class", pawn)
    bp = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Blueprint, factory)
    assert bp
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    assert lib.save_loaded_asset(bp, False)
assert lib.load_blueprint_class(folder+"/"+name)
u.log("ASH pawn ready")
