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
        if name not in ("Wet","Puddle","Warm","Brick","Panel","Concrete","PanelGrey"):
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
    if name=="Overcast":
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


white = (1,1,1)
make("Overcast",(3,3,3),"Sky")
make("Asphalt",white,"Road",410,.64,floor=True)
make("Wet",( .89,.92,.94),"Road",570,.56,floor=True)
make("Puddle",(.041,.052,.061),rough=.2,metal=.19)
make("Dry",(1.54,1.42,1.3),"Road",430,.85,floor=True)
make("Tar",(.57,.56,.58),"Road",265,.69,floor=True)
make("Birch",(1.9,1.8,1.6),"Concrete",46)
make("Soil",white,"Soil",330,floor=True)
make("Grass",(.61,.8,.42),"Soil",195,floor=True)
make("Walk",white,"Concrete",275,floor=True)
make("Concrete",white,"Concrete")
make("Plaster",(1.44,1.31,1.03),"Concrete")
make("Panel",white,"Panel",300)
make("PanelGrey",(.67,.78,.81),"Panel",300)
make("Brick",white,"Brick",416)
make("DarkBrick",(.65,.61,.55),"Brick",416)
make("Rust",white,"Rust",120,.68,.32)
for name,tint in dict(Sage=white,Blue=(.55,.8,1.3),Oxide=(1.68,.56,.45),Tin=(1.38,1.25,1.4)).items():
    make(name,tint,"Gate",230,.57,.27)
make("Window",(.05,.085,.12),rough=.21,metal=.42)
make("Glass",(.11,.155,.17),rough=.17,metal=.55)
make("Warm",(1,.52,.18),glow=.62)
make("Lamp",(1,.62,.26),glow=7)
make("Steel",(.085,.091,.092),rough=.46,metal=.46)
for name,tint in dict(Charcoal=(.028,.03,.032),Cream=(.62,.572,.463),Amber=(.78,.32,.034),
                      Red=(.45,.065,.037),Teal=(.024,.173,.166),Ochre=(.29,.19,.075),
                      Wood=(.17,.085,.044),Leaf=(.125,.105,.038),Pale=(.34,.32,.26)).items():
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
