"""Pose the fitting rig or bake it into the staged game. +X is sill +Y, +Y is sill +X."""
import gzip
import json
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Vector

source = Path(__file__).resolve().parents[1] / "Art/Characters/Fit.json.gz"
vertices, faces, bones = json.loads(gzip.decompress(source.read_bytes()))
uv, sculpt = json.loads(gzip.decompress(source.with_name("Sleep.json.gz").read_bytes()))
for index, delta in sculpt.items():
    vertices[int(index)] = Vector(vertices[int(index)]) + Vector(delta)
# Broaden the upper torso and let the thermal bridge the sternum.
for index, (x, y, z) in enumerate(vertices):
    blend = max(0, min(1, (z-2.25)*1.55, (5.45-z)*1.52, (1.56-abs(x))*2.4, -y*1.25))
    vertices[index] = (x*(1+.08*blend), y+blend*(-1.53+.29*x*x-y), z)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.fps = 24
scene.frame_end = 113
scale = 1.88 / (max(p[2] for p in vertices)-min(p[2] for p in vertices))


def add(name, data, position=(0, 0, 0)):
    obj = bpy.data.objects.new(name, data)
    scene.collection.objects.link(obj)
    obj.location = position
    return obj


body = add("Fitting topology", bpy.data.meshes.new("Body"))
body.data.from_pydata([Vector(p)*scale for p in vertices], [], faces)
body.data.update()
body.data.uv_layers.new().data.foreach_set("uv", [x for pair in uv for x in pair])
body.display_type = 'WIRE'
body.hide_render = True
rig = add("Sleep", bpy.data.armatures.new("Deform"))
rig.show_in_front = True
bpy.context.view_layer.objects.active = rig
rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
edit = rig.data.edit_bones
for name, (a, b, roll, parent, weights) in bones.items():
    bone = edit.new(name)
    bone.head, bone.tail = Vector(a)*scale*10, Vector(b)*scale*10
    # The neutral mesh has shorter arms than the default skeleton. Recenter
    # the finger pivots inside the actual palms before solving the cuff IK.
    offset = Vector((.027 if name.endswith(".R") else -.027, .003, .051))*scale*10
    if name.startswith(("wrist", "finger", "metacarpal")):
        bone.translate(offset)
    elif name.startswith("lowerarm02"):
        bone.tail += offset
    bone.roll = roll
for name, (_, _, _, parent, _) in bones.items():
    if parent:
        edit[name].parent = edit[parent]
bpy.ops.object.mode_set(mode='OBJECT')
for name, (_, _, _, _, weights) in bones.items():
    group = body.vertex_groups.new(name=name)
    for i, weight in weights:
        group.add([i], weight, 'REPLACE')
body.parent = rig
body.modifiers.new("Skin", 'ARMATURE').object = rig
rig.location = (-1.255, -1.015, -.483)
pose = rig.pose.bones


def aim(name, direction):
    bpy.context.view_layer.update()
    bone = pose[name]
    transform = bone.matrix.copy()
    turn = (bone.tail-bone.head).rotation_difference(Vector(direction))
    transform = turn.to_matrix().to_4x4() @ transform
    transform.translation = bone.head
    bone.matrix = transform


aim("spine05", (-.43, 1.62, 1))
aim("spine02", (-.49, .64, 1))
aim("spine01", (-.38, .36, 1))
aim("neck01", (-.58, -.12, 1))
aim("head", (-.71, .21, 1))
for side, sign in [('R', -1), ('L', 1)]:
    for i in ('01', '02'):
        aim('upperleg'+i+'.'+side, (.86+sign*.14, -.59, .13))
        aim('lowerleg'+i+'.'+side, (.8, .09, -.87))
    aim("upperarm01."+side, (.11*sign, -.36, -1))
    aim("upperarm02."+side, (.09*sign, -.46, -1))
    hand = add("Cuff."+side, None, (-1.305+.176*sign, -1.103+.044*sign, -.180+.002*sign))
    hand.empty_display_size = .042
    ik = pose["lowerarm02."+side].constraints.new("IK")
    ik.target, ik.chain_count = hand, 4
    ik.use_stretch = False
    # The cross-palm axis keeps the thumb clear of the index finger.
    bpy.context.view_layer.update()
    wrist = pose["wrist."+side]

    def basis(forward, across):
        y = forward.normalized()
        z = across.cross(y).normalized()
        return Matrix((y.cross(z), y, z)).transposed()

    def knuckle(digit):
        return pose[f"finger{digit}-1.{side}"].head

    current = basis(knuckle(3)-wrist.head, (knuckle(5)-knuckle(2))*sign)
    reach = .87 if side == "R" else .54
    target = basis(Vector((-reach*sign, -.92, -.19)), Vector((1, 0, -.21*sign)))
    transform = (target @ current.inverted()).to_4x4() @ wrist.matrix
    transform.translation = wrist.head
    wrist.matrix = transform
    for digit in range(2, 6):
        for joint in range(1, 4):
            aim(f"finger{digit}-{joint}.{side}",
                ((-reach-.075*(digit-3))*sign, -.92, -.19*joint-.055*(digit-2)))

# Isolate rib motion from the planted wrists and tilted head.
body.shape_key_add(name="Rest")
breath = body.shape_key_add(name="Inhale")
for v in breath.data:
    x, y, z = v.co
    mask = max(0, 1-(x/.195)**2-((z-.405)/.187)**2)
    v.co.y -= .006*mask
for frame, value in [(1, 0), (47, 1), (97, .05), (113, 0)]:
    breath.value = value
    breath.keyframe_insert(data_path="value", frame=frame)
for name, p in [('Cheek bolster', (-1.589, -.686, .21)),
                ('Thumb on throw', (-1.354, -1.175, -.25)), ('Seat', (-1.225, -.89, -.536))]:
    guide = add(name, None, p)
    guide.empty_display_type, guide.empty_display_size = 'SPHERE', .025
scene.frame_set(1)
assert len(pose) == len(bones) and abs(body.data.vertices[0].co.z-vertices[0][2]*scale) < 1e-5
for frame in [1, 47, 113]:
    scene.frame_set(frame)
    print("Sleep fit", frame, [(n, tuple(round(x, 3) for x in rig.matrix_world @ pose[n].head))
                               for n in ("head", "wrist.R", "wrist.L")])
scene.frame_set(1)
output = Path(sys.argv[-1]).resolve()
if output.is_dir():
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from sleep_bake import bake
    bake(body, scene, output)
else:
    bpy.ops.wm.save_as_mainfile(filepath=str(output))
