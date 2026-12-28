"""Run with Blender 5.3 in background from the project root."""
import bpy as b
from mathutils import Matrix, Vector
from pathlib import Path
import math, json, struct, hashlib, sys, os
import numpy as np

HERE=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(HERE))
import wear, finishes

OUT=HERE.parents[1]/'SourceAssets/Vehicles/LuxurySUV'
SRC=OUT.parent/'luxury-suv.glb'
FBX=OUT/'FBX'
TEX=OUT/'Textures'
CLEAN='LuxurySUV_Clean'
WORN='LuxurySUV_Gorn_Worn'
DIGEST='40990c9f7c06e5407d8f52186ec2a393322e339acfaf88cd8a50e382daa5f8b8'
WHEELS=['Wheel_FL','Wheel_FR','Wheel_RL','Wheel_RR']
BONES=dict(zip(WHEELS,['Phys_Wheel_FL','Phys_Wheel_FR','Phys_Wheel_BL','Phys_Wheel_BR']))
EXPECTED=np.array([[147,84.5,39],[147,-84.5,39],[-150,85,39],[-150,-85,39]])
KINDS=['Body','Glass','Wheel','Steering']


def save_json(path, data):
    path.write_text(json.dumps(data,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')


def source():
    raw=SRC.read_bytes()
    assert hashlib.sha256(raw).hexdigest()==DIGEST
    size=struct.unpack_from('<I',raw,12)[0]
    doc=json.loads(raw[20:20+size])
    assert len(doc['meshes'])==3 and len(doc['materials'])==61 and len(doc['images'])==20
    assert not doc.get('skins') and len(doc['nodes'])==6
    for im in doc['images']:
        v=doc['bufferViews'][im['bufferView']]
        start=28+size+v.get('byteOffset',0)
        file=im['name']+('.png' if im['mimeType']=='image/png' else '.jpg')
        (TEX/'Clean'/file).write_bytes(raw[start:start+v['byteLength']])
        im['uri']='Textures/Clean/'+file
        del im['bufferView']
    return {k:doc[k] for k in ('asset','images','materials','samplers','textures')}


def points(mesh):
    a=np.empty(3*len(mesh.vertices),dtype='f')
    mesh.vertices.foreach_get('co',a)
    return a.reshape(-1,3)


def select(objects):
    b.ops.object.select_all(action='DESELECT')
    for o in objects:
        o.select_set(True)
    b.context.view_layer.objects.active=objects[0]


def export(name,objects):
    select(objects)
    result=b.ops.export_scene.fbx(filepath=str(FBX/(name+'.fbx')),use_selection=True,
        global_scale=1,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='Y',axis_up='Z',primary_bone_axis='X',secondary_bone_axis='-Y',
        use_armature_deform_only=True,add_leaf_bones=False,bake_anim=False,
        use_mesh_modifiers=False,use_triangles=True,path_mode='RELATIVE',embed_textures=False)
    assert 'FINISHED' in result


def rig(centers, model='LuxurySUV'):
    scene=b.context.scene
    arm=b.data.armatures.new(model)
    obj=b.data.objects.new('Armature',arm)
    scene.collection.objects.link(obj)
    select([obj])
    b.ops.object.mode_set(mode='EDIT')
    verts,faces=[],[]
    for name,p in centers.items():
        bone=arm.edit_bones.new(name)
        bone.head=p
        bone.tail=Vector(p)+Vector((16,0,0))
        bone.align_roll(Vector((0,0,1)))
        if name!='Root':
            bone.parent=arm.edit_bones['Root']
        # A weighted, non-rendering cage. Never use as an automatically generated collision hull.
        start=len(verts)
        for i in range(8):
            scale=(130,68,35) if name=='Root' else (2,2,2)
            v=[(1 if i & (1<<j) else -1)*k for j,k in enumerate(scale)]
            if name=='Root':
                v[2]+=74
            verts.append(Vector(p)+Vector(v))
        for q in [(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)]:
            faces.extend([[start+q[i] for i in t] for t in ((0,1,2),(0,2,3))])
    b.ops.object.mode_set(mode='OBJECT')
    obj.show_in_front=True
    me=b.data.meshes.new('SKM_'+model)
    me.from_pydata(verts,[],faces)
    proxy=b.data.objects.new(me.name,me)
    scene.collection.objects.link(proxy)
    for i,name in enumerate(centers):
        proxy.vertex_groups.new(name=name).add(list(range(i*8,i*8+8)),1,'REPLACE')
    proxy.parent=obj
    proxy.modifiers.new('Skin','ARMATURE').object=obj
    export('SKM_'+model,[obj,proxy])
    proxy.hide_render=True
    proxy.hide_set(True)
    return obj


def split_glass(body):
    select([body])
    me=body.data
    b.ops.object.mode_set(mode='EDIT')
    b.ops.mesh.select_all(action='DESELECT')
    b.ops.object.mode_set(mode='OBJECT')
    flags=np.array([me.materials[f.material_index].name in ('Glass','Glass_Dark') for f in me.polygons])
    me.polygons.foreach_set('select',flags)
    b.ops.object.mode_set(mode='EDIT')
    b.ops.mesh.separate(type='SELECTED')
    b.ops.object.mode_set(mode='OBJECT')
    glass=next(o for o in b.context.selected_objects if o!=body)
    glass.name='Glass'
    for o in [body,glass]:
        select([o])
        b.ops.object.material_slot_remove_unused()
    assert len(glass.data.polygons)==3386 and len(glass.data.materials)==2
    return glass


def prepare():
    b.ops.wm.read_factory_settings(use_empty=True)
    b.context.preferences.filepaths.save_version=0
    for path in [FBX,TEX/'Clean',TEX/'Wear',OUT/'Renders']:
        path.mkdir(exist_ok=True,parents=True)
    doc=source()
    b.ops.import_scene.gltf(filepath=str(SRC))
    scene=b.context.scene
    assert len(scene.objects)==6 and len(b.data.images)==20
    assert sum(len(o.data.polygons) for o in scene.objects)==157159
    objects={o.name:o for o in scene.objects}
    assert all(o.parent==objects['Body'] for name,o in objects.items() if name!='Body')
    # glTF importer already mapped Y-up into Z-up. Rotate nose from -Y to +X.
    rot=Matrix.Rotation(math.pi/2,4,'Z')
    transforms={name:o.matrix_world.copy() for name,o in objects.items()}
    for mesh in b.data.meshes:
        mesh.transform(rot @ Matrix.Scale(100,4))
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    for name,o in objects.items():
        old=transforms[name]
        o.parent=None
        o.matrix_world=Matrix.Translation(rot @ old.translation*100) @ rot @ old.to_3x3().to_4x4() @ rot.inverted()
    b.context.view_layer.update()
    all_points=np.array([o.matrix_world @ Vector(v) for o in scene.objects for v in o.bound_box])
    dims=all_points.max(0)-all_points.min(0)
    assert np.allclose(dims,[496.459,235.404,184.811],atol=.01),dims
    centers={'Root':[0,0,0]}
    for name,p in zip(WHEELS,EXPECTED):
        o=objects[name]
        v=points(o.data)
        assert np.allclose(o.location,p,atol=.001) and np.allclose(v.max(0)+v.min(0),0,atol=.001)
        assert np.allclose(np.ptp(v,axis=0),[78,30.042,78],atol=.002)
        assert abs(np.linalg.norm(v[:,[0,2]],axis=1).max()-39)<.001
        centers[BONES[name]]=np.round(np.array(o.location),3).tolist()
    assert np.allclose(objects['Steering_Wheel'].location,[34,41,93],atol=.001)
    for im in doc['images']:
        image=b.data.images[im['name']]
        if image.packed_file:
            image.unpack(method='REMOVE')
        image.filepath=str(OUT/im['uri'])
        image.reload()
        assert image.size[0]>0
    objects['Glass']=split_glass(objects['Body'])
    arm=rig(centers)
    parts={}
    for kind,key in zip(KINDS,['Body','Glass','Wheel_FL','Steering_Wheel']):
        obj=objects[key]
        mesh=obj.data
        mesh.name='SM_LuxurySUV_'+kind
        wear.project(mesh,kind)
        original=obj.matrix_world.copy()
        obj.matrix_world=Matrix.Identity(4)
        obj.name=mesh.name
        export(mesh.name,[obj])
        obj.matrix_world=original
        parts[kind]=dict(triangles=len(mesh.polygons),materials=[m.name for m in mesh.materials],
                         bounds_cm=np.round(np.array([points(mesh).min(0),points(mesh).max(0)],dtype=float),4).tolist())
    if '--reuse-masks' not in sys.argv:
        wear.generate(TEX/'Wear')
    maps={}
    for key in ['Exterior','Cabin','Wheel','Grip']:
        im=b.data.images.load(str(TEX/'Wear'/(key+'.png')))
        im.colorspace_settings.name='Non-Color'
        maps[key]=im
    group=finishes.controls()
    recipes={}
    clean,worn=[b.data.collections.new(n) for n in (CLEAN,WORN)]
    for coll in (clean,worn):
        scene.collection.children.link(coll)
    cache={}
    placements={}
    for name,o in objects.items():
        kind='Wheel' if name in WHEELS else 'Steering' if name=='Steering_Wheel' else name
        tr=o.matrix_world.copy()
        placements[name]=dict(part=kind,bone=BONES.get(name,'Root'),
            ue_cm=[round(k,4) for k in [tr.translation.x,-tr.translation.y,tr.translation.z]],
            blender_matrix_cm=[[round(v,6) for v in row] for row in tr])
        for coll in list(o.users_collection):
            coll.objects.unlink(o)
        clean.objects.link(o)
        o.name='Clean_'+name
        o.parent=arm
        o.parent_type='BONE'
        o.parent_bone=BONES.get(name,'Root')
        b.context.view_layer.update()
        o.matrix_world=tr
        other=o.copy()
        worn.objects.link(other)
        other.name='Gorn_'+name
        recipes.setdefault(kind,{})
        for slot in other.material_slots:
            mat=slot.material
            key=(kind,mat.name)
            if key not in cache:
                cache[key]=finishes.finish(mat,kind,group,maps)
            dest,recipe=cache[key]
            recipes[kind][mat.name]=recipe
            slot.link='OBJECT'
            slot.material=dest
        assert other.data==o.data
    clean.hide_render=clean.hide_viewport=True
    b.context.view_layer.update()
    for name,o in objects.items():
        assert np.allclose(b.data.objects['Gorn_'+name].matrix_world,placements[name]['blender_matrix_cm'],atol=.001)
    meta=dict(source_sha256=DIGEST,blender=b.app.version_string,dimensions_cm=dims.round(4).tolist(),
              parts=parts,placements=placements,bones_blender_cm=centers,triangles=157159)
    save_json(OUT/'Vehicle.json',meta)
    save_json(OUT/'Clean.json',doc)
    save_json(OUT/'Gorn.json',dict(parameters=finishes.DEFAULTS,recipes=recipes))
    for image in b.data.images:
        image.filepath=b.path.relpath(image.filepath,start=str(OUT))
    b.ops.object.select_all(action='DESELECT')
    b.ops.wm.save_as_mainfile(filepath=str(OUT/'LuxurySUV.blend'),compress=True,relative_remap=False)
    print('PREPARED',dims,centers)


if __name__=='__main__':
    prepare()
