"""Blender 5.3, background from project root. Keep original GLB intact."""
import sys, math
import bpy, bmesh, pathlib, numpy as np
from mathutils import Vector, Matrix
root = pathlib.Path.cwd()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(next((root/'SourceAssets/Vehicles').glob('ash-71*.glb'))))
objects = list(bpy.context.scene.objects)

sys.path.insert(0,str(pathlib.Path(__file__).parent))
import prepare
out = root/'SourceAssets/Vehicles/GornMuscleCar'
prepare.FBX = out/'FBX'
prepare.FBX.mkdir(exist_ok=True, parents=True)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=.01
rot = Matrix.Rotation(math.pi/2,4,'Z') @ Matrix.Diagonal((-100,100,100,1))
parts = {k: [] for k in ('Body','Glass','Steering','Front','Rear')}
slots = ['Paint','Stripe','Chrome','Alloy','Steel','Rubber','Ink','Tail','Amber','Lamp','Dial','Floor','Glass','Hide']
mats = {s:bpy.data.materials.new(s) for s in slots}
def islands(bm):
    seen=set()
    for v in bm.verts:
        if v in seen: continue
        chunk=[v]
        seen.add(v)
        for vert in chunk:
            for e in vert.link_edges:
                other=e.other_vert(vert)
                if other not in seen:
                    seen.add(other)
                    chunk.append(other)
        yield chunk

def finish(bm, part, slot):
    if not bm.faces: return
    bm.normal_update()
    bm.loops.layers.uv.verify()
    uv=bm.loops.layers.uv.active
    for f in bm.faces:
        # Box projection follows the car. A common scale preserves brush size across panels.
        axis=max(range(3),key=lambda a:abs(f.normal[a]))
        for loop in f.loops:
            x,y,z=loop.vert.co
            loop[uv].uv=((y if axis==0 else x)/164,(y if axis==2 else z)/128)
        f.material_index=0
    me=bpy.data.meshes.new(slot)
    bm.to_mesh(me)
    me.materials.append(mats[slot])
    obj=bpy.data.objects.new(slot,me)
    bpy.context.scene.collection.objects.link(obj)
    parts[part].append(obj)

for o in objects:
    if o.type!='MESH' or o.name.startswith('Supercharger') or ' right' in o.name: continue
    slot=slots[int(o.data.materials[0].name[:2])-1]
    bm=bmesh.new()
    bm.from_mesh(o.data)
    bm.transform(rot @ o.matrix_world)
    bmesh.ops.reverse_faces(bm,faces=bm.faces[:])
    bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=.006)
    part='Body'
    if o.name.startswith('Wheel'):
        part='Front' if 'Front' in o.name else 'Rear'
        bm.transform(Matrix.Translation(-(rot@bpy.data.objects[o.name.split(' |')[0]+' pivot'].matrix_world.translation)))
    elif o.name.startswith('Body') and slot=='Chrome':
        # Drop the small raised ASH lettering before adding Republic plates.
        letters=[]
        for vs in islands(bm):
            c=sum((v.co for v in vs),Vector())/len(vs)
            if (abs(c.y)<7 and abs(c.x+243.7)<.2 and 75<c.z<79) or (21<abs(c.y)<29 and abs(c.x-246.6)<.2 and 76<c.z<80):
                letters.extend(vs)
        bmesh.ops.delete(bm,geom=letters,context='VERTS')
    elif slot=='Glass':
        part='Glass'
    elif o.name.startswith('Interior'):
        if slot=='Paint': slot='Hide'
        if slot=='Stripe': slot='Amber'
        rim=[]
        for vs in islands(bm):
            c=sum((v.co for v in vs),Vector())/len(vs)
            if 6<c.x<21 and 24<c.y<64 and 74<c.z<110:
                rim.extend(vs)
        if rim:
            bm.verts.index_update()
            wheel=bm.copy()
            wheel.verts.index_update()
            ids={v.index for v in rim}
            bmesh.ops.delete(wheel,geom=[v for v in wheel.verts if v.index not in ids],context='VERTS')
            wheel.transform(Matrix.Rotation(math.radians(-20),4,'Y')@Matrix.Translation((-13.4,-44,-91.65)))
            finish(wheel,'Steering',slot)
            bmesh.ops.delete(bm,geom=rim,context='VERTS')
    finish(bm,part,slot)

# Raised enamel registration and stamp, clear of the old plate.
def sign(x,z,w,h,words,side):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,0,z))
    obj=bpy.context.object
    obj.dimensions=(.8,w,h)
    obj.data.materials.append(mats['Alloy'])
    parts['Body'].append(obj)
    for line,offset,size in words:
        bpy.ops.object.text_add(location=(x+side*.49,0,z+offset),rotation=(math.pi/2,0,side*math.pi/2))
        t=bpy.context.object
        t.data.body=line
        t.data.align_x=t.data.align_y='CENTER'
        t.data.size=size
        t.data.extrude=.035
        t.data.materials.append(mats['Ink'])
        bpy.ops.object.convert(target='MESH')
        parts['Body'].append(bpy.context.object)
for x,z,s in [(-245,61,-1),(247,51,1)]:
    sign(x,z,36,13,[('R E P.   A R D E N',3.65,3.3),('G  071  AR',-1.6,7)],s)
sign(248,76,11,8,[('A',0,8)],1)
for part,obs in parts.items():
    prepare.select(obs)
    if len(obs)>1: bpy.ops.object.join()
    print('ASH',part,bpy.context.object.dimensions)
    prepare.export('SM_GornMuscleCar_'+part,[bpy.context.object])
prepare.rig(dict(Root=(0,0,0),Phys_Wheel_FL=(146,83.5,36.9),Phys_Wheel_FR=(146,-83.5,36.9),
                 Phys_Wheel_BL=(-142,83.5,38.9),Phys_Wheel_BR=(-142,-83.5,38.9)), 'GornMuscleCar')
