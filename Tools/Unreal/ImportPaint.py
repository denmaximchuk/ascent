from pathlib import Path
import unreal as u
path=Path(__file__).resolve().parents[2]/"SourceAssets/GornPaint"
for file in sorted(path.glob("*.png")):
    t=u.AssetImportTask()
    t.filename=str(file)
    t.destination_path="/Game/Gorn/Materials"
    t.automated=t.save=t.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    assert u.EditorAssetLibrary.does_asset_exist(t.destination_path+"/"+file.stem)
    u.log("PAINT "+file.name)
