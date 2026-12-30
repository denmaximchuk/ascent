"""Import original local sign artwork into Unreal. Run GornPrint.py first."""
from pathlib import Path
import unreal as u

folder="/Game/Gorn/Materials"
source=Path(__file__).resolve().parents[2]/"Saved"/"GornPrint"
lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
files=sorted(source.glob("T_*.png"))
assert files
for path in files:
    name=path.stem[2:]
    task=u.AssetImportTask()
    task.filename=str(path)
    task.destination_path=folder
    task.automated=task.save=task.replace_existing=True
    tools.import_asset_tasks([task])
    tex=lib.load_asset(folder+"/"+path.stem)
    assert tex, name
    asset=folder+"/M_"+name
    mat=lib.load_asset(asset) if lib.does_asset_exist(asset) else tools.create_asset("M_"+name,folder,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property("used_with_instanced_static_meshes",True)
    mat.set_editor_property("two_sided",True)
    mel.delete_all_material_expressions(mat)
    sample=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-510,0)
    sample.set_editor_property("texture",tex)
    gain=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-260,160)
    gain.set_editor_property("const_b",.17 if name.startswith("Tag") else .68)
    assert mel.connect_material_expressions(sample,"RGB",gain,"A")
    assert mel.connect_material_property(sample,"RGB",u.MaterialProperty.MP_BASE_COLOR)
    assert mel.connect_material_property(gain,"",u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert lib.save_loaded_asset(mat,False)
    u.log("GORN sign "+name)
