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
        source, output_pin = source if isinstance(source, tuple) else (source, "")
        if not graph.connect_material_expressions(source, output_pin, node, name):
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
float patch = smoothstep(.18,.85,g.sampleAt(P.yz*.07));
float mist = .016 + .18*fog*fog + patch*(drop*(.24 + .72*offset.x) + .066*smoothstep(.7,.92,track));
return mist + .04*patch*smoothstep(.53,.89,g.sampleAt(P.yz*float2(1.4,.075)))*exp(-abs(P.z-9)*.062);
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
    if name == "Walnut":
        pattern = """
if(abs(P.z+54.5)<.1 && abs(P.x+179)<31) {
    float ring = abs(length(P.xy-float2(-188,-64))-4.1);
    C *= 1-.58*(1-smoothstep(.04,.24,ring))*g.sampleAt(P.xy*2);
    C += .085*smoothstep(.78,.98,g.sampleAt(P.xy*float2(.49,26)));
}
"""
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
C *= lerp(float3(.68,.79,.85),float3(1.92,1.2,.85),smoothstep(.29,.33,grid.x));
C *= lerp(float3(1.39,.95,.86),float3(.58,.58,.61),smoothstep(.21,.25,grid.y));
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

# A shared deformation field keeps the coat, whisker roots and corneas together.
# Coordinates follow scripts/duchess.py. The two rotated axes match Sill().
tabby = import_source(folder / "Tabby.jpg")
for part in ("Silver", "Locks", "Guard", "Iris"):
    surface = material("M_" + part)
    surface.set_editor_property("two_sided", True)
    st, card, xy, height = [
        expression(ue.MaterialExpressionTextureCoordinate, -1100, 170*i, coordinate_index=i)
        for i in range(4)]
    pose = expression(ue.MaterialExpressionVectorParameter, -1100, 720, parameter_name="Pose")
    connect(shader("""
float3 p = float3(XY,H.x);
float w = smoothstep(11,21,H.y);
float3 offset = p-float3(0,4,19);
float ear = smoothstep(27,33,H.y)*Pose.x*(p.x>0 ? 1 : -.13);
offset.x += ear*(p.z-26)*.37;
offset.y -= ear*(p.z-26)*.4;
offset.z -= ear*1.35;
float yaw = -.13+Pose.y*.46;
float pitch = -.085+Pose.y*.245;
offset.yz = float2(dot(offset.yz,float2(cos(pitch),-sin(pitch))),
                   dot(offset.yz,float2(sin(pitch),cos(pitch))));
offset.xy = float2(dot(offset.xy,float2(cos(yaw),sin(yaw))),
                   dot(offset.xy,float2(-sin(yaw),cos(yaw))));
float3 delta = (offset+float3(0,4,19+.68*Pose.y)-p)*w;
delta += smoothstep(3,10,H.y)*(1-w)*Pose.z*float3(p.x*.023,.11,.2);
float plume = (1-smoothstep(-24,-11,p.x))*(1-smoothstep(-10,-4,p.y));
delta.z += plume*(.54*Pose.y+.12*Pose.z);
return float3(dot(delta.xy,float2(.766044,-.642788)),dot(delta.xy,float2(.642788,.766044)),delta.z);
""", dict(Pose=pose, XY=xy, H=height), types.CMOT_FLOAT3, -440), prop.MP_WORLD_POSITION_OFFSET)
    if part in ("Silver", "Locks"):
        coat_map = expression(ue.MaterialExpressionTextureObject, -860, 980, texture=tabby)
        connect(shader(noise + """
float3 C = Texture2DSample(Tabby,TabbySampler,UV).rgb;
float v = dot(C,float3(.32,.57,.11));
float m = smoothstep(14,20,H.y)*smoothstep(5,9,XY.y);
float bands = sin(H.y*1.82+XY.y*.51+g.sampleAt(XY*.5)*3.1);
float stripe = smoothstep(.38,.97,bands)*(1-m)*.43;
float frost = smoothstep(3,11,H.y)*(1-smoothstep(17,22,H.y))*smoothstep(-4,5,XY.y);
float variation = g.hash(floor(UV*8192));
v = pow(max(v,.002),1.17)*1.65*(1-stripe) + .035*frost;
float insideEar = smoothstep(27,30,H.y)*(1-smoothstep(31,34,H.y))*smoothstep(3.1,5,XY.y);
v *= 1-.65*insideEar;
v *= 1-.42*smoothstep(11,12.5,XY.y);
v *= .66 + variation*.33 + Card.y*.59;
float3 silver = float3(.96,.98,1)*v;
float socks = smoothstep(3.5,6,XY.y)*(1-smoothstep(3.3,5,H.y));
float toe = (abs(XY.x-.92)-4.50+.18*sin(H.y*1.8+XY.x)+.23*variation)/1.57;
float split = exp(-pow(6*abs(frac(toe+.5)-.5),2))*(1-smoothstep(1.1,1.55,abs(toe)));
silver = lerp(silver,(silver*.72+.21)*(.76+.46*variation)*(1-.39*split),socks);
float chin = smoothstep(9,11,XY.y)*(1-smoothstep(19,21,H.y))*smoothstep(14,17,H.y);
silver += chin*.08;
float cup = insideEar*(1-smoothstep(.4,1.42,abs(abs(XY.x)-(4.25+.36*(H.y-27)))));
silver = lerp(silver,float3(.185,.084,.067)*(.67+.74*variation),cup*.79);
float nose = (1-smoothstep(.51,.92,abs(XY.x)))*smoothstep(12.68,13,XY.y)*smoothstep(21,21.6,H.y)*(1-smoothstep(22.3,23,H.y));
return lerp(silver,C*float3(1,.68,.62),nose*.83);
""", dict(Tabby=coat_map, UV=st, XY=xy, H=height, Card=card),
                       types.CMOT_FLOAT3), prop.MP_BASE_COLOR)
        if part == "Locks":
            surface.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
            connect(shader(noise + """
float x = Card.x + .035*sin(6*Card.y+UV.y*800);
float fibre = g.hash(float2(floor(20*x),floor(UV.x*8192)));
return fibre - .19*Card.y + .22 - .31*abs(2*x-1);
""", dict(Card=card, UV=st), types.CMOT_FLOAT1, 330), prop.MP_OPACITY_MASK)
    elif part == "Guard":
        connect(shader("return lerp(.23,.79,C.y)*float3(1,.96,.89);", dict(C=card),
                       types.CMOT_FLOAT3), prop.MP_BASE_COLOR)
    else:
        coat_map = expression(ue.MaterialExpressionTextureObject, -860, 1080, texture=tabby)
        look = expression(ue.MaterialExpressionVectorParameter, -1100, 900, parameter_name="Expression")
        eye = """
float2 p = float2(UV.x,UV.y+.22*UV.x*sign(XY.x));
float lid = pow(saturate(1-UV.x*UV.x*1.17),.69)*.74;
float edge = abs(UV.y+.09*(1-Look.x)+.055*cos(UV.x*3))-lid*Look.x;
edge = max(edge,abs(UV.x)-.91);
p -= float2(.12*Look.y,.14*Look.y);
float r = length(p);
"""
        connect(shader(noise + eye + """
float striae = g.sampleAt(float2(atan2(p.y,p.x)*77,r*3));
float3 iris = lerp(float3(.044,.111,.069),float3(.26,.32,.113),striae);
iris *= (.45+.72*smoothstep(.14,.6,-edge))*(1-smoothstep(.69,.93,r));
float pupil = length(p*float2(1.36-.21*Look.z,.85));
float3 c = lerp(float3(.001,.002,.003),iris,smoothstep(.49,.52,pupil));
float lidHair = g.sampleAt(float2(UV.x*74+10*UV.y,UV.y*17));
float value = dot(Texture2DSampleLevel(Tabby,TabbySampler,Card,1).rgb,float3(.32,.57,.11));
float3 fur = float3(.96,.98,1)*pow(max(.003,value),1.17)*(.72+.73*lidHair);
fur *= .6+.67*smoothstep(.08,.42,edge);
c *= .76+.24*smoothstep(.0,.34,-edge);
c += float3(.37,.48,.69)*(1-smoothstep(.021,.081,length(p-float2(-.24,.19))));
c += float3(.069,.059,.041)*(1-smoothstep(.026,.071,length(p-float2(.32,.16))));
return lerp(c,fur*smoothstep(.03,.16,edge),smoothstep(-.06,.005,edge));
""", dict(UV=st, XY=xy, Card=card, Look=look, Tabby=coat_map), types.CMOT_FLOAT3), prop.MP_BASE_COLOR)
        connect(shader(eye + "return lerp(.13,.78,smoothstep(-.06,.01,edge));",
                       dict(UV=st, XY=xy, Look=look), types.CMOT_FLOAT1, 320), prop.MP_ROUGHNESS)
        surface.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
        connect(shader("return 1-smoothstep(.81,1.02,length(UV)) + .21*sin(UV.x*128+UV.y*11);", dict(UV=st),
                       types.CMOT_FLOAT1, 580), prop.MP_OPACITY_MASK)
    if part == "Guard":
        connect(shader("return float3(.075,.082,.092)*(1-.5*C.y);", dict(C=card),
                       types.CMOT_FLOAT3, 200), prop.MP_EMISSIVE_COLOR)
    if part != "Iris":
        connect(expression(ue.MaterialExpressionConstant, -400, 580, r=.74), prop.MP_ROUGHNESS)
        connect(expression(ue.MaterialExpressionConstant, -400, 750, r=.21), prop.MP_SPECULAR)
    save()

# The posed mesh carries skin UVs, individual follicle variation or a signed
# rib displacement in centimetres. The hands and blanket have no moving shader.
for part in ("Skin", "Thermal", "Hair"):
    surface = material("M_" + part)
    surface.set_editor_property("two_sided", True)
    st, detail, xy, height = [
        expression(ue.MaterialExpressionTextureCoordinate, -1050, 175*i, coordinate_index=i)
        for i in range(4)]
    if part == "Skin":
        color = texture(folder/"Complexion.jpg", False)
        connect(shader(noise + """
float3 c = Texture2DSample(Albedo,AlbedoSampler,UV).rgb;
float grain = g.sampleAt(UV*1950);
if (Q.x > 90) {
    float nail = saturate(Q.x-100);
    float3 palm = c*float3(.59,.433,.354)*(.78+.39*grain);
    palm *= 1-.25*Q.y*(.73+.52*sin(UV.y*7200+grain));
    palm *= 1-.42*smoothstep(.12,.49,nail);
    return lerp(palm,float3(.34,.174,.11)*(.68+.41*grain),smoothstep(.45,.75,nail));
}
float under = length((float2(abs(Q.x),Q.y)-float2(3.55,81.8))*float2(.43,.82));
float fatigue = 1-smoothstep(.42,1.55,under);
float arc = abs(Q.y-85.1+.13*pow(abs(abs(Q.x)-3.5),2));
float brow = (1-smoothstep(.18,1,arc)) * smoothstep(.6,1.65,abs(Q.x)) * (1-smoothstep(5.3,6.4,abs(Q.x)));
float beardEdge = 77.15+.11*Q.x*Q.x;
float shadow = smoothstep(68.5,71,Q.y)*(1-smoothstep(beardEdge-1.25,beardEdge+.85,Q.y))*(1-smoothstep(79,82,Q.y));
shadow *= smoothstep(.8,1.5,abs(Q.y-75)+.63*max(0,abs(Q.x)-2.4));
float whisker = g.hash(floor(UV*2960));
float sideburn = smoothstep(6.2,8.2,abs(Q.x))*smoothstep(75,83,Q.y);
float lid = (1-smoothstep(.0,.25,abs(Q.y-82.52-.09*(abs(Q.x)-3))))*(1-smoothstep(.75,1.85,abs(abs(Q.x)-3.41)));
float3 skin = c*float3(.54,.395,.328)*(.84+.25*grain);
skin *= lerp(1,float3(.59,.46,.56),fatigue);
skin *= (1-.76*brow)*(1-.6*lid)*(1-.69*sideburn);
return skin*(1-shadow*(.45+.42*whisker));
""", dict(UV=st, Albedo=color, Q=detail), types.CMOT_FLOAT3), prop.MP_BASE_COLOR)
        connect(shader(noise + "return .44+.23*g.sampleAt(UV*916);", dict(UV=st),
                       types.CMOT_FLOAT1, 360), prop.MP_ROUGHNESS)
    elif part == "Thermal":
        rise = expression(ue.MaterialExpressionScalarParameter, -1050, 710, parameter_name="Inhale")
        connect(shader("return float3(D,H.y)*Inhale;", dict(D=detail, H=height, Inhale=rise),
                       types.CMOT_FLOAT3, -250), prop.MP_WORLD_POSITION_OFFSET)
        connect(shader(noise + """
float2 weave = UV*float2(2.5,2.28);
float2 stitch = cos(weave*6.283);
float waffle = (.72+.28*stitch.x)*(.84+.16*stitch.y);
float knit = lerp(waffle,.61,saturate(length(fwidth(weave))));
float dye = .77+.32*g.sampleAt(UV*.73)+.16*g.sampleAt(UV*8);
float3 linen = float3(.40,.306,.215);
float band = (1-smoothstep(1.35,1.48,abs(UV.x)))*smoothstep(40,40.16,UV.y);
float button = length(float2(UV.x,frac((UV.y-40)/5)-.5)*float2(1,5));
knit *= 1-band*(.21+.38*smoothstep(1.06,1.28,abs(UV.x)));
knit *= 1-band*(1-smoothstep(.50,.62,button))*(.49+.48*smoothstep(.31,.52,button));
return dye*knit*lerp(float3(.047,.051,.065),linen,smoothstep(-39,-33,H.x));
""", dict(UV=st, H=height), types.CMOT_FLOAT3), prop.MP_BASE_COLOR)
        connect(expression(ue.MaterialExpressionConstant, -400, 330, r=.86), prop.MP_ROUGHNESS)
    else:
        connect(shader("""
return float3(.055,.032,.019)*(.35+1.2*D.x)*(.4+.8*UV.y);
""", dict(UV=st, D=detail), types.CMOT_FLOAT3), prop.MP_BASE_COLOR)
        connect(expression(ue.MaterialExpressionConstant, -400, 330, r=.52), prop.MP_ROUGHNESS)
    connect(expression(ue.MaterialExpressionConstant, -400, 560, r=.28), prop.MP_SPECULAR)
    save()


def snow_cue(name, landing):
    rng = random.Random(523)
    samples = array('h')
    noise = 0.
    for i in range(24000 if landing else 6000):
        t = i/24000
        noise += .36*(rng.uniform(-1, 1)-noise)
        v = (.62*noise+.22*sin(tau*85*t))*exp(-19*t)
        if landing:
            for delay, hz in ((0, 659), (.13, 988)):
                if t > delay:
                    v += .19*sin(tau*hz*(t-delay))*exp(-5*(t-delay))
        samples.append(int(22000*v*min(1, t*180)))
    path = folder / (name + ".wav")
    with wave.open(str(path), "wb") as stream:
        stream.setparams((1, 2, 24000, 0, "NONE", "PCM"))
        stream.writeframes(samples.tobytes())
    if not ue.EditorAssetLibrary.save_loaded_asset(import_source(path)):
        raise RuntimeError("Cannot save snow cue")


snow_cue("SnowStep", False)
snow_cue("SnowLand", True)


def chapter_cue(name, seconds, voice, loop=False, retain=False):
    rng = random.Random(218)
    samples = array("h")
    wind = 0.
    for i in range(int(seconds * 24000)):
        t = i / 24000
        wind += .12 * (rng.uniform(-1, 1) - wind)
        v = voice(t, wind) * min(1, t * 125, (seconds - t) * 12)
        samples.append(int(30000 * max(-1, min(1, v))))
    path = folder / (name + ".wav")
    with wave.open(str(path), "wb") as stream:
        stream.setparams((1, 2, 24000, 0, "NONE", "PCM"))
        stream.writeframes(samples.tobytes())
    sound = import_source(path)
    if retain:
        # Load the opening transient with the room, before the first contact.
        sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.RETAIN_ON_LOAD)
    if loop:
        sound.set_editor_property("looping", True)
    if not ue.EditorAssetLibrary.save_loaded_asset(sound):
        raise RuntimeError("Cannot save " + name)


def call(t, wind):
    phase = tau*(460*t + 88*t*t + 22*sin(t*4))
    return (.28*sin(phase) + .14*sin(2*phase) + .06*wind)*sin(t*3.7)**2


chapter_cue("CatCall", .85, call)
chapter_cue("Slide", .42, lambda t, w: w*exp(-6*t)+.2*sin(900*t)*exp(-16*t))
chapter_cue("TapLow", .6, lambda t, w: (.42*sin(tau*314*t)+w)*exp(-9*t))
chapter_cue("TapHigh", .6, lambda t, w: (.42*sin(tau*628*t)+w)*exp(-9*t))
chapter_cue("Miss", .5, lambda t, w: .25*sin(tau*(270-110*t)*t)*exp(-5*t))
chapter_cue("Answer", 2., lambda t, w: sum(.18*sin(tau*hz*t)*exp(-2*t) for hz in (330,494,659)))
import_source(folder / "CityFall.wav")

# A piston stroke and its exhaust, a distant water return, and metal transients.
def pump(t, wind):
    beat = t % 1.5
    thud = sin(tau * (69*beat + .8*sin(beat*17))) * exp(-beat * 5)
    return (.17*sin(tau*48*t) + .11*sin(tau*73*t) + .34*thud +
            wind * (.49 + .58*sin(tau*t/3)**6))

chapter_cue("Piston", 6, pump, loop=True)
chapter_cue("Rush", .29, lambda t,w: w * 2.7 * sin(t*10)**2)
chapter_cue("Clank", .55, lambda t,w: (w + .36*sin(tau*122*t))*exp(-19*t) +
            .13*(sin(tau*791*t)+sin(tau*1181*t))*exp(-10*t))
chapter_cue("Bruise", .57, lambda t,w: (.59*sin(tau*(121-92*t)*t)+2*w)*exp(-9*t))
chapter_cue("Chitter", .75, lambda t,w: (.18*sin(tau*(138+159*t)*t)+w)*sin(23*t)**2)
chapter_cue("Bloom", 1.1, lambda t,w: (.25*sin(tau*(350+200*t)*t)+.1*w)*sin(2.85*t)**2)


# Baked one-shots. Keep each transient ready for the contact tick.
for name in ("Undertow", "PowerSword", "PowerMace", "PowerGreatsword", "PressImpact", "SealStrike", "Hoist"):
    sound = import_source(folder / (name + ".wav"))
    sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.RETAIN_ON_LOAD)
    if not ue.EditorAssetLibrary.save_loaded_asset(sound):
        raise RuntimeError("Cannot save " + name)

# Offline character dialogue, imported alongside the rest of the chapter.
for clip in sorted((Path(__file__).parent / "Voices").glob("VC*.wav")):
    import_source(clip)

# Spillway contacts. Keep the first transient distinct even on small speakers.
chapter_cue("Silver", .34, lambda t,w: .9*w*exp(-24*t) + .29*sin(tau*(1175-139*t)*t)*exp(-17*t)
            + .11*(sin(tau*2349*t)+sin(tau*3520*t))*exp(-14*t))
chapter_cue("Knock", .27, lambda t,w: (1.5*w + .56*sin(tau*(197-435*t)*t)
            + .21*sin(tau*493*t))*exp(-23*t))
chapter_cue("Bronze", .65, lambda t,w: w*(1.01+.63*sin(t*13)**2)*exp(-6*t)
            + .23*sin(tau*(156-145*t)*t)*exp(-11*t)
            + .23*sin(tau*(587-24*t)*t)*exp(-6*t)*min(1,t*36))
chapter_cue("Hammer", .89, lambda t,w: (1.55*w + .37*sin(tau*(107-126*t)*t))*exp(-15*t)
            + sum(.13*sin(tau*146.83*m*t) for m in (.5,1,1.502,2.009,4.02))*exp(-5*t))


def puffball():
    # The skin pops, pressure escapes, then loose seeds patter on the floor.
    rng = random.Random(394)
    seeds = [(.13 + rng.random()**1.45*.40, rng.uniform(338, 1210)) for _ in range(24)]
    low = 0.

    def puff(t, wind):
        nonlocal low
        low += .095*(wind-low)
        pop = .44*sin(tau*(76*t + 2.5*(1-exp(-69*t))))*exp(-20*t)
        air = (low*1.3 + wind*.58)*min(1, t*13)*exp(-6.2*t)
        grit = sum((.066*sin(tau*f*(t-d)) + .145*wind)*exp(-210*(t-d))
                   for d, f in seeds if d <= t < d+.03)
        return pop + air + grit

    chapter_cue("Spores", .65, puff, retain=True)


puffball()


# Duchess lands on a soft pad, with two quick claw tips catching on hide.
def paw(name, duration, weight, spacing, scrape, seed):
    noise = random.Random(seed)

    def impact(t, wind):
        u = t / weight
        pad = .5*sin(tau*(113*u + .92*(1-exp(-170*u)))) * exp(-38*u)
        knock = (.21*sin(tau*346*u) + .12*sin(tau*742*u)) * exp(-82*u)
        grit = noise.uniform(-1, 1)
        body = wind*(1.08 + .48*sin(543*u))*exp(-27*u)
        brush = scrape*(.21*grit + .52*wind)*exp(-((t-spacing)*44)**2)
        tips = sum((.15*sin(tau*hz*u) + .245*grit)*exp(-283*(t-d))
                   for d, hz in ((.005, 1258), (spacing, 1982)) if t >= d)
        return pad + knock + body + brush + tips

    chapter_cue(name, duration, impact, retain=True)


paw("PawTap", .14, .95, .013, .38, 614)
paw("PawSwipe", .16, .78, .041, .92, 1978)
paw("PawAccent", .19, 1.42, .026, .77, 913)


def slot(name, y):
    return expression(ue.MaterialExpressionTextureObjectParameter, -900, y, parameter_name=name,
                      texture=blank, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR)


def setting(name, y, value):
    return expression(ue.MaterialExpressionVectorParameter, -900, y, parameter_name=name,
                      default_value=ue.LinearColor(*value)), "RGBA"


def attach(node, name):
    if not graph.connect_material_expressions(node, "", output, name):
        raise RuntimeError(f"Missing stage input {name}")


blank = ue.load_asset("/Engine/EngineResources/WhiteSquareTexture")
surface = material("M_Stage")
surface.set_editor_property("tangent_space_normal", False)
surface.set_editor_property("pixel_depth_offset_mode", ue.PixelDepthOffsetMode.PDOM_LEGACY)
surface.set_editor_property("two_sided", True)
surface.set_editor_property("use_material_attributes", True)
output = expression(ue.MaterialExpressionMakeMaterialAttributes, 0, 0)
connect(output, prop.MP_MATERIAL_ATTRIBUTES)
stage = dict(
    UV=expression(ue.MaterialExpressionTextureCoordinate, -900, -200),
    Paint=slot("Paint", 0), Shape=slot("Shape", 200), Body=slot("Body", 400),
    Surface=slot("Surface", 600), Depth=slot("Depth", 800),
    Frame=setting("Frame", 1000, (0, 0, 1, 1)), Pixels=setting("Pixels", 1150, (1672, 941, 1.02, .7)))
look = """
float2 view = (UV-.5)*Pixels.z+.5;
float2 art = (view-Frame.xy)/Frame.zw;
float inside = all(art>0) && all(art<1);
int3 texel = int3(clamp(view*Pixels.xy,0,Pixels.xy-1),0);
float4 shape = Shape.Load(texel);
float figure = shape.z>.2;
float relief = Texture2DSampleLevel(Depth,DepthSampler,art,0).r-.5;
if (figure) relief = min(relief,shape.z-1);
"""
share = """
light = light<=.04045 ? light/12.92 : pow(max(0,light+.055)/1.055,2.4);
float glow = smoothstep(.42,.95,max(light.r,max(light.g,light.b)));
float3 albedo = min(light*(figure ? 3.52 : 1.6),.82)*(1-glow);
"""
picture = look + "float3 light = Paint.Load(texel).rgb*inside;" + share
attach(shader(picture + "return albedo;", stage, types.CMOT_FLOAT3), "BaseColor")
attach(shader(picture + "return light;", stage, types.CMOT_FLOAT3, 200), "EmissiveColor")
attach(shader(look + """
float2 n = Texture2DSampleLevel(Surface,SurfaceSampler,art,0).rg*2-1;
if (figure) n = Body.Load(texel).rg*2-1;
n *= inside;
float toward = sqrt(saturate(1-dot(n,n)));
float2 tilt;
sincos(Pixels.w,tilt.x,tilt.y);
return normalize(float3(tilt.x*n.y-tilt.y*toward,n.x,tilt.y*n.y+tilt.x*toward));
""", stage, types.CMOT_FLOAT3, 400), "Normal")
attach(shader(look + """
float rough = Texture2DSampleLevel(Surface,SurfaceSampler,art,0).b;
return lerp(1,figure ? .74 : rough,inside);
""", stage, types.CMOT_FLOAT1, 600), "Roughness")
attach(shader(picture + """
float body = smoothstep(.001,.04,dot(light,float3(.3,.6,.1)));
return (figure ? .22 : .5)*body*inside;
""", stage, types.CMOT_FLOAT1, 800), "Specular")
attach(shader(look + "return max(0,1200+relief*2400);", stage, types.CMOT_FLOAT1, 1000),
        "PixelDepthOffset")
save()

surface = material("M_Cutout")
surface.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
surface.set_editor_property("use_translucency_vertex_fog", False)
surface.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
cutout = dict(
    UV=expression(ue.MaterialExpressionTextureCoordinate, -900, -200), Sheet=slot("Sheet", 0),
    Cell=setting("Cell", 200, (0, 0, 1, 1)), Rise=setting("Rise", 350, (0, 1, 0, 0)),
    Step=setting("Step", 500, (.001, .001, 0, 0)),
    Pass=expression(ue.MaterialExpressionScalarParameter, -900, 650, parameter_name="Pass"))
connect(shader("""
if (Pass<.5) {
    float height = Rise.x-Rise.y*(UV.y-Cell.y)/Cell.w;
    float relief = height>0 ? -height*Rise.w : height/2400.;
    return float3(0,0,1+Rise.z+relief-.001);
}
float2 low = min(Cell.xy,Cell.xy+Cell.zw), high = max(Cell.xy,Cell.xy+Cell.zw);
float2 lean = 0;
for (int ring=0; ring<3; ++ring)
    for (int i=0; i<12; ++i) {
        float2 way;
        sincos(i*.523599+ring*.26,way.y,way.x);
        float2 at = UV+way*Step.xy*(3+ring*ring*5+ring*4);
        float solid = all(at>low) && all(at<high) ? Texture2DSampleLevel(Sheet,SheetSampler,at,0).a : 0;
        lean += way*(1-solid)*(ring==0 ? .45 : .8);
    }
float2 n = lean/6*float2(1,-1);
n /= max(1,length(n)/.93);
return float3(.5+.5*n,1);
""", cutout, types.CMOT_FLOAT3), prop.MP_EMISSIVE_COLOR)
connect(shader("return step(.45,Texture2DSampleLevel(Sheet,SheetSampler,UV,0).a);", cutout,
               types.CMOT_FLOAT1, 400), prop.MP_OPACITY)
save()

surface = material("M_Film")
surface.set_editor_property("material_domain", ue.MaterialDomain.MD_POST_PROCESS)
surface.set_editor_property("blendable_location", ue.BlendableLocation.BL_REPLACING_TONEMAPPER)
scene, bloom = [expression(ue.MaterialExpressionSceneTexture, -900, 200*i, scene_texture_id=source)
                for i, source in enumerate((ue.SceneTextureId.PPI_POST_PROCESS_INPUT0,
                                            ue.SceneTextureId.PPI_POST_PROCESS_INPUT2))]
film = dict(Scene=(scene, "Color"), Bloom=(bloom, "Color"), Paint=slot("Paint", 400), Shape=slot("Shape", 600))
connect(shader("""
int2 size = int2(GetSceneTextureViewSize(14).xy), pixel = min(int2(GetViewportUV(Parameters)*size),size-1);
float here = Shape.Load(int3(pixel,0)).z;
float3 gained = 0, taken = 0, base = 0, tint = 0;
for (int y=-2; y<=2; ++y)
    for (int x=-2; x<=2; ++x) {
        if ((x+y)&1) continue;
        int2 at = clamp(pixel+int2(x,y),0,size-1);
        float mark = Shape.Load(int3(at,0)).z;
        if (abs(mark-here)>.02) continue;
        bool figure = mark>.2;
        float3 light = Paint.Load(int3(at,0)).rgb;
""" + share + """
        gained += SceneTextureLookup(ViewportUVToSceneTextureUV((at+.5)/size,14),14,false).rgb-light;
        taken += albedo;
        if (!x && !y) { base = light; tint = albedo; }
    }
float3 added = tint*max(0,gained)/max(taken,1e-4)+Bloom.rgb, room = max(1e-3,1-base);
float3 c = base+room*(1-exp(-added/room));
return c<=.0031308 ? c*12.92 : 1.055*pow(c,1/2.4)-.055;
""", film, types.CMOT_FLOAT3), prop.MP_EMISSIVE_COLOR)
save()
