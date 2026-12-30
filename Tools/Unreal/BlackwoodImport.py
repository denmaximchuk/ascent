"""Run via Unreal PythonScript after BlackwoodSources.py. Only editor APIs write packages."""
from pathlib import Path
import runpy
import unreal as u

base="/Game/Blackwood"
folder=base+"/Materials"
lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
for src in sorted((Path(__file__).resolve().parents[2]/"Saved"/"BlackwoodSource").glob("*.*")):
    if src.name.startswith("."): continue
    task=u.AssetImportTask()
    task.filename=str(src)
    task.destination_path=folder if src.suffix==".png" else base+"/Audio"
    task.automated=task.save=task.replace_existing=True
    tools.import_asset_tasks([task])
    obj=lib.load_asset(task.destination_path+"/"+src.stem)
    assert obj
    if isinstance(obj,u.SoundWave):
        obj.set_editor_property("looping",src.stem not in ("SW_BWCross","SW_BWShutter"))
        assert lib.save_loaded_asset(obj,False)


def surface(key,tint,texture="Lime",size=410,glow=0,rough=.76,ground=False):
    key="M_BW"+key
    path=folder+"/"+key
    m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(key,folder,u.Material,u.MaterialFactoryNew())
    mel.delete_all_material_expressions(m)
    m.set_editor_property("used_with_instanced_static_meshes",True)
    def node(kind,**params):
        expr=mel.create_material_expression(m,getattr(u,"MaterialExpression"+kind))
        for k,v in params.items(): expr.set_editor_property(k,v)
        return expr
    def link(a,b,pin=""):
        assert mel.connect_material_expressions(a,"",b,pin)
    def pair(kind,a,b):
        expr=node(kind)
        link(a,expr,"A")
        link(b,expr,"B")
        return expr
    def num(x): return node("Constant",r=float(x))
    c=node("Constant3Vector",constant=u.LinearColor(*tint,1))
    path=(folder if texture.startswith("BW") else "/Game/Gorn/Materials")+"/T_"+texture
    tex=node("TextureSample",texture=lib.load_asset(path))
    if size:
        xyz=node("WorldPosition")
        def mask(r=False,g=False,b=False):
            part=node("ComponentMask",r=r,g=g,b=b,a=False)
            link(xyz,part)
            return part
        uv=mask(True,True) if ground else pair("AppendVector",pair("Add",mask(True),mask(g=True)),mask(b=True))
        link(pair("Divide",uv,num(size)),tex,"UVs")
    else:
        m.set_editor_property("two_sided",True)
    if not texture.startswith("BW"):
        tex=pair("Add",num(.72),pair("Multiply",tex,num(.45)))
    if key=="M_BWCrown":
        m.set_editor_property("blend_mode",u.BlendMode.BLEND_MASKED)
        m.set_editor_property("two_sided",True)
        m.set_editor_property("opacity_mask_clip_value",.155)
        mask=node("ComponentMask",r=True,g=False,b=False,a=False)
        link(tex,mask)
        assert mel.connect_material_property(mask,"",u.MaterialProperty.MP_OPACITY_MASK)
        pin=u.CustomInput()
        pin.set_editor_property("input_name","Pos")
        deform=node("Custom",inputs=[pin],code="float3 q=Pos*.033; return 18.*sin(q.yzx+q.zxy)*cos(q.zxy*.66)+6.*sin(q*3.1);",
                    output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        link(node("WorldPosition"),deform,"Pos")
        assert mel.connect_material_property(deform,"",u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    c=pair("Multiply",tex,c)
    if key=="M_BWClouds":
        # Identical to GornMaterials.Overcast at zero, with a cooler diffuse sky behind the wash.
        m.set_editor_property("two_sided",True)
        m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
        image=node("TextureSample",texture=lib.load_asset("/Game/Gorn/Materials/T_Wash"))
        wash=pair("Multiply",pair("Add",pair("Multiply",image,num(.72)),num(.022)),num(.46))
        blend=node("LinearInterpolate")
        link(wash,blend,"A")
        link(pair("Add",pair("Multiply",wash,num(.42)),node("Constant3Vector",constant=u.LinearColor(.21,.265,.32,1))),blend,"B")
        link(node("ScalarParameter",parameter_name="CloudLight",default_value=0.),blend,"Alpha")
        assert mel.connect_material_property(blend,"",u.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        assert mel.connect_material_property(c,"",u.MaterialProperty.MP_BASE_COLOR)
    assert mel.connect_material_property(num(rough),"",u.MaterialProperty.MP_ROUGHNESS)
    if glow:
        assert mel.connect_material_property(pair("Multiply",c,num(glow)),"",u.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.layout_material_expressions(m)
    assert lib.save_loaded_asset(m,False)


for key in ["Baker","Book","Tea","Coat","Hall","Entry","Park","Parking","West"]:
    surface(key,(1,1,1),"BW"+key,0,.39)
surface("Ashlar",(1,1,1),"BWStone",330)
surface("Granite",(.58,.65,.68),"BWStone",440)
surface("Clay",(1.1,1.04,1),"BWBrick",230)
surface("Roof",(1,1,1),"BWSlate",420,ground=True)
surface("Path",(1,1,1),"BWPaving",400,ground=True)
surface("Road",(.098,.116,.122),"Asphalt",510,rough=.53,ground=True)
surface("Glass",(.073,.135,.16),"Wash",340,.18,.31)
surface("Lit",(.82,.55,.265),"Wash",150,1.12)
surface("Iron",(.041,.062,.065),"Iron",221)
surface("Door",(.073,.14,.12))
surface("Trim",(.64,.62,.54))
surface("Clouds",(1,1,1),"Wash",0)
surface("Crown",(.29,.476,.164),"BWCrown",172,.136)
surface("Hedge",(.09,.168,.083),"Paper",175)
surface("Leaves",(.19,.28,.112),"Paper",135)
surface("Lawn",(.217,.306,.148),"Wash",195,ground=True)
surface("Water",(.15,.239,.23),"Wash",160,rough=.28,ground=True)
surface("Amber",(.95,.65,.31),"Paper",103,3)
surface("Go",(.001,.68,.011),"Paper",98,1.08)


def data(key,cls,**fields):
    path=base+"/"+key
    if lib.does_asset_exist(path):
        obj=lib.load_asset(path)
    else:
        factory=u.DataAssetFactory()
        factory.set_editor_property("data_asset_class",cls)
        obj=tools.create_asset(key,base,cls,factory)
    for k,v in fields.items(): obj.set_editor_property(k,v)
    assert lib.save_loaded_asset(obj,False)
    return obj


gorn=data("VP_Gorn",u.TierVisualProfile,ambience=lib.load_asset("/Game/Gorn/Audio/SW_GornWind"))
slate=data("VP_BlackwoodSlate",u.TierVisualProfile,saturation=.90,contrast=.97,gamma=1.16,
           bloom=.16,vignette=.12,grain=.046,ink=.09,outline=.14,texture_weight=.23,
           fog=.023,mist=u.LinearColor(.45,.512,.56,1),cloud_light=1.,sky=4.86,daylight=1.81,slate_theme=1.,
           strokes=0.,smoke=.45,spray=.46,ambience=lib.load_asset(base+"/Audio/SW_BWAvenue"),ambience_volume=.29)
data("DA_Gorn",u.TierRegion,city="GORN",tier=1,profile=gorn)
data("DA_Blackwood",u.TierRegion,city="BLACKWOOD",tier=2,profile=slate)
runpy.run_path(str(Path(__file__).with_name("Ink.py")))
