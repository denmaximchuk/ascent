"""Layer paint over existing authored albedo without touching rig or masks."""
import unreal as u
lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
brush=lib.load_asset("/Game/Gorn/Materials/T_Paper")
assert brush
for path in lib.list_assets("/Game/Vehicles/LuxurySUV/Materials"):
    if "Glass" in path:
        continue
    mat=lib.load_asset(path)
    prop=u.MaterialProperty.MP_BASE_COLOR
    base=mel.get_material_property_input_node(mat,prop)
    if not base or base.get_editor_property("desc")=="Gorn oil":
        continue
    def node(kind,**props):
        obj=mel.create_material_expression(mat,getattr(u,"MaterialExpression"+kind))
        for k,v in props.items():
            obj.set_editor_property(k,v)
        return obj
    def link(a,b,pin,out=""):
        assert mel.connect_material_expressions(a,out,b,pin),pin
    strokes=node("TextureSample",texture=brush)
    link(node("TextureCoordinate",u_tiling=3.,v_tiling=3.),strokes,"UVs")
    gain=node("Multiply",const_b=1.6)
    link(strokes,gain,"A","RGB")
    relief=node("Add",const_b=.61)
    link(gain,relief,"A")
    pigment=node("Multiply",desc="Gorn oil")
    link(base,pigment,"A")
    link(relief,pigment,"B")
    assert mel.connect_material_property(pigment,"",prop)
    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    assert lib.save_loaded_asset(mat,False)
    u.log("PAINT SUV "+path)
