"""Shared environment recipe. Distances are in metres, colours are linear."""
import unreal as u

GRADE = dict(auto_exposure_min_brightness=.32, auto_exposure_max_brightness=.32,
             auto_exposure_bias=0., white_temp=6500., film_slope=.86,
             film_toe=.52, film_shoulder=.26,
             color_saturation=u.Vector4(1,1,1,1.02),
             color_contrast=u.Vector4(1,1,1,1.035), color_gamma=u.Vector4(1,1,1,1.16),
             color_gain_shadows=u.Vector4(.92,1.,1.055,1),
             color_gain_highlights=u.Vector4(1.055,1.,.945,1))
FINISH = dict(bloom_intensity=.64, vignette_intensity=.32, film_grain_intensity=.16)
SODIUM = (1,.92,.78)


def dusk(spawn, finish=FINISH):
    for yaw, pitch, strength, tint, shadow in [
            (-41,-19,.87,(1,.96,.91),True),(136,-39,.32,(.83,.87,.94),False)]:
        light = spawn(u.DirectionalLight,0,0,85,yaw,pitch).get_component_by_class(u.DirectionalLightComponent)
        light.set_mobility(u.ComponentMobility.MOVABLE)
        light.set_cast_shadows(shadow)
        light.set_editor_property("forward_shading_priority",int(shadow))
        light.set_intensity(strength)
        light.set_light_color(u.LinearColor(*tint,1))
        light.set_editor_property("light_source_angle",3.)
    sky = spawn(u.SkyLight,0,0,60).get_component_by_class(u.SkyLightComponent)
    sky.set_mobility(u.ComponentMobility.MOVABLE)
    sky.set_intensity(2.8)
    fog = spawn(u.ExponentialHeightFog,0,0,4).get_component_by_class(u.ExponentialHeightFogComponent)
    fog.set_fog_density(.052)
    fog.set_fog_height_falloff(.48)
    fog.set_fog_inscattering_color(u.LinearColor(.157,.157,.18,1))
    fog.set_start_distance(550)
    fog.set_editor_property("enable_volumetric_fog",True)
    fog.set_editor_property("volumetric_fog_distance",7300.)
    fog.set_editor_property("volumetric_fog_extinction_scale",.86)
    volume = spawn(u.PostProcessVolume,0,0,0)
    volume.set_actor_label("ASCENT Painted Industrial Noir")
    volume.set_editor_property("unbound",True)
    volume.set_editor_property("tags",[u.Name("District01"),u.Name("TierGrade")])
    post = volume.get_editor_property("settings")
    for key,value in {**GRADE,**finish}.items():
        post.set_editor_property("override_"+key,True)
        post.set_editor_property(key,value)
    volume.set_editor_property("settings",post)
    ink=u.EditorAssetLibrary.load_asset("/Game/Gorn/Materials/M_TierPrint")
    assert ink
    volume.add_or_update_blendable(ink,1.)


def fixture(spawn,x,y,z,candela,radius,tint=SODIUM):
    light = spawn(u.PointLight,x,y,z).get_component_by_class(u.PointLightComponent)
    light.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_cast_shadows(False)
    light.set_editor_property("intensity_units",u.LightUnits.CANDELAS)
    light.set_intensity(candela)
    light.set_attenuation_radius(radius*100)
    light.set_light_color(u.LinearColor(*tint,1))
    light.set_editor_property("source_radius",15.)
    light.set_editor_property("max_draw_distance",9500.)
    light.set_editor_property("max_distance_fade_range",2350.)
    light.set_editor_property("volumetric_scattering_intensity",.65)
