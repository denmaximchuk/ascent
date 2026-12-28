"""Render the linked variants with identical cameras, light and sampling."""
import bpy as b
from mathutils import Vector
from pathlib import Path
import math,sys

OUT=Path(__file__).resolve().parents[2]/'SourceAssets/Vehicles/LuxurySUV'
b.ops.wm.open_mainfile(filepath=str(OUT/'LuxurySUV.blend'))
scene=b.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=32
scene.cycles.seed=42
scene.cycles.use_denoising=True
scene.cycles.max_bounces=6
scene.cycles.transparent_max_bounces=12
scene.render.resolution_x=1280
scene.render.resolution_y=720
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.use_file_extension=True
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
devices=b.context.preferences.addons['cycles'].preferences
if devices.get_devices_for_type('OPTIX') and any(d.type=='OPTIX' for d in devices.devices):
    devices.compute_device_type='OPTIX'
    for d in devices.devices:
        d.use=d.type=='OPTIX'
    scene.cycles.device='GPU'

scene.world=b.data.worlds.new('Studio')
scene.world.color=(.56,.60,.66)
scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.30,.33,.36,1)
cam=b.data.cameras.new('Studio')
camera=b.data.objects.new('Camera',cam)
scene.collection.objects.link(camera)
scene.camera=camera
cam.clip_start=.4
cam.clip_end=50000


def point(obj,loc,target):
    obj.location=loc
    obj.rotation_euler=(Vector(target)-Vector(loc)).to_track_quat('-Z','Y').to_euler()


def softbox(loc,w,h,kw,color):
    light=b.data.lights.new('Softbox','AREA')
    light.shape='RECTANGLE'
    light.size=w
    light.size_y=h
    light.energy=kw*5.8e6
    light.color=color
    obj=b.data.objects.new('Softbox',light)
    scene.collection.objects.link(obj)
    point(obj,loc,(0,0,85))


softbox((240,350,520),550,235,1.15,(1,.957,.90))
softbox((-330,-210,420),540,110,1.4,(.85,.92,1))
softbox((350,-420,235),530,95,.7,(1,1,1))
softbox((-360,380,190),460,65,.52,(1,.97,.94))


def material(name,color,alpha=1):
    m=b.data.materials.new(name)
    node=m.node_tree.nodes.get('Principled BSDF')
    node.inputs['Base Color'].default_value=(*color,1)
    node.inputs['Roughness'].default_value=.67
    node.inputs['Alpha'].default_value=alpha
    return m


b.ops.mesh.primitive_plane_add(size=35000,location=(0,0,-.015))
b.context.object.data.materials.append(material('Studio floor',(.22,.235,.25)))
views={
    '01_Front':((730,655,301),(0,0,87),53),
    '02_Rear':((-730,655,291),(-10,0,87),53),
    '03_Side':((0,1120,165),(0,0,87),69),
    '04_Driver':((-26,41,143),(100,32,105),19),
    '05_Cabin':((12,3,155),(-38,38,86),25),
    '06_Detail':((9,286,79),(116,97,57),58)
}


def shoot(variant,key,view):
    loc,target,lens=view
    scene.view_settings.exposure=.75 if key[:2] in ('04','05') else 0
    point(camera,loc,target)
    cam.lens=lens
    scene.render.filepath=str(OUT/'Renders'/(variant+'_'+key+'.png'))
    print('SHOT',scene.render.filepath,flush=True)
    b.ops.render.render(write_still=True)


def line(a,c,r,m):
    v=Vector(c)-Vector(a)
    b.ops.mesh.primitive_cylinder_add(vertices=16,radius=r,depth=v.length,location=Vector(a)+v*.5)
    obj=b.context.object
    obj.rotation_euler=v.to_track_quat('Z','Y').to_euler()
    obj.data.materials.append(m)


def ball(p,r,m):
    b.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=12,radius=r,location=p)
    b.context.object.data.materials.append(m)


def technical():
    # Keep one shared diagram for both finishes. Use uniform ghost geometry to expose all joints.
    ghost=material('Ghost',(.07,.12,.17),.085)
    joint=material('Hub',(.95,.18,.012))
    link=material('Link',(.01,.18,.54))
    ink=material('Labels',(.001,.009,.021))
    for obj in b.data.collections['LuxurySUV_Clean'].objects:
        for slot in obj.material_slots:
            slot.link='OBJECT'
            slot.material=ghost
    arm=b.data.objects['Armature']
    for bone in arm.data.bones:
        p=bone.head_local
        if bone.parent:
            line(bone.parent.head_local,p,2,link)
            line(p-Vector((0,23,0)),p+Vector((0,23,0)),2.2,joint)
        ball(p,8,joint)
        line(p,bone.tail_local,3,link)
        height=102 if bone.name.endswith('_FL') else 68
        b.ops.object.text_add(location=p+Vector((0,0,height)))
        text=b.context.object
        text.data.body=bone.name
        text.data.align_x='CENTER'
        text.data.size=13
        text.rotation_euler=(Vector((460,970,675))-text.location).to_track_quat('Z','Y').to_euler()
        text.data.materials.append(ink)
        line(p,p+Vector((0,0,height-4)),.65,link)
    scene.cycles.transparent_max_bounces=36
    shoot('Shared','07_Skeleton',((460,970,675),(0,0,55),63))


args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
for variant in ['Gorn_Worn','Clean']:
    for label in ['Gorn_Worn','Clean']:
        col=b.data.collections['LuxurySUV_'+label]
        col.hide_render=col.hide_viewport=(label!=variant)
    for key,view in views.items():
        if not args or key[:2] in args:
            shoot(variant,key,view)
if not args or '07' in args:
    technical()
