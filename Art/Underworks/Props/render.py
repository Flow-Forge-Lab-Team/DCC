"""Render the Underworks props from props.py. CPU Cycles with a fixed seed.

    Blender -b --factory-startup -P render.py -- <out-dir> [views|lineup|input]

views   front, side, rear, top and 50-degree game views of each prop, lit and clay
lineup  the three props at the Sump's 50-degree camera, for inspection (4x) and
        at the intended 1080p screen footprint (1.3225 px per cm)
input   one 1024 px RGBA view at 25 degrees elevation and yaw, the image-to-mesh input
"""
import bpy, sys
from math import radians, sin, cos
from mathutils import Vector
from pathlib import Path

sys.dont_write_bytecode = True  # leave the recipe folder untouched
sys.path.insert(0, str(Path(__file__).resolve().parent))
from props import make, BUILDERS

# The Sump draws 1.152 floor units per cm (pose atlas 1.28 px/cm x PlayerScale .9) and
# scales the floor by min(W/1672, H/941) = 1.148 on a 1920 x 1080 screen at zoom 1.
SCREEN_PX_PER_M = 115.2 * 1.148
PLACES = {'barrel': (-.95, .05, 0), 'crate': (.15, .1, radians(-18)), 'lantern': (1.1, -.05, 0)}


def scene_base(samples, transparent):
    s = bpy.context.scene
    s.render.engine = 'CYCLES'
    s.cycles.device = 'CPU'
    s.cycles.samples = samples
    s.cycles.seed = 0
    s.cycles.use_denoising = True
    s.cycles.denoiser = 'OPENIMAGEDENOISE'
    s.view_settings.view_transform = 'AgX'
    s.view_settings.look = 'AgX - Medium High Contrast'
    s.render.film_transparent = transparent
    s.render.use_stamp = False
    for k in dir(s.render):  # keep dates, timings and file names out of the PNGs
        if k.startswith('use_stamp_'):
            setattr(s.render, k, False)
    s.render.image_settings.file_format = 'PNG'
    s.render.image_settings.color_mode = 'RGBA'
    s.render.resolution_percentage = 100
    return s


def look(o, center, az, el, d):
    a, e = radians(az), radians(el)
    v = Vector((sin(a) * cos(e), -cos(a) * cos(e), sin(e)))
    o.location = center + d * v
    o.rotation_euler = (-v).to_track_quat('-Z', 'Y').to_euler()


def area(energy, size, color):
    bpy.ops.object.light_add(type='AREA')
    lamp = bpy.context.object
    lamp.data.energy, lamp.data.size, lamp.data.color = energy, size, color
    return lamp


def camera(scale):
    bpy.ops.object.camera_add()
    cam = bpy.context.object
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = scale
    cam.data.clip_end = 40
    bpy.context.scene.camera = cam
    return cam


def shoot(path, w, h):
    s = bpy.context.scene
    s.render.resolution_x, s.render.resolution_y = w, h
    s.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def views(out):
    for name in BUILDERS:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        s = scene_base(32, True)
        s.world = bpy.data.worlds.new('Studio')
        s.world.color = (.72, .81, .94)
        ob = make(name)
        lo = Vector([min((ob.matrix_world @ Vector(c))[i] for c in ob.bound_box) for i in range(3)])
        hi = Vector([max((ob.matrix_world @ Vector(c))[i] for c in ob.bound_box) for i in range(3)])
        center, size = (lo + hi) / 2, max(hi - lo)
        cam = camera(size * 1.45)
        key, fill = area(260 * size, 3 * size, (1, .81, .57)), area(200 * size, 2.5 * size, (.74, .89, 1))
        shots = [('game', 0, 50), ('game25', 25, 50), ('front', 0, 0), ('side', 90, 0), ('rear', 180, 15), ('top', 0, 90)]
        for clay in (False, True):
            if clay:
                m = bpy.data.materials.new('Clay')
                m.diffuse_color = (.46, .44, .38, 1)
                ob.data.materials.clear()
                ob.data.materials.append(m)
            for view, az, el in shots:
                look(cam, center, az, el, 6)
                look(key, center, az - 42, 56, 4 * size)
                look(fill, center, az + 140, 30, 3.5 * size)
                shoot(out / f'{name}-{view}{"-clay" if clay else ""}.png', 640, 640)


def inputs(out):
    for name in BUILDERS:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        s = scene_base(32, True)
        s.world = bpy.data.worlds.new('Studio')
        s.world.color = (.72, .81, .94)
        ob = make(name)
        lo = Vector([min(Vector(c)[i] for c in ob.bound_box) for i in range(3)])
        hi = Vector([max(Vector(c)[i] for c in ob.bound_box) for i in range(3)])
        center, size = (lo + hi) / 2, max(hi - lo)
        cam = camera(size * 1.45)
        key, fill = area(260 * size, 3 * size, (1, .81, .57)), area(200 * size, 2.5 * size, (.74, .89, 1))
        look(cam, center, 25, 25, 6)
        look(key, center, 25 - 42, 56, 4 * size)
        look(fill, center, 25 + 140, 30, 3.5 * size)
        shoot(out / f'{name}-input.png', 1024, 1024)


def lineup(out):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = scene_base(64, False)
    s.world = bpy.data.worlds.new('Cavern')
    s.world.color = (.002, .005, .006)
    bpy.ops.mesh.primitive_plane_add(size=12)
    floor = bpy.context.object
    m = bpy.data.materials.new('Slate')
    p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (.022, .032, .036, 1)
    p.inputs['Roughness'].default_value = .5
    floor.data.materials.append(m)
    for name, (x, y, rz) in PLACES.items():
        ob = make(name)
        ob.location, ob.rotation_euler.z = (x, y, 0), rz
    # A 1.8 m grey post stands in for Jack's height.
    bpy.ops.mesh.primitive_cylinder_add(radius=.08, depth=1.8, location=(1.75, .25, .9), vertices=16)
    post = bpy.context.object
    g = bpy.data.materials.new('Reference')
    g.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.09, .09, .1, 1)
    post.data.materials.append(g)
    center = Vector((.4, .1, .35))
    key = area(300, 2.2, (1, .72, .42))
    look(key, center, -38, 60, 5)
    rim = area(260, 3, (.3, .85, .8))
    look(rim, center, 165, 28, 5)
    bpy.ops.object.light_add(type='POINT', location=(PLACES['lantern'][0], PLACES['lantern'][1], .3))
    glow = bpy.context.object
    glow.data.energy, glow.data.color, glow.data.shadow_soft_size = 45, (1, .5, .16), .06
    w, h = 520, 300
    cam = camera(w / SCREEN_PX_PER_M)
    look(cam, center, 0, 50, 10)
    shoot(out / 'lineup-footprint.png', w, h)
    shoot(out / 'lineup.png', 4 * w, 4 * h)


if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--') + 1:]
    out = Path(args[0])
    out.mkdir(parents=True, exist_ok=True)
    for mode in args[1:] or ['views', 'lineup', 'input']:
        {'views': views, 'lineup': lineup, 'input': inputs}[mode](out)
