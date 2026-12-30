"""Cookable graphic treatment of the 3D world. UI is composed afterwards."""
from pathlib import Path
import unreal as u
lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
folder="/Game/Gorn/Materials/"
name="M_TierPrint"
mat=lib.load_asset(folder+name) if lib.does_asset_exist(folder+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder[:-1],u.Material,u.MaterialFactoryNew())
mel.delete_all_material_expressions(mat)
mat.set_editor_property("material_domain",u.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property("blendable_location",u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)

def node(kind,**props):
    obj=mel.create_material_expression(mat,getattr(u,"MaterialExpression"+kind))
    for k,v in props.items():
        obj.set_editor_property(k,v)
    return obj

def connect(a,out,b,key):
    assert mel.connect_material_expressions(a,out,b,key),key

scene=node("SceneTexture",scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
screen=node("ScreenPosition")
grain=node("TextureSample",texture=lib.load_asset(folder+"T_Lime"))
scale=node("Multiply",const_b=2.3)
connect(screen,"ViewportUV",scale,"A")
connect(scale,"",grain,"UVs")
inputs=[]
params={"InkWeight":1.0,"EdgeWeight":.61,"PaperWeight":1.0}
for key in ["Plate","Pixel","Grain",*params]:
    pin=u.CustomInput()
    pin.set_editor_property("input_name",key)
    inputs.append(pin)
effect=node("Custom",inputs=inputs,code=Path(__file__).with_suffix(".usf").read_text(encoding="utf-8-sig"),output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
connect(scene,"Color",effect,"Plate")
connect(scene,"InvSize",effect,"Pixel")
connect(grain,"RGB",effect,"Grain")
for key,val in params.items():
    connect(node("ScalarParameter",parameter_name=key,default_value=val),"",effect,key)
assert mel.connect_material_property(effect,"",u.MaterialProperty.MP_EMISSIVE_COLOR)
mel.layout_material_expressions(mat)

assert lib.save_loaded_asset(mat,False)
u.log("INK ready")
