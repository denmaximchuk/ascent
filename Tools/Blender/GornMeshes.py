"""Original low-poly autumn trees and cast lettering for the district."""
import bpy
import math
from mathutils import Vector as V
from pathlib import Path
from random import Random

root = Path(__file__).resolve().parents[2]/"SourceAssets/GornKit"
root.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
rng = Random(311)
rand = rng.uniform
tau = math.tau


def export(obj, name):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(root/("SM_"+name+".fbx")),use_selection=True,
                             axis_forward="Y",axis_up="Z",bake_anim=False,mesh_smooth_type="FACE")
    bpy.data.objects.remove(obj,do_unlink=True)


def polygon(points, slot):
    faces.append(tuple(range(len(vertices),len(vertices)+len(points))))
    vertices.extend(points)
    indices.append(slot)


def branch(a,b,r,s,level):
    direction=(b-a).normalized()
    x=direction.orthogonal().normalized()
    y=direction.cross(x)
    n=7 if r>.065 else 3
    ring=[x*math.cos(i*tau/n)+y*math.sin(i*tau/n) for i in range(n)]
    for i,v in enumerate(ring):
        w=ring[i-1]
        polygon([a+r*w,a+r*v,b+s*v,b+s*w],0)
    if level:
        for i in range(3 if level>1 else 2):
            angle=rand(0,tau)+i*2.399
            lateral=rand(.18,.42) if kind==1 else rand(.45,1.1)
            offset=V((math.cos(angle)*lateral,math.sin(angle)*lateral,rand(.05,.72)))
            if kind==0 and level==1:
                offset.z-=1.1
            base=a.lerp(b,rand(.43,1) if i else 1)
            end=base+(direction+offset).normalized()*(b-a).length*rand(.55,.88)
            branch(base,end,s,s*.49,level-1)
    else:
        for j in range(leaves):
            p=a.lerp(b,rand(.12,1))+V([rand(-.16,.16) for _ in range(3)])
            v=V([rand(-1,1) for _ in range(3)]).normalized()*rand(.055,.122)
            w=v.orthogonal().normalized()*v.length*.46
            slot=rng.choice([1,1,2])
            polygon([p-v,p+w,p+v,p-w],slot)
            polygon([p-w,p+v,p+w,p-v],slot)


def mesh(name,slots):
    geo=bpy.data.meshes.new(name)
    geo.from_pydata(vertices,[],faces)
    geo.update()
    for slot in slots:
        geo.materials.append(bpy.data.materials.get(slot) or bpy.data.materials.new(slot))
    for f,k in zip(geo.polygons,indices):
        f.material_index=k
    obj=bpy.data.objects.new(name,geo)
    bpy.context.collection.objects.link(obj)
    export(obj,name)


for kind,leaves in enumerate([5,4,8,0,3,6]):
    vertices,faces,indices=[],[],[]
    h=[8,11,7,8,5,1.45][kind]
    base=V((0,0,-.17))
    for k in range(12):
        top=base+V((rand(-.12,.12),rand(-.12,.12),h/12))
        radius=(13-k)*h*.002
        branch(base,top,radius,radius*.92,0)
        if k>=3 or kind==5:
            for j in range(2):
                angle=2.4*k+j*3
                spread=(.12 if kind==1 else .27)*h*(1-k/17)
                d=V((math.cos(angle)*spread,math.sin(angle)*spread,rand(.10,.24)*h))
                origin=base if kind!=5 else V((0,0,-.04))
                branch(origin,origin+d,.009*h,.005*h,2 if kind in (4,5) else 3)
        base=top
    mesh("Tree%d"%kind,["Bark","Autumn","Leaf"])

vertices,faces,indices=[],[],[]
for j in range(29):
    p=V((rand(-.44,.44),rand(-.44,.44),0))
    polygon([p,p+V((.022,.013,0)),p+V((rand(-.18,.18),rand(-.15,.15),rand(.18,.62)))],0)
    polygon(list(reversed(vertices[-3:])),0)
mesh("Reeds",["Ochre"])
vertices,faces,indices=[],[],[]
for i in range(42):
    def point(j):
        a=tau*j/42
        r=.41+.064*math.sin(5*a)+.038*math.cos(9*a)+.028*math.sin(13*a)
        return (r*math.cos(a),r*math.sin(a),0)
    polygon([(0,0,0),point(i),point(i+1)],0)
mesh("Pool",["Water"])

for glyph in "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ./":
    bpy.ops.object.text_add()
    obj=bpy.context.object
    obj.data.body=glyph
    obj.data.extrude=.013
    bpy.ops.object.convert(target="MESH")
    xs=[v.co.x for v in obj.data.vertices]
    for v in obj.data.vertices:
        x,y,z=v.co
        v.co=(x-(max(xs)+min(xs))/2,-z,y-.34)
    export(obj,"Glyph%d"%ord(glyph))
