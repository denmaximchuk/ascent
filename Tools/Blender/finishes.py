import bpy
from wear import INTERIOR

DEFAULTS = dict(PaintColor=[.026,.033,.041,1], DirtAmount=1., PaintWear=1.,
                RustAmount=1., InteriorWear=1., GlassDirt=1.)
KEEP = set('LED LED_Red Screens Lamp_Amber Lamp_RedDark Projector Reflector Mirror'.split())


def controls():
    group = bpy.data.node_groups.new('Gorn_Wear', 'ShaderNodeTree')
    output = group.nodes.new('NodeGroupOutput')
    output.location = (320,0)
    for i,(name,value) in enumerate(DEFAULTS.items()):
        color = isinstance(value,list)
        group.interface.new_socket(name=name,in_out='OUTPUT',socket_type='NodeSocketColor' if color else 'NodeSocketFloat')
        node=group.nodes.new('ShaderNodeRGB' if color else 'ShaderNodeValue')
        node.location=(0, -i*135 if not color else 180)
        node.name=node.label=name
        node.outputs[0].default_value=value
        group.links.new(node.outputs[0],output.inputs[name])
    return group


def finish(src, kind, group, maps):
    name=src.name
    if name in KEEP:
        return src, None
    cabin=name in INTERIOR and kind=='Body'
    glass=name in ('Glass','Glass_Dark','Lens','Lens_Red')
    paint=name=='Paint_Pearl'
    tyre=name in ('Sidewall','Tyre','Tread_Car')
    seat=name.startswith('Seat_')
    region={'Wheel':'Wheel','Steering':'Grip'}.get(kind,'Cabin' if cabin else 'Exterior')
    # Red = deposits, green = abrasion, blue = corrosion (or foot traffic in cabin).
    if glass:
        layers=[('R','GlassDirt',.095,[.24,.222,.18,1]),('G','GlassDirt',.11,[.56,.54,.49,1])]
        rough=.055 if kind=='Glass' else .18
    elif cabin or kind=='Steering':
        layers=[('R','InteriorWear',.82 if seat else .48,[.089,.055,.031,1]),
                ('G','InteriorWear',.71 if seat else .52,[.046,.029,.019,1] if seat else [.34,.28,.22,1])]
        if name in ('Carpet','Pedal'):
            layers.append(('B','InteriorWear',.83,[.125,.089,.057,1]))
        rough=.32 if kind=='Steering' else (.52 if name=='Wood' else .68)
    else:
        layers=[('R','DirtAmount',.46 if tyre or name in ('Arch','Under','Chassis') else .94,[.081,.061,.042,1] if tyre or name in ('Arch','Under','Chassis') else [.15,.112,.076,1]),
                ('G','PaintWear',.18 if tyre or name=='Arch' else .74,[.36,.33,.28,1])]
        if paint or name in ('Alloy','Alloy_Dark','Arch','Steel','Bolt','Exhaust'):
            layers.append(('B','RustAmount',.97,[.142,.035,.009,1]))
        rough=.48 if paint else max(.35,src.node_tree.nodes.get('Principled BSDF').inputs['Roughness'].default_value)
    dest=src.copy()
    dest.name='Gorn_'+region+'_'+name
    nodes=dest.node_tree.nodes
    link=dest.node_tree.links.new
    bs=next(n for n in nodes if n.type=='BSDF_PRINCIPLED')
    ox,oy=bs.location
    def add(t,x,y):
        node=nodes.new('ShaderNode'+t)
        node.location=(ox+x,oy+y)
        return node
    def math(op,a,b,x,y):
        n=add('Math',x,y)
        n.operation=op
        n.use_clamp=True
        for i,v in enumerate([a,b]):
            if isinstance(v,(float,int)):
                n.inputs[i].default_value=v
            else:
                link(v,n.inputs[i])
        return n.outputs[0]
    ctl=add('Group',-1800,680)
    ctl.node_tree=group
    uv=add('UVMap',-1800,400)
    uv.uv_map='WearUV'
    tex=add('TexImage',-1580,420)
    tex.image=maps[region]
    link(uv.outputs[0],tex.inputs[0])
    sep=add('SeparateColor',-1270,400)
    link(tex.outputs[0],sep.inputs[0])
    base=bs.inputs['Base Color']
    prev=ctl.outputs['PaintColor'] if paint else (base.links[0].from_socket if base.is_linked else None)
    for i,(channel,control,weight,tint) in enumerate(layers):
        x=-1050+260*i
        f=math('MULTIPLY',sep.outputs['RGB'.index(channel)],ctl.outputs[control],x,750)
        factor=math('MULTIPLY',f,weight,x,550)
        mix=add('MixRGB',x,350)
        link(factor,mix.inputs[0])
        if prev is None:
            mix.inputs[1].default_value=base.default_value
        else:
            link(prev,mix.inputs[1])
        mix.inputs[2].default_value=tint
        prev=mix.outputs[0]
        if i==0:
            deposits=factor
    link(prev,base)
    extra=.16 if glass else (.36 if not cabin else .19)
    link(math('ADD',rough,math('MULTIPLY',deposits,extra,-510,980),-270,950),bs.inputs['Roughness'])
    metal=bs.inputs['Metallic'].default_value
    if metal:
        link(math('MULTIPLY',metal,math('SUBTRACT',1,deposits,-510,1190),-270,1170),bs.inputs['Metallic'])
    if paint:
        bs.inputs['Coat Weight'].default_value=.22
        bs.inputs['Coat Roughness'].default_value=.39
    return dest,dict(mask=region,layers=layers,roughness=rough,roughness_gain=extra,paint=paint)
