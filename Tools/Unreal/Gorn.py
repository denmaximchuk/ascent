"""Build the separate, non-partitioned District 01 map in UE. Run via PythonScript."""
from pathlib import Path
import sys
import unreal as u

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
lib = u.EditorAssetLibrary
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
target = "/Game/Gorn/Maps/L_Gorn_District01"
V, R = u.Vector, u.Rotator


def spawn(cls, x, y, z, yaw=0, pitch=0):
    a = actors.spawn_actor_from_class(cls, V(x*100, y*100, z*100), R(pitch=pitch, yaw=yaw))
    a.set_editor_property("tags", [u.Name("District01")])
    return a


def batch(name, mesh, mat, solid, transforms):
    actor = spawn(u.GornBatch, 0, 0, .6)
    actor.set_actor_rotation(R(roll=-.34377),False)
    actor.set_actor_label(name)
    comp = actor.instances
    comp.set_static_mesh(mesh)
    comp.set_material(0, mat)
    comp.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    comp.add_instances(transforms, False, False, False)
    return comp


def new_map():
    if lib.does_asset_exist(target):
        assert levels.load_level(target)
        for obj in actors.get_all_level_actors():
            if "District01" in map(str,obj.get_editor_property("tags")):
                assert actors.destroy_actor(obj)
    else:
        assert levels.new_level(target, False)



def environment():
    spawn(u.PlayerStart, -116,-96,1.05,-90)
    sun = spawn(u.DirectionalLight, 0,0,85,33,-29).get_component_by_class(u.DirectionalLightComponent)
    sun.set_mobility(u.ComponentMobility.MOVABLE)
    sun.set_intensity(.78)
    sun.set_light_color(u.LinearColor(1,.87,.71,1))
    sun.set_editor_property("light_source_angle",11.)
    fill = spawn(u.DirectionalLight,0,0,80,-145,-36).get_component_by_class(u.DirectionalLightComponent)
    fill.set_mobility(u.ComponentMobility.MOVABLE)
    fill.set_cast_shadows(False)
    fill.set_intensity(.43)
    fill.set_light_color(u.LinearColor(.74,.82,1,1))
    sky = spawn(u.SkyLight, 0,0,60).get_component_by_class(u.SkyLightComponent)
    sky.set_mobility(u.ComponentMobility.MOVABLE)
    sky.set_intensity(2.6)
    fog = spawn(u.ExponentialHeightFog,0,0,4).get_component_by_class(u.ExponentialHeightFogComponent)
    fog.set_fog_density(.013)
    fog.set_fog_height_falloff(.34)
    fog.set_fog_inscattering_color(u.LinearColor(.29,.335,.39,1))
    fog.set_start_distance(1700)
    volume = spawn(u.PostProcessVolume,0,0,0)
    volume.set_editor_property("unbound",True)
    post = volume.get_editor_property("settings")
    post.set_editor_property("override_auto_exposure_bias",True)
    post.set_editor_property("auto_exposure_bias",.35)
    volume.set_editor_property("settings",post)
    wind = spawn(u.AmbientSound,0,0,3).get_component_by_class(u.AudioComponent)
    wind.set_sound(lib.load_asset("/Game/Gorn/Audio/SW_GornWind"))
    wind.set_editor_property("volume_multiplier",.36)
    for x,y,z in [(-129,-105,5),(-90,-95,5),(100,87,5),(99,113,5),(-47,28,3.3),(-97,79,4),(67,-114,6)]:
        light = spawn(u.PointLight,x,y,z+.006*(y+100)).get_component_by_class(u.PointLightComponent)
        light.set_mobility(u.ComponentMobility.MOVABLE)
        light.set_cast_shadows(False)
        light.set_intensity(480 if x==-47 else 1550)
        light.set_attenuation_radius(1000)
        light.set_light_color(u.LinearColor(1,.49,.21,1))


def build():
    import District
    new_map()
    environment()
    shapes = {k:lib.load_asset("/Engine/BasicShapes/"+k) for k in ("Cube","Cylinder","Sphere","Cone")}
    for (zone, surface, shape, solid), items in District.groups.items():
        transforms = [u.Transform(location=V(x*100,y*100,z*100),rotation=R(yaw=yaw,pitch=pitch,roll=roll),scale=V(w,d,h))
                      for x,y,z,w,d,h,yaw,pitch,roll in items]
        mat = lib.load_asset("/Game/Gorn/Materials/M_"+surface)
        if shape not in shapes:
            shapes[shape] = lib.load_asset("/Game/Gorn/Kit/SM_"+shape)
        assert mat and shapes[shape], surface
        comp = batch(zone+"_"+surface+"_"+shape,shapes[shape],mat,solid,transforms)
        assert comp.get_instance_count()==len(items)
        if surface in ("Overcast","Wet","Soil","Grass","Asphalt","Walk","Puddle","Lamp","Warm","Window","Glass") or zone=="Edge":
            comp.set_cast_shadow(False)
        if not solid and max(max(t[3:6]) for t in items)<3:
            comp.set_cull_distances(12500,17500)
            comp.set_cast_shadow(False)
        if shape.startswith("Tree"):
            if shape!="Tree3":
                comp.set_material(1,lib.load_asset("/Game/Gorn/Materials/M_Ochre"))
                comp.set_material(2,lib.load_asset("/Game/Gorn/Materials/M_Leaf"))
            comp.set_cull_distances(8500,11500) if shape=="Tree5" else comp.set_cull_distances(18000,24000)
            comp.set_cast_shadow(False)
        elif shape.startswith("Glyph") or shape=="Reeds":
            comp.set_cull_distances(4400,6400)
            comp.set_cast_shadow(False)
    assert levels.save_current_level()
    u.log("GORN saved %d groups, %d instances"%(len(District.groups),sum(map(len,District.groups.values()))))


build()
