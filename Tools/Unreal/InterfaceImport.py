from pathlib import Path
import unreal as u
root=Path(__file__).resolve().parents[2]/"SourceAssets/UI"
for path in sorted(root.glob("*/*")):
    if path.suffix not in (".wav",".png"):
        continue
    task=u.AssetImportTask()
    task.filename=str(path)
    task.destination_path="/Game/UI/"+path.parent.name
    task.automated=task.save=task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset=u.EditorAssetLibrary.load_asset(task.destination_path+"/"+path.stem)
    assert asset
    if isinstance(asset,u.Texture2D):
        asset.set_editor_property("lod_group",u.TextureGroup.TEXTUREGROUP_UI)
        asset.set_editor_property("never_stream",True)
        u.EditorAssetLibrary.save_loaded_asset(asset,False)
    u.log("Interface asset "+asset.get_name())
target="/Game/UI/Menus/L_Front"
if not u.EditorAssetLibrary.does_asset_exist(target):
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.new_level(target,False)
    assert levels.save_current_level()
