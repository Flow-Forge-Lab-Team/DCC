"""Build the apartment's materials and room tone in the staged editor project."""
from array import array
from math import cos, exp, sin, sqrt, tau
from pathlib import Path
import random
import wave

import unreal as ue

graph = ue.MaterialEditingLibrary
prop = ue.MaterialProperty


def material(name):
    return ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, "/Game/Apartment", ue.Material, ue.MaterialFactoryNew())


def connect(node, target):
    if not graph.connect_material_property(node, "", target):
        raise RuntimeError(f"Missing input for {target}")


def expression(kind, x, y, **values):
    node = graph.create_material_expression(surface, kind, x, y)
    for key, value in values.items():
        node.set_editor_property(key, value)
    return node


def shader(code, inputs, output, y=0):
    pins = []
    for name in inputs:
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    node = expression(ue.MaterialExpressionCustom, -400, y, code=code, output_type=output,
                      inputs=pins)
    for name, source in inputs.items():
        if not graph.connect_material_expressions(source, "", node, name):
            raise RuntimeError(f"Missing shader input {name}")
    return node


def save():
    surface.set_editor_property("used_with_instanced_static_meshes", True)
    graph.recompile_material(surface)
    if not ue.EditorAssetLibrary.save_loaded_asset(surface):
        raise RuntimeError("Cannot save apartment material")


# World space in centimetres. Stretch grain down the length of the sill.
noise = """
struct Grain {
    float hash(float2 p) {
        float3 q = frac(p.xyx * float3(.1031, .1030, .0973));
        q += dot(q, q.yzx + 33.33);
        return frac((q.x + q.y) * q.z);
    }
    float sampleAt(float2 p) {
        float2 i = floor(p), f = frac(p);
        f = f*f*(3-2*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
    }
};
Grain g;
"""
types = ue.CustomMaterialOutputType
surface = material("M_Finish")
pos = expression(ue.MaterialExpressionWorldPosition, -800, 0)
tint = expression(ue.MaterialExpressionVectorParameter, -800, 200, parameter_name="Tint")
wood = expression(ue.MaterialExpressionScalarParameter, -800, 400, parameter_name="Wood")
connect(shader(noise + """
float2 p = float2(P.y + .83*P.x, P.z - .37*P.x);
float fleck = g.sampleAt(p*23);
if (Wood < .5) {
    float pits = smoothstep(.76,.91,g.sampleAt(p*11));
    return Tint * (.82 + .31*fleck + .12*g.sampleAt(p*3) - .58*pits);
}
p = float2(P.y, P.x + P.z);
p.y += .52*g.sampleAt(p*.27) + .13*g.sampleAt(p*.83);
float streak = g.sampleAt(p*float2(.38,13));
float ring = g.sampleAt(p*float2(.085,3.7));
float wear = smoothstep(.61,.89,g.sampleAt(p*1.4)*.6 + .4*fleck);
float stain = abs(length(P.xy-float2(-4,6))-3.72);
if (abs(P.z)<.04) Tint *= .48+.52*smoothstep(.025,.22,stain+.09*fleck);
return Tint*(.19 + ring*ring + .58*streak + .32*fleck) + wear*float3(.23,.15,.08);
""", dict(P=pos, Tint=tint, Wood=wood), types.CMOT_FLOAT3), prop.MP_BASE_COLOR)
rough = expression(ue.MaterialExpressionScalarParameter, -800, 600, parameter_name="Rough")
connect(shader(noise + """
float2 p = float2(P.y+.83*P.x,P.z-.37*P.x);
float grain = g.sampleAt(p*17) - .5;
return saturate(Rough + .19*grain + .11*(g.sampleAt(p*1.7)-.5));
""", dict(P=pos, Rough=rough), types.CMOT_FLOAT1, 300), prop.MP_ROUGHNESS)
connect(expression(ue.MaterialExpressionVectorParameter, -400, 500,
                   parameter_name="Glow"), prop.MP_EMISSIVE_COLOR)
connect(expression(ue.MaterialExpressionScalarParameter, -400, 680,
                   parameter_name="Metal"), prop.MP_METALLIC)
save()

surface = material("M_Mist")
surface.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
surface.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
surface.set_editor_property("translucency_pass", ue.MaterialTranslucencyPass.MTP_BEFORE_DOF)
pos = expression(ue.MaterialExpressionWorldPosition, -800, 0)
# Catch the sodium lamp in the uneven beads along the lower sash.
connect(shader(noise + """
float2 p = P.yz;
float bead = smoothstep(.57,.97,g.sampleAt(p*float2(1.6,2.6)));
float lamp = exp(-length((p-float2(-20,26))*float2(.047,.086)));
return float3(.20,.31,.48) + float3(2.3,1.3,.51)*bead*lamp;
""", dict(P=pos), types.CMOT_FLOAT3, -240), prop.MP_EMISSIVE_COLOR)
connect(shader(noise + """
float2 q = P.yz * float2(2.3,1.5);
float2 cell = floor(q);
float2 offset = float2(g.hash(cell),g.hash(cell+17));
float2 v = frac(q)-.25-.5*offset;
float drop = 1-smoothstep(.02,.045+.21*pow(g.hash(cell-4),3),length(v));
float track = g.sampleAt(P.yz*float2(4,.14));
float fog = saturate((12-P.z)*.11 + g.sampleAt(P.yz*.25)*.53);
float mist = .017 + .18*fog*fog + drop*(.17 + .68*offset.x) + .15*smoothstep(.7,.92,track);
return mist + .12*smoothstep(.53,.89,g.sampleAt(P.yz*float2(1.4,.075)))*exp(-abs(P.z-9)*.062);
""", dict(P=pos), types.CMOT_FLOAT1), prop.MP_OPACITY)
save()


def import_source(file):
    task = ue.AssetImportTask()
    task.filename = str(file)
    task.destination_path = "/Game/Apartment/Surfaces"
    task.automated = True
    task.save = True
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset, = task.get_objects()
    return asset


def texture(file, normal):
    asset = import_source(file)
    if normal:
        asset.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_NORMALMAP)
        asset.set_editor_property("srgb", False)
        ue.EditorAssetLibrary.save_loaded_asset(asset)
    return expression(ue.MaterialExpressionTextureObject, -850, 420 if normal else 610,
                      texture=asset, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL
                      if normal else ue.MaterialSamplerType.SAMPLERTYPE_COLOR)


# Project in centimetres, including the unwrapped undersides of the furniture.
for name, source, span, roughness in [
        ("Boards", "old_wooden_floor_02", 240, .36),
        ("Walnut", "wood_table_worn", 110, .39),
        ("Lime", "grey_plaster", 310, .84),
        ("Tweed", "poly_wool_herringbone", 54, .81),
        ("Linen", "rough_linen", 42, .79)]:
    surface = material("M_" + name)
    surface.set_editor_property("tangent_space_normal", False)
    folder = Path(__file__).parent / "Apartment"
    color = texture(next(folder.glob(source + "_diff_*.jpg")), False)
    detail = texture(next(folder.glob(source + "_nor_dx_*.jpg")), True)
    pos = expression(ue.MaterialExpressionWorldPosition, -850, 0)
    tint = expression(ue.MaterialExpressionVectorParameter, -850, 200, parameter_name="Tint",
                      default_value=ue.LinearColor(1, 1, 1, 1))
    uv = """
float3 n = normalize(Parameters.TangentToWorld[2]);
float3 a = abs(n);
float3 u = a.y > max(a.x,a.z) ? float3(1,0,0) : float3(0,1,0);
float3 v = a.z > max(a.x,a.y) ? float3(1,0,0) : float3(0,0,-1);
float2 uv = float2(dot(P,u), dot(P,v)) / %s.;
""" % span
    pattern = ""
    if name == "Lime":
        pattern = "C = lerp(C,float3(.32,.31,.29),.64);"
    if name in ("Tweed", "Linen"):
        pattern = """
float2 q = float2(P.y + P.x*.63, P.z - P.x*.74);
float nap = g.sampleAt(q*.17)*.35 + g.sampleAt(q*2.1)*.31;
C *= .67 + nap;
"""
    if name == "Tweed":
        pattern += """
float abrasion = smoothstep(.44,.8,g.sampleAt(q*.075)) * g.sampleAt(q*5);
C = C*(.76+.34*g.sampleAt(q*1.5)) + float3(.14,.097,.06)*abrasion;
"""
    if name == "Linen":
        pattern += """
q += float2(g.sampleAt(q*.06),g.sampleAt(q*.11))*1.2;
float2 grid = abs(frac(q/19.)-.5);
float warp = min(grid.x,grid.y);
C *= float3(.37,.32,.31);
C *= lerp(float3(.68,.79,.85),float3(2.6,1.2,.85),smoothstep(.29,.33,grid.x));
C *= lerp(float3(1.8,.95,.86),float3(.58,.58,.61),smoothstep(.21,.25,grid.y));
C *= .82+.37*g.sampleAt(q*7);
C += float3(.09,.064,.045)*(1-smoothstep(.009,.023,abs(warp-.13)));
"""
    connect(shader(noise + uv + """
float3 C = Texture2DSample(Albedo,AlbedoSampler,uv).rgb;
""" + pattern + "return C * Tint;", dict(P=pos, Tint=tint, Albedo=color),
                   types.CMOT_FLOAT3), prop.MP_BASE_COLOR)
    connect(shader(uv + """
float2 relief = Texture2DSample(Relief,ReliefSampler,uv).rg*2-1;
return normalize(n + (u*relief.x+v*relief.y)*.85);
""", dict(P=pos, Relief=detail), types.CMOT_FLOAT3, 240), prop.MP_NORMAL)
    connect(shader(uv + """
float3 albedo = Texture2DSample(Albedo,AlbedoSampler,uv).rgb;
return saturate(%s + .09 - .52*albedo.g);
""" % roughness, dict(P=pos, Albedo=color), types.CMOT_FLOAT1, 480), prop.MP_ROUGHNESS)
    if name in ("Linen", "Tweed"):
        connect(expression(ue.MaterialExpressionConstant, -400, 760, r=.18), prop.MP_SPECULAR)
    save()

# A local looping precipitation sweep over a fictional coastline.
surface = material("M_Forecast")
surface.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
pos = expression(ue.MaterialExpressionWorldPosition, -850, 0)
time = expression(ue.MaterialExpressionTime, -850, 180)
connect(shader(noise + """
float2 p = float2(dot(P.xy-float2(-263,-113),float2(-.707107,.707107)),P.z+6)/52;
float terrain = g.sampleAt(p*4)*.23 + g.sampleAt(p*14)*.065 + g.sampleAt(p*40)*.04;
float shore = p.x+.17+terrain-.21*sin(6*p.y);
float3 c = lerp(float3(.006,.018,.059),float3(.013,.058,.132),smoothstep(0,.005,shore));
c += .13*(1-smoothstep(.002,.009,abs(shore)));
float2 grid = abs(frac(p*6)-.5);
c += .018*(1-smoothstep(.01,.024,min(grid.x,grid.y)));
float2 q = p-float2(.018,.009)*floor(T*3)/3.;
float rain = .52*g.sampleAt(q*5)+.28*g.sampleAt(q*21)+.2*g.sampleAt(q*62);
rain -= abs(sin(q.x*3-q.y*4+sin(q.y*4)*.7))*.29;
if (rain>.31) c = float3(.014,.084,.33);
if (rain>.42) c = float3(.02,.28,.51);
if (rain>.5) c = float3(.035,.52,.31);
if (rain>.6) c = float3(.75,.64,.12);
float d = length(p-float2(.15,.07));
c += .07*(1-smoothstep(.002,.006,abs(d-.31)));
c += .19*(1-smoothstep(.005,.013,d));
if (p.y<-.41) c = p.y>-.42 ? float3(.43,.73,.92) : float3(.009,.022,.055);
return c*(.64+.13*sin(T*2.4)+.07*sin(T*5.9));
""", dict(P=pos, T=time), types.CMOT_FLOAT3), prop.MP_EMISSIVE_COLOR)
save()


# Two mono loops. The motor beats slightly against the mains frequency.
# Low-passed road noise rises and falls as an engine passes the glass.
def room_tone(name, seconds, motor):
    rate = 24000
    samples = array("h")
    rng = random.Random(217)
    air = 0
    for i in range(rate * seconds):
        t = i / rate
        air += .13 * (rng.uniform(-1, 1) - air)
        if motor:
            value = (.22*sin(tau*60*t) + .14*sin(tau*119.5*t) +
                     .09*cos(tau*180*t) + .15*air)
        else:
            x = t - 7
            phase = tau * (91*x - 6*sqrt(1+x*x))
            value = exp(-.15*x*x) * (.19*sin(phase) + .09*sin(2*phase) + .54*air)
        edge = min(1, t*10, (seconds-t)*10)
        samples.append(int(32000*value*edge))
    file = folder / (name + ".wav")
    with wave.open(str(file), "wb") as stream:
        stream.setparams((1, 2, rate, 0, "NONE", "PCM"))
        stream.writeframes(samples.tobytes())
    sound = import_source(file)
    sound.set_editor_property("looping", True)
    if not ue.EditorAssetLibrary.save_loaded_asset(sound):
        raise RuntimeError("Cannot save room tone")


room_tone("Motor", 6, True)
room_tone("Street", 19, False)
