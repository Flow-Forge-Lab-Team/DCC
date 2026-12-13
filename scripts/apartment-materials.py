"""Build the insert's materials in the disposable editor project before cooking."""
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
save()

surface = material("M_Mist")
surface.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
surface.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
surface.set_editor_property("translucency_pass", ue.MaterialTranslucencyPass.MTP_BEFORE_DOF)
pos = expression(ue.MaterialExpressionWorldPosition, -800, 0)
connect(expression(ue.MaterialExpressionConstant3Vector, -400, -200,
                   constant=ue.LinearColor(.22, .32, .46, 1)), prop.MP_EMISSIVE_COLOR)
connect(shader(noise + """
float2 q = P.yz * float2(2.3,1.5);
float2 cell = floor(q);
float2 offset = float2(g.hash(cell),g.hash(cell+17));
float2 v = frac(q)-.25-.5*offset;
float drop = 1-smoothstep(.02,.045+.21*pow(g.hash(cell-4),3),length(v));
float track = g.sampleAt(P.yz*float2(4,.14));
float fog = saturate((12-P.z)*.11 + g.sampleAt(P.yz*.25)*.53);
return .016 + .16*fog*fog + drop*(.17 + .68*offset.x) + .13*smoothstep(.7,.92,track);
""", dict(P=pos), types.CMOT_FLOAT1), prop.MP_OPACITY)
save()
