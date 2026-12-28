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
        if name not in ("Overcast","Wet","Asphalt","Puddle","Warm","Lamp","Brick","Panel","Concrete","PanelGrey","Sage","Tin","Blue","Oxide","Window","Glass","Pale","Cream","Teal","Amber","Smoke","Vapour","Dust"):
            return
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
        if texture!="Sky":
            xyz = node("WorldPosition")
            def axis(r=False,g=False,b=False):
                mask = node("ComponentMask",r=r,g=g,b=b,a=False)
                link(xyz,mask,"")
                return mask
            uv = axis(True,True) if floor else pair("AppendVector",pair("Add",axis(True),axis(g=True)),axis(b=True))
            link(pair("Divide",uv,node("Constant",r=float(size))),img,"UVs")
        base = pair("Multiply",img,base)
        if name in ("Brick","Concrete","Panel","PanelGrey"):
            grime = node("TextureSample",texture=lib.load_asset(folder+"/T_Concrete"))
            link(pair("Divide",uv,node("Constant2Vector",r=135.,g=1480.)),grime,"UVs")
            base=pair("Multiply",base,pair("Add",grime,node("Constant",r=.66)))
    if name in ("Smoke","Vapour","Dust"):
        m.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
        output(base,"EMISSIVE_COLOR")
        drift = pair("Multiply",node("Time"),node("Constant3Vector",constant=u.LinearColor(-63.,-21.,-94.,0)))
        pos = pair("Add",node("WorldPosition"),drift)
        uv = node("ComponentMask",r=True,g=False,b=True,a=False)
        link(pos,uv,"")
        cloud = node("TextureSample",texture=lib.load_asset(folder+"/T_Sky"))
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
        output(node("Constant",r=rough),"ROUGHNESS")
        output(node("Constant",r=metal),"METALLIC")
        if glow:
            output(pair("Multiply",base,node("Constant",r=glow)),"EMISSIVE_COLOR")
    mel.layout_material_expressions(m)
    mel.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    u.log("GORN material "+name)


make("Smoke",(.009,.013,.017),size=1450.,glow=1.5)
make("Vapour",(.23,.28,.31),size=340.,glow=.93)
make("Dust",(.96,.57,.27),size=110.,glow=2.)
white = (1,1,1)
make("Overcast",(.26,.39,.56),"Sky")
make("Asphalt",white,"Road",410,.39,floor=True)
make("Wet",( .89,.92,.94),"Road",570,.32,floor=True)
make("Puddle",(.041,.052,.061),rough=.105,metal=.33)
make("Dry",(1.54,1.42,1.3),"Road",430,.85,floor=True)
make("Tar",(.57,.56,.58),"Road",265,.69,floor=True)
make("Birch",(1.9,1.8,1.6),"Concrete",46)
make("Soil",white,"Soil",330,floor=True)
make("Grass",(.61,.8,.42),"Soil",195,floor=True)
make("Walk",white,"Concrete",275,floor=True)
make("Concrete",(.83,.86,.81),"Concrete")
make("Plaster",(1.44,1.31,1.03),"Concrete")
make("Panel",(.78,.82,.83),"Panel",300)
make("PanelGrey",(.67,.78,.81),"Panel",300)
make("Brick",(.85,.78,.8),"Brick",416)
make("DarkBrick",(.65,.61,.55),"Brick",416)
make("Rust",white,"Rust",120,.68,.32)
for name,tint in dict(Sage=white,Blue=(.55,.8,1.3),Oxide=(1.68,.56,.45),Tin=(1.38,1.25,1.4)).items():
    make(name,tint,"Gate",230,.39,.39)
make("Window",(.032,.053,.069),rough=.16,metal=.42)
make("Glass",(.087,.117,.13),rough=.12,metal=.55)
make("Warm",(1,.48,.165),glow=1.65)
make("Lamp",(1,.51,.155),glow=14)
make("Steel",(.085,.091,.092),rough=.46,metal=.46)
for name,tint in dict(Charcoal=(.028,.03,.032),Cream=(.48,.457,.36),Amber=(.6,.245,.04),
                      Red=(.45,.065,.037),Teal=(.045,.127,.129),Ochre=(.29,.19,.075),
                      Wood=(.17,.085,.044),Leaf=(.125,.105,.038),Pale=(.41,.39,.32)).items():
    make(name,tint)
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
