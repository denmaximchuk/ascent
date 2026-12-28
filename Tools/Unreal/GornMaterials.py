"""Create the shared surfaces for the Gorn construction kit."""
import unreal as u
from pathlib import Path

lib = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
folder = "/Game/Gorn/Materials"
src = Path(__file__).resolve().parents[2] / "SourceAssets/Gorn"

for path in sorted(src.iterdir()):
    where = folder if path.suffix==".png" else "/Game/Gorn/Audio"
    if lib.does_asset_exist(where+"/"+path.stem):
        continue
    task = u.AssetImportTask()
    task.filename = str(path)
    task.destination_path = where
    task.automated = task.save = True
    tools.import_asset_tasks([task])
    asset = lib.load_asset(where+"/"+path.stem)
    assert asset
    if isinstance(asset,u.SoundWave):
        asset.set_editor_property("looping",True)
        lib.save_loaded_asset(asset,False)


def make(name, tint, texture=None, size=300, rough=.78, metal=0, glow=0, floor=False):
    key = "M_"+name
    if lib.does_asset_exist(folder+"/"+key):
        m = lib.load_asset(folder+"/"+key)
        mel.delete_all_material_expressions(m)
    else:
        m = tools.create_asset(key,folder,u.Material,u.MaterialFactoryNew())
    m.set_editor_property("used_with_instanced_static_meshes",True)

    def node(kind, **kwargs):
        item = mel.create_material_expression(m,getattr(u,"MaterialExpression"+kind))
        for k,v in kwargs.items():
            item.set_editor_property(k,v)
        return item

    def link(a,b,pin):
        assert mel.connect_material_expressions(a,"",b,pin), pin

    def pair(kind,a,b):
        result = node(kind)
        link(a,result,"A")
        link(b,result,"B")
        return result

    def output(expr,key):
        assert mel.connect_material_property(expr,"",getattr(u.MaterialProperty,"MP_"+key))

    base = node("Constant3Vector",constant=u.LinearColor(*tint,1))
    if texture:
        img = node("TextureSample",texture=lib.load_asset(folder+"/T_"+texture))
        if name!="Overcast" and not texture.startswith("Form"):
            xyz = node("WorldPosition")
            def axis(r=False,g=False,b=False):
                mask = node("ComponentMask",r=r,g=g,b=b,a=False)
                link(xyz,mask,"")
                return mask
            uv = axis(True,True) if floor else pair("AppendVector",pair("Add",axis(True),axis(g=True)),axis(b=True))
            if not floor:
                horizontal=node("ComponentMask",r=False,g=False,b=True,a=False)
                link(node("PixelNormalWS"),horizontal,"")
                weight=node("Abs")
                link(horizontal,weight,"")
                blend=node("LinearInterpolate")
                link(uv,blend,"A")
                link(axis(True,True),blend,"B")
                link(weight,blend,"Alpha")
                uv=blend
            link(pair("Divide",uv,node("Constant",r=float(size))),img,"UVs")
        grain=img
        # Reserve paper-white for the illuminated subjects, keep shadows solid.
        levels={"Paper":(.23,.129),"Masonry":(.54,.034),"Setts":(.51,.037),
                "Lime":(.59,.086),"Iron":(.67,.042),"Asphalt":(.68,.018),"Wash":(.72,.022)}
        if texture in levels:
            spread,bias=levels[texture]
            grain=pair("Add",pair("Multiply",img,node("Constant",r=spread)),node("Constant",r=bias))
        base = pair("Multiply",grain,base)
        if name in ("Brick","Concrete","Panel","PanelGrey"):
            grime = node("TextureSample",texture=lib.load_asset(folder+"/T_Lime"))
            link(pair("Divide",uv,node("Constant2Vector",r=465.,g=1500.)),grime,"UVs")
            base=pair("Multiply",base,pair("Add",grime,node("Constant",r=.69)))
    if name.startswith("Form"):
        m.set_editor_property("two_sided",True)
        tooth=node("TextureSample",texture=lib.load_asset(folder+"/T_Lime"))
        base=pair("Multiply",base,pair("Add",tooth,node("Constant",r=.48)))
    if name in ("Smoke","Vapour","Dust"):
        m.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
        output(base,"EMISSIVE_COLOR")
        drift = pair("Multiply",node("Time"),node("Constant3Vector",constant=u.LinearColor(-63.,-21.,-94.,0)))
        pos = pair("Add",node("WorldPosition"),drift)
        uv = node("ComponentMask",r=True,g=False,b=True,a=False)
        link(pos,uv,"")
        cloud = node("TextureSample",texture=lib.load_asset(folder+"/T_Wash"))
        link(pair("Divide",uv,node("Constant",r=size)),cloud,"UVs")
        edge = node("OneMinus")
        link(node("Fresnel",exponent=1.,base_reflect_fraction=0.),edge,"")
        density = pair("Multiply",pair("Multiply",edge,edge),node("Constant",r=glow))
        output(pair("Multiply",density,cloud),"OPACITY")
        if name=="Dust":
            wave = node("Sine")
            link(pair("Multiply",node("Time"),node("Constant",r=.21)),wave,"")
            output(pair("Multiply",wave,node("Constant3Vector",constant=u.LinearColor(24,7,17,0))),"WORLD_POSITION_OFFSET")
    elif name=="Overcast":
        m.set_editor_property("two_sided",True)
        m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
        output(base,"EMISSIVE_COLOR")
    else:
        output(base,"BASE_COLOR")
        if name in ("Wet","Walk","Asphalt","Tar","Puddle","Steel","Sage","Tin","Blue","Oxide","Rust"):
            sheen=pair("Multiply",img,node("Constant",r=-.33))
            output(pair("Add",sheen,node("Constant",r=rough)),"ROUGHNESS")
        else:
            output(node("Constant",r=rough),"ROUGHNESS")
        output(node("Constant",r=metal),"METALLIC")
        if glow:
            output(pair("Multiply",base,node("Constant",r=glow)),"EMISSIVE_COLOR")
    mel.layout_material_expressions(m)
    mel.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    u.log("GORN material "+name)


make("Smoke",(.007,.006,.008),size=1450.,glow=1.85)
make("Vapour",(.33,.32,.31),size=340.,glow=1.08)
make("Dust",(.96,.75,.32),size=110.,glow=2.)
def grey(v):
    return (v,v,v)
make("Overcast",grey(.46),"Wash")
make("Asphalt",grey(1.17),"Setts",470,.41,floor=True)
make("Wet",grey(1.01),"Asphalt",540,.37,floor=True)
make("Puddle",grey(.34),"Asphalt",280,.215,.23,floor=True)
make("Dry",grey(1.62),"Asphalt",430,.65,floor=True)
make("Tar",grey(.66),"Setts",280,.46,floor=True)
make("Birch",grey(1.74),"Paper",88)
make("Soil",grey(.48),"Paper",330,floor=True)
make("Grass",grey(.64),"Paper",195,floor=True)
make("Walk",grey(1.2),"Setts",277,.51,floor=True)
for name,value in dict(Concrete=1.22,Plaster=1.77,Panel=1.53,PanelGrey=1.02).items():
    make(name,grey(value),"Lime",723)
make("Brick",grey(1.98),"Masonry",412)
make("DarkBrick",grey(1.04),"Masonry",434)
make("Rust",grey(1.1),"Iron",305,.51,.23)
for name,value in dict(Sage=.95,Blue=.7,Oxide=1.38,Tin=1.86).items():
    make(name,grey(value),"Iron",397,.49,.28)
make("Window",grey(.052),"Paper",155,.19,.52)
make("Glass",grey(.16),"Wash",137,.23,.45)
make("Warm",(1,.76,.128),"Lime",213,glow=4.75)
make("Lamp",(1,.88,.57),"Paper",73,glow=19)
make("Steel",grey(.67),"Iron",262,.49,.52)
for name,v in dict(Charcoal=.12,Cream=1.44,Teal=.47,Ochre=.43,Wood=.52,Leaf=.36,Pale=1.98).items():
    make(name,grey(v),"Paper",249)
make("Red",(1,.028,.012),"Lime",135,glow=.55)
make("Enamel",grey(1.89),"Lime",155,glow=.48)
make("Amber",(1.52,1.18,.54),"Paper",172)
for i in range(4):
    make("Form"+str(i),grey(1),"Form"+str(i),glow=.39)
u.log("GORN materials complete")

u.SystemLibrary.execute_console_command(None,"Interchange.FeatureFlags.Import.FBX 0")
for file in sorted((src.parent/"GornKit").glob("*.fbx")):
    where="/Game/Gorn/Kit"
    if lib.does_asset_exist(where+"/"+file.stem):
        continue
    task=u.AssetImportTask()
    task.filename=str(file)
    task.destination_path=where
    task.automated=task.save=True
    ui=u.FbxImportUI()
    ui.automated_import_should_detect_type=False
    ui.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
    ui.import_as_skeletal=ui.import_materials=ui.import_textures=False
    ui.static_mesh_import_data.generate_lightmap_u_vs=False
    ui.static_mesh_import_data.auto_generate_collision=False
    task.options=ui
    tools.import_asset_tasks([task])
    mesh=lib.load_asset(where+"/"+file.stem)
    assert mesh
    u.log("Kit %s %s"%(file.stem,mesh.get_bounding_box()))
