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
    import IndustrialNoir as noir
    import District
    noir.dusk(spawn)
    for (zone, surface, _, _), items in District.groups.items():
        if surface != "Lamp":
            continue
        for index,(x,y,z,*_) in enumerate(items):
            tint = noir.SODIUM
            if zone=="Station":
                power,radius,tint = 83,10,(1,.94,.81)
            elif z==2.67:
                power,radius = 17,6.1
            elif z==3.33:
                if index%3 and abs(x+47)>1:
                    continue
                power,radius = 17,7
            elif z==5.04:
                power,radius,tint = 71,13,(.88,.94,1)
            else:
                power,radius = 192,18
            noir.fixture(spawn,x,y,z+.006*(y+100)-.27,power,radius,tint)
    for name,x,y,z,volume,distance in [
            ("GornWind",0,0,3,.26,0),("Plant",96,-109,12,.32,285),
            ("Vent",34,-81,4,.37,38),("Vent",130,-115,4,.31,42),
            ("Grid",75,-89,1,.26,16),("Grid",117,-89,1,.23,15)]:
        actor = spawn(u.DistrictSound,x,y,z)
        actor.set_editor_property("range_metres",distance)
        sound = actor.get_component_by_class(u.AudioComponent)
        wave = lib.load_asset("/Game/Gorn/Audio/SW_"+name)
        assert wave and wave.get_editor_property("looping")
        sound.set_sound(wave)
        sound.set_editor_property("volume_multiplier",volume)


def build():
    import District
    new_map()
    environment()
    shapes = {k:lib.load_asset("/Engine/BasicShapes/"+k) for k in ("Cube","Cylinder","Sphere","Cone","Plane")}
    for (zone, surface, shape, solid), items in District.groups.items():
        transforms = [u.Transform(location=V(x*100,y*100,z*100),rotation=R(yaw=yaw,pitch=pitch,roll=roll),scale=V(w,d,h))
                      for x,y,z,w,d,h,yaw,pitch,roll in items]
        mat = lib.load_asset("/Game/Gorn/Materials/M_"+surface)
        if shape not in shapes:
            shapes[shape] = lib.load_asset("/Game/Gorn/Kit/SM_"+shape)
        assert mat and shapes[shape], surface
        comp = batch(zone+"_"+surface+"_"+shape,shapes[shape],mat,solid,transforms)
        assert comp.get_instance_count()==len(items)
        if surface in ("Smoke","Vapour","Dust","Overcast","Wet","Soil","Grass","Asphalt","Walk","Puddle","Lamp","Warm","Window","Glass") or zone=="Edge":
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
