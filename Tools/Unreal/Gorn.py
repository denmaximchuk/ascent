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
    import BlackwoodRoad
    import GornOuter
    noir.dusk(spawn)
    origin=lib.load_asset("/Game/Blackwood/DA_Gorn")
    destination=lib.load_asset("/Game/Blackwood/DA_Blackwood")
    cross=spawn(u.TierCrossing,600,-100,0)
    cross.set_editor_property("origin",origin)
    cross.set_editor_property("destination",destination)
    cross.set_editor_property("accent",lib.load_asset("/Game/Blackwood/Audio/SW_BWCross"))
    gate=spawn(u.BorderGate,578,-100,0)
    gate.set_editor_property("motor",lib.load_asset("/Game/Blackwood/Audio/SW_BWShutter"))
    plan = spawn(u.GornStreetPlan,0,0,0)
    spans = []
    for start,end,width,level in GornOuter.streets:
        span = u.GornSpan()
        span.set_editor_property("start",V(*start))
        span.set_editor_property("end",V(*end))
        span.set_editor_property("width",width)
        span.set_editor_property("level",level)
        spans.append(span)
    path="/Game/Gorn/Maps/DA_GornAtlas"
    if lib.does_asset_exist(path):
        atlas=lib.load_asset(path)
    else:
        factory=u.DataAssetFactory()
        factory.set_editor_property("data_asset_class",u.GornAtlas)
        atlas=u.AssetToolsHelpers.get_asset_tools().create_asset("DA_GornAtlas","/Game/Gorn/Maps",u.GornAtlas,factory)
    footprints=[]
    for (zone, surface, shape, solid), items in District.groups.items():
        if not solid or shape!="Cube":
            continue
        for x,y,z,w,d,h,yaw,*_ in items:
            if min(w,d)<3 or max(w,d)>90 or h<2 or z-h*.5>6:
                continue
            if 45<yaw%180<135:
                w,d=d,w
            footprints.append(u.Vector4(x,y,w,d))
    atlas.set_editor_property("streets",spans)
    atlas.set_editor_property("blocks",footprints)
    assert lib.save_loaded_asset(atlas,False)
    plan.set_editor_property("atlas",atlas)
    import GornLandmarks
    for x,y in GornLandmarks.barrels:
        noir.fixture(spawn,x,y,1.39+.006*(y+100),94,6,(1,.215,.025))
    for x,y,z,tint in [(-430,-528,5,(.63,.88,1)),(-426,-533,21,(1,.04,.01)),
                       (237,521,13,noir.SODIUM),(273,521,13,noir.SODIUM),
                       (255,523,6,(1,.035,.01)),(34,320,5,noir.SODIUM)]:
        noir.fixture(spawn,x,y,z+.006*(y+100),275,15,tint)
    for x,y,z,power,radius in GornOuter.lights:
        noir.fixture(spawn,x,y,z+.006*(y+100),power,radius)
    for x in BlackwoodRoad.LAMP_STATIONS:
        for side in (-1,1):
            noir.fixture(spawn,x,-100+6.8*side,9.45,315,18)
    for x in (542,552,562,572):
        noir.fixture(spawn,x,-100,7.8,130,13)
    for side in (-1,1):
        noir.fixture(spawn,525,-100+13*side,13,680,23)
        noir.fixture(spawn,588,-100+4*side,7,90,9,(.86,.89,.92))
    for (zone, surface, _, _), items in District.groups.items():
        if surface != "Lamp" or zone in ("Border","Outer","Landmarks","Blackwood"):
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
    def bed(wave,x,y,z,volume,distance,tier):
        actor=spawn(u.DistrictSound,x,y,z+.006*(y+100))
        actor.set_editor_property("region_tier",tier)
        actor.set_editor_property("range_metres",distance)
        sound=actor.get_component_by_class(u.AudioComponent)
        assert wave and wave.get_editor_property("looping")
        sound.set_sound(wave)
        sound.set_editor_property("volume_multiplier",volume)
    for region in (origin,destination):
        profile=region.get_editor_property("profile")
        bed(profile.get_editor_property("ambience"),0,0,3,profile.get_editor_property("ambience_volume"),0,region.get_editor_property("tier"))
    for name,x,y,radius in [("Fountain",842,-31,68),("Leaves",1019,176,112),("Leaves",733,-106,50)]:
        bed(lib.load_asset("/Game/Blackwood/Audio/SW_BW"+name),x,y,1,.31,radius,2)
    for name,x,y,z,volume,distance in [
            ("Plant",96,-109,12,.32,285),
            ("Vent",34,-81,4,.37,38),("Vent",130,-115,4,.31,42),
            ("Grid",75,-89,1,.26,16),("Grid",117,-89,1,.23,15)]:
        bed(lib.load_asset("/Game/Gorn/Audio/SW_"+name),x,y,z,volume,distance,1)


def build():
    import District
    new_map()
    environment()
    shapes = {k:lib.load_asset("/Engine/BasicShapes/"+k) for k in ("Cube","Cylinder","Sphere","Cone","Plane")}
    for (zone, surface, shape, solid), items in District.groups.items():
        transforms = [u.Transform(location=V(x*100,y*100,z*100),rotation=R(yaw=yaw,pitch=pitch,roll=roll),scale=V(w,d,h))
                      for x,y,z,w,d,h,yaw,pitch,roll in items]
        mat = lib.load_asset(("/Game/Blackwood" if surface.startswith("BW") else "/Game/Gorn")+"/Materials/M_"+surface)
        if surface=="Overcast":
            mat=lib.load_asset("/Game/Blackwood/Materials/M_BWClouds")
        if shape not in shapes:
            shapes[shape] = lib.load_asset("/Game/Gorn/Kit/SM_"+shape)
        assert mat and shapes[shape], surface
        comp = batch(zone+"_"+surface+"_"+shape,shapes[shape],mat,solid,transforms)
        if surface=="Overcast":
            comp.get_owner().set_editor_property("tags",[u.Name("District01"),u.Name("TierSky")])
        if zone.startswith("Gate"):
            owner=comp.get_owner()
            owner.set_editor_property("tags",[u.Name("District01"),u.Name(zone)])
            comp.set_mobility(u.ComponentMobility.MOVABLE)
            if zone=="GateGreen":
                owner.set_actor_hidden_in_game(True)
        if zone=="Blackwood":
            if surface!="BWRoad":
                comp.set_cull_distances(33000,44000) if solid else comp.set_cull_distances(15000,19500)
            if not solid:
                comp.set_cast_shadow(False)
        assert comp.get_instance_count()==len(items)
        if surface in ("Smoke","Vapour","Dust","Overcast","Wet","Soil","Grass","Asphalt","Walk","Puddle","Lamp","Warm","Window","Glass") or zone=="Edge":
            comp.set_cast_shadow(False)
        if zone=="Border" and surface in ("Enamel","Red","Charcoal","Warm"):
            comp.set_cast_shadow(False)
        if zone in ("Outer","Landmarks") and not solid:
            comp.set_cast_shadow(False)
            comp.set_cull_distances(22000,29000)
        if not solid and max(max(t[3:6]) for t in items)<3 and zone!="Border":
            comp.set_cull_distances(12500,17500)
            comp.set_cast_shadow(False)
        if shape.startswith("Tree"):
            if shape!="Tree3" and zone=="Blackwood":
                comp.set_material(1,lib.load_asset("/Game/Blackwood/Materials/M_BWLeaves"))
                comp.set_material(2,lib.load_asset("/Game/Blackwood/Materials/M_BWHedge"))
            elif shape!="Tree3":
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
