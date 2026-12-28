"""Independent GLB, blend, FBX and image acceptance checks. NO Unreal import."""
import sys,json,hashlib,struct
from pathlib import Path
import bpy as b
import numpy as np
from mathutils import Vector
from io_scene_fbx import parse_fbx

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from prepare import OUT,SRC,DIGEST,FBX,TEX,points,WORN,CLEAN,EXPECTED,WHEELS,BONES

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def close(actual,expected,tol=.001):
    assert np.allclose(actual,expected,rtol=0,atol=tol),(actual,expected)

def uv(mesh, name='WearUV'):
    a=np.empty(2*len(mesh.loops),dtype='f')
    mesh.uv_layers[name].uv.foreach_get('vector',a)
    assert np.isfinite(a).all()
    if name=='WearUV':
        assert a.min()>=0 and a.max()<=1
    return a

def glass(m):
    return next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED').inputs['Alpha'].default_value

def verify():
    assert sha(SRC)==DIGEST
    meta=json.loads((OUT/'Vehicle.json').read_text())
    assert meta['triangles']==157159
    close(meta['dimensions_cm'],[496.459,235.404,184.811],.01)
    b.ops.wm.open_mainfile(filepath=str(OUT/'LuxurySUV.blend'))
    base=b.data.collections[CLEAN]
    worn=b.data.collections[WORN]
    assert len(base.objects)==len(worn.objects)==7
    base.hide_viewport=False
    b.context.view_layer.update()
    assert sum(len(o.data.polygons) for o in base.objects)==157159
    assert len({o.data.name for o in worn.objects})==4
    stats={}
    for name,p in meta['placements'].items():
        a=base.objects['Clean_'+name]
        c=worn.objects['Gorn_'+name]
        assert a.data==c.data and a.parent_bone==c.parent_bone==p['bone']
        close(a.matrix_world,c.matrix_world)
        close(a.matrix_world,p['blender_matrix_cm'])
        assert a.data.uv_layers.keys()==['UVMap','WearUV']
        assert all(m.material for m in c.material_slots)
        assert any(m.material.name.startswith('Gorn_') for m in c.material_slots)
        if name in WHEELS:
            close(a.location[:] if not a.parent else a.matrix_world.translation,EXPECTED[WHEELS.index(name)])
            close(a.matrix_world.to_3x3()@Vector((0,1,0)),(0,1 if name.endswith('L') else -1,0))
        if name=='Glass':
            for obj in [a,c]:
                close(sorted(glass(s.material) for s in obj.material_slots),[.42,.78])
        if name=='Body':
            for key in ('Seat_Cream','Seat_Insert_Cream','Screens','Pedal','Belt','Wood','Carpet'):
                assert key in a.data.materials
            assert c.material_slots['Screens'].material==a.material_slots['Screens'].material
        stats[p['part']]=[points(a.data).copy(),uv(a.data),uv(a.data,'UVMap')]
    for image in b.data.images:
        if image.source=='FILE':
            assert image.filepath.startswith('//') and Path(b.path.abspath(image.filepath)).is_file(),image.filepath
            assert image.size[0]>0
    assert len(list((TEX/'Clean').glob('*')))==20
    assert len(list((TEX/'Wear').glob('*.png')))==4
    assert len(list(FBX.glob('*.fbx')))==5
    b.ops.wm.read_factory_settings(use_empty=True)
    for path in sorted(FBX.glob('*.fbx')):
        tree,_=parse_fbx.parse(str(path))
        fields={p.props[0]:p.props[-1] for el in tree.elems if el.id==b'GlobalSettings'
                for tags in el.elems if tags.id==b'Properties70' for p in tags.elems}
        close(fields[b'UnitScaleFactor'],1,1e-6)
        assert fields[b'UpAxis']==2 and fields[b'UpAxisSign']==1
        for group in tree.elems:
            if group.id!=b'Objects': continue
            for obj in group.elems:
                if obj.id!=b'Model': continue
                for tags in obj.elems:
                    if tags.id==b'Properties70':
                        for prop in tags.elems:
                            if prop.props[0] in (b'Lcl Rotation',b'PreRotation',b'PostRotation'):
                                close(prop.props[-3:],[0]*3)
                            if prop.props[0]==b'Lcl Scaling':
                                close(prop.props[-3:],[1]*3)
        assert 'FINISHED' in b.ops.wm.fbx_import(filepath=str(path))
    rig=b.data.objects['Armature']
    bones=rig.data.bones
    assert len(bones)==5 and bones['Root'].parent is None
    close(rig.matrix_world.to_3x3(),np.eye(3)*.01,.000001)
    for name,center in meta['bones_blender_cm'].items():
        bone=bones[name]
        assert name=='Root' or bone.parent==bones['Root']
        close(bone.head_local,center)
        close(bone.matrix_local.to_3x3(),np.eye(3))
    proxy=b.data.objects['SKM_LuxurySUV']
    assert proxy.find_armature()==rig and len(proxy.data.polygons)==60
    assert all(len(v.groups)==1 and v.groups[0].weight==1 for v in proxy.data.vertices)
    for name,center in meta['bones_blender_cm'].items():
        group=proxy.vertex_groups[name]
        vs=[v.co[:] for v in proxy.data.vertices if v.groups[0].group==group.index]
        assert len(vs)==8
        if name!='Root':close(np.mean(vs,axis=0),center)
    geometry=hashlib.sha256()
    scene_points=[]
    for kind,info in meta['parts'].items():
        obj=b.data.objects['SM_LuxurySUV_'+kind]
        me=obj.data
        assert me.uv_layers.keys()==['UVMap','WearUV']
        assert len(me.polygons)==info['triangles']
        assert all(len(f.vertices)==3 and f.area>0 for f in me.polygons)
        assert len(me.materials)==len(info['materials'])
        close(obj.matrix_world.to_3x3(),np.eye(3)*.01,.000001)
        close(obj.location,[0,0,0])
        coords=points(me)
        close(coords,stats[kind][0])
        close(uv(me),stats[kind][1],.00001)
        close(uv(me,'UVMap'),stats[kind][2],.00001)
        geometry.update(uv(me,'UVMap').tobytes())
        triangles=np.empty(len(me.loops),dtype=np.int32)
        me.loops.foreach_get('vertex_index',triangles)
        geometry.update(triangles.tobytes())
        geometry.update(coords.tobytes())
        geometry.update(uv(me).tobytes())
        close([coords.min(0),coords.max(0)],info['bounds_cm'])
        for p in meta['placements'].values():
            if p['part']==kind:
                t=np.array(p['blender_matrix_cm'])
                scene_points.append(coords@t[:3,:3].T+t[:3,3])
    close(np.ptp(np.concatenate(scene_points),axis=0),meta['dimensions_cm'])
    close([glass(b.data.materials[k]) for k in ('Glass','Glass_Dark')],[.42,.78])
    assert len(b.data.images)==20 and all(i.size[0]>0 for i in b.data.images)
    print('PASS: 5 FBX, Root + 4 wheels, 40 weighted vertices, 157159 triangles, 2 UVs, 20 textures + 4 masks, glass, cabin')
    if '--renders' in sys.argv:
        files=list((OUT/'Renders').glob('*.png'))
        assert len(files)==13
        for f in files:
            assert struct.unpack('>II',f.read_bytes()[16:24])==(1280,720)
        for f in (OUT/'Renders').glob('Clean*.png'):
            assert sha(f)!=sha(f.with_name(f.name.replace('Clean','Gorn_Worn')))
        print('PASS: six distinct pairs and one shared rig image')
    result={'geometry':geometry.hexdigest()}
    for f in list(TEX.glob('*/*'))+list(OUT.glob('*.json')):
        result[str(f.relative_to(OUT))]=sha(f)
    print('FINGERPRINT',hashlib.sha256(json.dumps(result,sort_keys=True).encode()).hexdigest())


verify()
