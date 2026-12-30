"""Animated barrel flame on crossed planes. Uses the district's existing wash texture."""
import unreal as u

folder="/Game/Gorn/Materials"
lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
path=folder+"/M_BarrelFire"
mat=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset("M_BarrelFire",folder,u.Material,u.MaterialFactoryNew())
mel.delete_all_material_expressions(mat)
mat.set_editor_property("used_with_instanced_static_meshes",True)
mat.set_editor_property("two_sided",True)
mat.set_editor_property("blend_mode",u.BlendMode.BLEND_ADDITIVE)
mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)


def node(kind,**values):
    expr=mel.create_material_expression(mat,getattr(u,"MaterialExpression"+kind))
    for k,v in values.items():
        expr.set_editor_property(k,v)
    return expr


def connect(src,dst,pin=""):
    assert mel.connect_material_expressions(src,"",dst,pin),pin


def op(kind,a,b=None):
    dst=node(kind)
    connect(a,dst,"A" if b else "")
    if b:
        connect(b,dst,"B")
    return dst


uv=node("TextureCoordinate")
pos=op("Subtract",uv,node("Constant2Vector",r=.5,g=1.))
radial=op("Length",op("Multiply",pos,node("Constant2Vector",r=2.4,g=1.05)))
heat=op("OneMinus",radial)
for speed,scale in [(.94,1.3),(1.72,2.4)]:
    shift=op("Multiply",node("Time"),node("Constant2Vector",r=.09,g=speed))
    cloud=node("TextureSample",texture=lib.load_asset(folder+"/T_Wash"))
    connect(op("Add",shift,op("Multiply",uv,node("Constant",r=scale))),cloud,"UVs")
    red=node("ComponentMask",r=True,g=False,b=False,a=False)
    connect(cloud,red)
    heat=op("Add",heat,op("Multiply",op("Subtract",red,node("Constant",r=.55)),node("Constant",r=.62)))
heat=op("Saturate",heat)
hot=op("Multiply",heat,heat)
colour=op("Add",node("Constant3Vector",constant=u.LinearColor(8,.63,.03,1)),
          op("Multiply",hot,node("Constant3Vector",constant=u.LinearColor(7,8,1,1))))
assert mel.connect_material_property(op("Multiply",hot,colour),"",u.MaterialProperty.MP_EMISSIVE_COLOR)
mel.layout_material_expressions(mat)
assert lib.save_loaded_asset(mat,False)
