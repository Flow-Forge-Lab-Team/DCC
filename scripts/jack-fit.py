"""Open an editable, non-rendering sleep fit in Blender. +X is sill +Y, +Y is sill +X."""
import gzip
import json
from pathlib import Path
import sys

import bpy
from mathutils import Vector

source = Path(__file__).resolve().parents[1] / "Art/Characters/Fit.json.gz"
vertices, faces, bones = json.loads(gzip.decompress(source.read_bytes()))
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
rig.location = (-1.30, -.88, -.455)
pose = rig.pose.bones


def aim(name, direction):
    bpy.context.view_layer.update()
    bone = pose[name]
    transform = bone.matrix.copy()
    turn = (bone.tail-bone.head).rotation_difference(Vector(direction))
    transform = turn.to_matrix().to_4x4() @ transform
    transform.translation = bone.head
    bone.matrix = transform


aim("spine05", (-.24, .72, 1))
aim("spine02", (-.34, .43, 1))
aim("spine01", (-.27, .18, 1))
aim("neck01", (-.48, .04, 1))
aim("head", (-.67, -.19, 1))
for side, sign in [('R', -1), ('L', 1)]:
    for i in ('01', '02'):
        aim('upperleg'+i+'.'+side, (.66+sign*.16, -.85, .09))
        aim('lowerleg'+i+'.'+side, (.65, -.09, -.87))
    aim("upperarm01."+side, (.11*sign, -.36, -1))
    aim("upperarm02."+side, (.09*sign, -.46, -1))
    hand = add("Cuff."+side, None, (-1.29+.16*sign, -1.08, -.235))
    hand.empty_display_size = .042
    ik = pose["lowerarm02."+side].constraints.new("IK")
    ik.target, ik.chain_count = hand, 4
    ik.use_stretch = False
    aim("wrist."+side, (-.28*sign, -.78, -.49))
    for digit in range(2, 6):
        for joint in range(1, 4):
            aim(f"finger{digit}-{joint}.{side}", (-.3*sign, -.7, -.22*joint))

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
for name, p in [('Cheek bolster', (-1.601, -.694, .31)),
                ('Thumb on throw', (-1.394, -1.174, -.289)), ('Seat', (-1.225, -.89, -.536))]:
    guide = add(name, None, p)
    guide.empty_display_type, guide.empty_display_size = 'SPHERE', .025
scene.frame_set(1)
assert len(pose) == len(bones) and abs(body.data.vertices[0].co.z-vertices[0][2]*scale) < 1e-5
for frame in [1, 47, 113]:
    scene.frame_set(frame)
    print("Sleep fit", frame, [(n, tuple(round(x, 3) for x in rig.matrix_world @ pose[n].head))
                               for n in ("head", "wrist.R", "wrist.L")])
scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(Path(sys.argv[-1]).resolve()))
