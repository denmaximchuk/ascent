import unreal as u
from pathlib import Path


src = Path(__file__).resolve().parents[2] / "SourceAssets/Vehicles/GornMuscleCar"
dest = "/Game/Vehicles/GornMuscleCar/"
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
tasks = []
for file in sorted(src.glob("FBX/*.fbx")):
    folder = dest + ("Meshes" if file.suffix == ".fbx" else "Textures")
    if lib.does_asset_exist(folder+"/"+file.stem) and not (file.stem.endswith("_Body") and "-ReimportAshBody" in u.SystemLibrary.get_command_line()):
        continue
    task = u.AssetImportTask()
    task.filename = str(file)
    task.destination_path = folder
    task.automated = True
    task.save = task.replace_existing = task.replace_existing_settings = True
    if file.suffix == ".fbx":
        sk = file.stem.startswith("SKM")
        ui = u.FbxImportUI()
        ui.automated_import_should_detect_type = False
        ui.import_as_skeletal = sk
        ui.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH if sk else u.FBXImportType.FBXIT_STATIC_MESH
        ui.import_materials = ui.import_textures = ui.import_animations = ui.create_physics_asset = False
        data = ui.skeletal_mesh_import_data if sk else ui.static_mesh_import_data
        data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
        if not sk:
            data.generate_lightmap_u_vs = False
            data.auto_generate_collision = False
        task.options = ui
    tasks.append(task)
if tasks:
    tools.import_asset_tasks(tasks)
for asset in lib.list_assets(dest):
    obj = lib.load_asset(asset)
    if isinstance(obj, u.StaticMesh):
        u.log("ASHINFO %s %s %s" % (asset,obj.get_bounding_box(), [str(s.material_slot_name) for s in obj.static_materials]))
    if isinstance(obj, u.SkeletalMesh):
        u.log("ASHINFO %s %s" % (asset,obj.get_bounds()))

# Tone, roughness, metallic and emission in linear colour.
palette=dict(Paint=(.129,.49,.31,0), Stripe=(.36,.62,.16,0),Chrome=(.49,.38,.72,0),
    Alloy=(.42,.51,.55,0),Steel=(.096,.62,.41,0),Rubber=(.043,.87,0,0),Ink=(.009,.8,0,0),
    Tail=((.62,.023,.011),.31,0,1.8),Amber=((.71,.42,.072),.43,0,.37),
    Lamp=(.62,.34,.26,.13),Dial=((.89,.74,.36),.72,0,.65),Floor=(.043,.93,0,0),
    Glass=(.16,.45,0,0),Hide=((.088,.072,.062),.73,0,0))
fx='/Game/Vehicles/DrivingFX'
def import_texture(file,where):
    if not lib.does_asset_exist(where+'/'+file.stem):
        t=u.AssetImportTask()
        t.filename=str(file)
        t.destination_path=where
        t.automated=t.save=True
        tools.import_asset_tasks([t])
    return lib.load_asset(where+'/'+file.stem)

patina=import_texture(src/'T_Patina.png',dest+'Materials')
paper=lib.load_asset('/Game/Gorn/Materials/T_Paper')
mel=u.MaterialEditingLibrary
prop=u.MaterialProperty

def material(slot,mask=None):
    folder=fx if mask else dest+'Materials'
    name='M_'+slot
    if lib.does_asset_exist(folder+'/'+name):
        return lib.load_asset(folder+'/'+name)
    mat=tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('two_sided',True)
    def node(kind,**props):
        expr=mel.create_material_expression(mat,getattr(u,'MaterialExpression'+kind))
        for k,v in props.items():expr.set_editor_property(k,v)
        return expr
    def link(a,b,pin,out=''):
        assert mel.connect_material_expressions(a,out,b,pin),pin
    def output(expr,key):
        assert mel.connect_material_property(expr,'',getattr(prop,'MP_'+key))
    def col(v):
        return node('Constant3Vector',constant=u.LinearColor(*(v if isinstance(v,tuple) else (v,v,v)),1))
    def op(kind,a,b,channel=''):
        expr=node(kind)
        link(a,expr,'A',channel)
        link(b if not isinstance(b,(float,int)) else node('Constant',r=b),expr,'B')
        return expr
    def mul(a,b,c=''):return op('Multiply',a,b,c)
    if mask or slot=='Glass':
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    if mask:
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        img=node('TextureSample',texture=mask)
        if slot=='Shadow':
            alpha=node('Constant',r=.88)
            output(col(.002),'EMISSIVE_COLOR')
        elif slot=='Tread':
            mat.set_editor_property('used_with_instanced_static_meshes',True)
            def value(i):
                interp=node('VertexInterpolator')
                link(node('PerInstanceCustomData',data_index=i),interp,'')
                return interp
            left=op('Subtract',value(0),node('Time'))
            fade=node('Saturate')
            link(mul(left,.5),fade,'')
            alpha=mul(fade,value(1))
            output(col(.003),'EMISSIVE_COLOR')
        else:
            mat.set_editor_property('used_with_niagara_sprites',True)
            age=node('ParticleRelativeTime')
            alpha=node('OneMinus')
            link(age,alpha,'')

            tint={'Chalk':.98,'Breath':.37,'Rush':1.39,'Hatch':1.57,'Silt':(.38,.31,.23),'Spray':.82}
            output(col(tint[slot]),'EMISSIVE_COLOR')
            lift={'Chalk':74,'Breath':49,'Rush':4,'Hatch':24,'Silt':45,'Spray':38}
            output(mul(age,col((0,0,lift[slot]))),'WORLD_POSITION_OFFSET')
        coverage=mul(img,alpha,'R')
        if slot=='Chalk':
            coverage=mul(coverage,.58)
            coverage.set_editor_property('desc','Dry wash')
        output(coverage,'OPACITY')
    else:
        v,r,m,e=palette[slot]
        wash=node('TextureSample',texture=patina)
        oil=node('TextureSample',texture=paper)
        link(node('TextureCoordinate',u_tiling=1.6,v_tiling=1.6),oil,'UVs')
        base=mul(col(v),op('Add',mul(wash,1.24,'R'),.51))
        base=mul(base,op('Add',mul(oil,1.18,'RGB'),.68))
        def stain(a,b,ch,strength):
            mix=node('LinearInterpolate')
            link(a,mix,'A')
            link(col(b),mix,'B')
            link(mul(wash,strength,ch),mix,'Alpha')
            return mix
        if slot in ('Paint','Stripe','Chrome','Alloy','Steel'):
            base=stain(base,(.19,.067,.028),'G',.91)
        base=stain(base,.52 if m else .23,'B',.91 if m else .39)
        output(base,'BASE_COLOR')
        if slot=='Glass':
            output(op('Add',mul(wash,.15,'R'),.025),'OPACITY')
        else:
            output(op('Add',mul(wash,.19,'G'),r),'ROUGHNESS')
            output(node('Constant',r=m),'METALLIC')
            if e:output(mul(base,e),'EMISSIVE_COLOR')
    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    assert lib.save_loaded_asset(mat,False)
    return mat

cache={}
for part in ['Body','Front','Rear','Glass','Steering']:
    mesh=lib.load_asset(dest+'Meshes/SM_GornMuscleCar_'+part)
    changed=False
    for i,slot in enumerate(mesh.static_materials):
        key=str(slot.material_slot_name)
        if key not in cache:cache[key]=material(key)
        if mesh.get_material(i)!=cache[key]:
            mesh.set_material(i,cache[key])
            changed=True
    if changed:assert lib.save_loaded_asset(mesh,False)
for file in sorted((src.parents[1]/'DrivingFX').glob('*.png')):
    material(file.stem[2:],import_texture(file,fx))
u.log('ASH materials ready')
