"""Run after ImportAsh and editor build. Make small world-space one-shots."""
import unreal as u
lib=u.EditorAssetLibrary
folder='/Game/Vehicles/GornMuscleCar/Meshes/'
rig=lib.load_asset(folder+'SKM_GornMuscleCar')
if not lib.does_asset_exist(folder+'PA_GornMuscleCar'):
    pa=u.RigVehicle.create_chassis(rig)
    for obj in [rig.get_editor_property('skeleton'),pa,rig]:
        assert obj and lib.save_loaded_asset(obj,False)

fx='/Game/Vehicles/DrivingFX/'
template='/Niagara/DefaultAssets/Templates/Systems/DirectionalBurstLightweight'
u.AssetRegistryHelpers.get_asset_registry().search_all_assets(True)
source=u.load_asset(template)
assert source
for name,w,h,life,scatter in [
        ('Chalk',122,98,.71,37),('Breath',44,38,.68,54),
        ('Hatch',138,47,.26,16),('Rush',127,34,.135,6),
        ('Spray',92,68,.32,19),('Silt',103,69,.65,21)]:
    path=fx+'NS_'+name
    system=lib.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().duplicate_asset('NS_'+name,fx.rstrip('/'),source)
    assert system
    assert u.DriveFXAuthoring.make_brush(system,lib.load_asset(fx+'M_'+name),u.Vector2D(w,h),life,scatter)
    assert lib.save_loaded_asset(system,False)
u.log('ASH brushes ready')
