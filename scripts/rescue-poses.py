"""Render orthographic pose atlases for SnowScene.cpp, in centimetres.

Each of the first eight rows turns 45 degrees clockwise from screen right. Columns are rest,
ten stride phases, three reach poses and two crouches. The contact point
is pixel (128, 259) in each 256 x 320 cell. The last three rows contain
the alternating stair stride and the four steps onto level snow.
"""

import math
import sys
from math import cos, pi, sin
from pathlib import Path

import bpy
from mathutils import Vector as V

root = Path(sys.argv[-1])
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
high = indoor = oilskin = False
N = 11
cols = 16
scene.render.engine = "CYCLES"
scene.cycles.samples = 16
scene.cycles.use_denoising = False
scene.cycles.max_bounces = 0
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x = cols * 256
scene.render.resolution_y = N * 320
scene.render.resolution_percentage = 100
scene.render.film_transparent = True
scene.render.image_settings.file_format = "PNG"
bpy.ops.object.camera_add(location=(0, -1000, 0), rotation=(pi / 2, 0, 0))
cam = bpy.context.object
scene.camera = cam
cam.data.type = "ORTHO"
cam.data.clip_end = 1600  # The far knee can extend behind the atlas origin.
cam.data.ortho_scale = 200 * cols
mat = bpy.data.materials.new("Paint")
nodes = mat.node_tree.nodes
links = mat.node_tree.links
em = nodes.new("ShaderNodeEmission")
vc = nodes.new("ShaderNodeVertexColor")
vc.layer_name = "ink"
links.new(vc.outputs[0], em.inputs[0])
links.new(em.outputs[0], nodes.get("Material Output").inputs[0])


def col(hex):
    return tuple((int(hex[i : i + 2], 16) / 255) ** 2.2 for i in (0, 2, 4))


coat = "be4921"
rust = "913018"
dark = "461f26"
warm = "e37432"
seam = "602324"
skin = "d68a60"
shade = "955039"
ink = "1a1321"
sock = "ffe3b1"
navy = "23213b"


def tube(path, c, n=10):
    start = len(v)
    for i, (p, rx, ry) in enumerate(path):
        tangent = V(path[min(i + 1, len(path) - 1)][0]) - V(path[max(i - 1, 0)][0])
        tangent.normalize()
        ax = V((0, 1, 0)).cross(tangent)
        if ax.length < 0.15:
            ax = V((1, 0, 0)).cross(tangent)
        ax.normalize()
        ay = tangent.cross(ax)
        for k in range(n):
            a = 2 * pi * k / n
            v.append(V(p) + ax * (rx * cos(a)) + ay * (ry * sin(a)))
        if i:
            j = start + n * i
            for k in range(n):
                a = j + k
                b = j + (k + 1) % n
                faces.append((a - n, b - n, b, a))
                colors.append(c if type(c) == str else c[i - 1])
    for cap, rev in [(start, -1), (len(v) - n, 1)]:
        faces.append(tuple(range(cap, cap + n))[::rev])
        colors.append(c if type(c) == str else (c[0] if rev < 0 else c[-1]))


def band(x, y, rows, c, n=12):
    tube([((x, y, z), w, d) for z, w, d in rows], c, n)


def line(a, b, r, c, end=None):
    tube([(a, r, r), (b, r if end is None else end, r if end is None else end)], c, 7)


def blob(p, r, c, n=10):
    x, y, z = p
    w, d, h = r
    band(x, y, [(z + h * sin(a), w * cos(a), d * cos(a)) for a in (-1.42, -0.73, 0, 0.73, 1.42)], c, n)


# Use the portrait turnaround on a camera-facing card at the animated neck.
# Bake into the same pose atlas as the body, with no runtime face texture.
face = bpy.data.materials.new("Portrait")
nodes = face.node_tree.nodes
links = face.node_tree.links
image = nodes.new("ShaderNodeTexImage")
image.image = bpy.data.images.load(str(Path(__file__).resolve().parents[1] / "Art/Characters/JackTurn.png"))
emit = nodes.new("ShaderNodeEmission")
mix = nodes.new("ShaderNodeMixShader")
links.new(image.outputs["Color"], emit.inputs["Color"])
links.new(image.outputs["Alpha"], mix.inputs[0])
links.new(nodes.new("ShaderNodeBsdfTransparent").outputs[0], mix.inputs[1])
links.new(emit.outputs[0], mix.inputs[2])
links.new(mix.outputs[0], nodes.get("Material Output").inputs[0])


def portrait(x, z, d, reach):
    cell = (2, 1, 0, 1, 2, 3, 4, 3)[d]
    if d == 7 and reach >= 0.5:
        cell = 5
    # The profile's neck is behind the centre of the face.
    mirror = d in (3, 4, 5)
    x += (1 if not mirror else -1) * (0, 0, 2, -1, 0, 4)[cell]
    quad = bpy.data.meshes.new("neck")
    corners = [(0, 0), (1, 0), (1, 1), (0, 1)]
    quad.from_pydata([(x + (u - .5)*47, -160, z + v*47 - 5) for u, v in corners], [], [(0, 1, 2, 3)])
    layer = quad.uv_layers.new()
    for index, (u, v) in enumerate(corners):
        layer.data[index].uv = ((cell % 3 + (1-u if mirror else u))/3, (1-cell//3 + v)/2)
    quad.materials.append(face)
    scene.collection.objects.link(bpy.data.objects.new("portrait", quad))


shadows = bytearray()


# World-space displacement between the painted treads. In the orthographic
# camera these project to (24, 37.5) px, followed by (32, 108) across the snow.
run = 24 / 1.28
rise = (37.5 / 1.28 - run * .436) / .9
stair = V((run, run, -rise))
snow = V((32 / 1.28, 108 / (.436 * 1.28), 0)) / 3


def contact(step):
    return stair * (step - 12) if step <= 12 else snow * min(step - 12, 3)


def descend(step, u):
    # Build ankle targets in the courtyard first. Only the free foot travels.
    # Preserve the planted foot as the torso swivels at the bottom.
    direction = math.atan2(snow.y, snow.x)
    angle = pi/4 + (direction - pi/4) * min(1, max(0, step + u - 12))
    across = V((-sin(angle), cos(angle), 0))
    along = V((cos(angle), sin(angle), 0))
    origin = contact(step).lerp(contact(step + 1), u)
    center = contact(step-1).lerp(contact(step), .55).lerp(contact(step).lerp(contact(step+1), .55), u)
    center.z = origin.z
    support = 1 if step % 2 else -1
    center += across * (support * 2.4 * sin(pi*u))

    def plant(index):
        a = pi/4 if index <= 12 else direction
        return contact(index) + V((-sin(a), cos(a), 0)) * (9 if index % 2 else -9)

    foot = plant(step-1).lerp(plant(step+1), u*u*(3-2*u))
    if step < 12:
        # Clear the upper lip before lowering the toe to the next tread.
        lower = max(0, (u-.29)/.71)
        foot.z = plant(step-1).z - 2*rise*lower*lower*(3-2*lower)
    foot.z += (5 if step < 12 else 10) * sin(pi*u)
    targets = {support: plant(step), -support: foot}
    ankles = {}
    for sign, target in targets.items():
        delta = target - center
        ankles[sign] = (delta.dot(across), delta.dot(along), delta.z)
    return angle, center - origin, ankles


def fight_pose(frame, sign):
    # Hip height, torso lean, ankle target, elbow and hand relative to shoulder.
    # Keep each toe inside the 61px floor margin of the 50 degree projection.
    if frame < 8:
        # Three intervals of stance, one of flight. Travel 22cm per frame.
        i = (frame + (4 if sign < 0 else 0)) % 8
        y = (33, 11, -11, -33, -47, -40, -9, 23)[i]
        lift = (0, 0, 0, 0, 14, 35, 32, 16)[i]
        swing = -cos((i - .5)*pi/4)
        return ((86, 82, 83, 87)[i % 4], 12, (sign*10, y, lift),
                (sign*6, 17*swing-8, -22), (sign*2, 25*swing+14, -20+17*swing))
    if frame < 13:
        # Guard, wind-up, contact, follow-through and recovery, matching the
        # strike beats in PumpRoom.h. The fist cocks back by the head while
        # the torso leans away, then the whole body drops into a long lunge
        # with the arm level at shoulder height on the contact frame.
        i = frame - 8
        drive = (-.2, -.6, 1.1, .8, .25)[i]
        y = (16, 18, 35, 34, 22)[i]
        if sign > 0:
            elbow, hand = (((8, 6, -28), (-4, 26, -8)), ((12, -26, -14), (4, -12, 8)),
                           ((6, 30, -6), (-4, 62, -10)), ((4, 26, -14), (-8, 52, -22)),
                           ((10, 6, -27), (0, 24, -14)))[i]
        else:
            elbow, hand = (-7, 14-25*drive, -20), (3, 34-24*drive, -4-18*drive)
        return ((84, 80, 77, 78, 84)[i], (2, -3, 22, 17, 8)[i], (sign*16, -sign*y, 0), elbow, hand)
    # In-betweens during the drive out of guard, and the return from extension.
    start, weight = ((9, .32), (9, .68), (11, .5))[frame-13]
    def blend(a, b):
        if isinstance(a, tuple):
            return tuple(map(blend, a, b))
        return a + (b-a)*weight
    return blend(fight_pose(start, sign), fight_pose(start+1, sign))


def draw(frame, d, entry=None, fight=False):
    global v, faces, colors
    v = []
    faces = []
    colors = []
    # Sample each limb in centimetres so the game can project the active pose
    # onto the snow from any lamp direction. One unsigned byte per component.
    ang = d * pi / 4

    offset = V((0, 0, 0))
    if entry is not None:
        step = entry // 8
        if step >= 2:
            step += 10
        u = (entry % 8) / 8
        ang, offset, ankles = descend(step, u)

    def cast(p, radius):
        xx = p.y * cos(ang) - p.x * sin(ang)
        yy = -p.y * sin(ang) - p.x * cos(ang)
        shadows.extend((128 + round(xx + offset.x), 128 + round(offset.y - yy),
                        round(p.z) + (32 if entry is not None else 0), radius))

    a = 2 * pi * (frame - 1) / 10
    walk = 1 <= frame <= 10 and not fight
    reach = max(0, min(1, (frame - 10) / 3))
    crouch = max(0, (frame - 13) / 2)
    if fight:
        reach = crouch = 0
    if crouch:
        reach = 0
    bob = 2.6 * abs(sin(a)) if walk else 0
    h = 94 + bob - 28 * crouch + reach
    lean = 9 * crouch + 4 * reach + (3 if walk else 0)
    if entry is not None:
        h = 90 + 2.8 * sin(2*pi*u) + (4*u if step == 15 else 0)
        lean = 5 - 4 * u if step == 15 else 5
    for sign in (-1, 1):
        phase = (a + (pi if sign < 0 else 0)) % (2 * pi)
        dy = (31 * (1 - 2 * phase / pi) if phase < pi else 31 * cos(phase)) if walk else sign * (5 if d in (3, 7) else -5)
        lift = max(0, -sin(phase)) * 15 if walk else 0
        # Solve the knee between the planted ankle and moving hip.
        x = sign * (11 if walk else 13)
        if entry is not None:
            x, dy, lift = ankles[sign]
        if fight:
            h, lean, (x, dy, lift), bend, fist = fight_pose(frame, sign)
        ankle = V((x, dy, 10 + lift))
        hip = V((sign * 10, 0, h))
        axis = (ankle - hip).normalized()
        knee = (ankle + hip) * 0.5 + V((0, -axis.z, axis.y)) * math.sqrt(
            max(2, 42.25**2 - ((hip - ankle).length * 0.5) ** 2)
        )
        tube(
            [
                (ankle, 4.5, 4.5),
                (ankle.lerp(knee, 0.63), 6.7, 6),
                (knee, 6.4, 6.1),
                (knee.lerp(hip, 0.43), 8.3, 8.7),
                (hip, 9, 9),
            ],
            skin,
        )
        for sole in (-3, 5, 13):
            cast(V((x, dy + sole, lift)), 8)
        for j in range(5):
            cast(ankle.lerp(knee, j / 5), 7)
            cast(knee.lerp(hip, j / 5), 10)
        blob(knee + V((0, 2, 0)), (6, 5, 6.3), skin)
        if sign == 1:
            s = ankle.lerp(knee, 0.54)
            tube(
                [
                    (ankle, 5.4, 5.2),
                    (ankle.lerp(s, 0.64), 6.7, 6.6),
                    (s, 7.6, 7),
                    (s + axis * -1.3, 7.2, 7),
                    (s - axis * 3, 7.5, 7.4),
                ],
                [sock, sock, shade, sock],
            )
        band(
            x,
            dy + 5,
            [
                (lift + 0.2, 6.8, 13),
                (lift + 2, 7.5, 14),
                (lift + 4, 7.4, 14),
                (lift + 9, 7.1, 13),
                (lift + 11, 6.1, 9),
            ],
            (sock if sign == 1 else skin) if barefoot else [ink, "605269", navy, "44374b"],
        )
        for u in ([] if barefoot else [-2, 2]):
            blob((x + u, dy + 13, lift + 9.75), (0.85, 1.4, 0.5), ink, 6)
        bottom = knee.lerp(hip, 0.37)
        tube(
            [
                (bottom, 11, 11),
                (bottom.lerp(hip, 0.11), 11.5, 11.6),
                (hip, 10.8, 13.7),
                (hip + V((0, 0, 5)), 10, 11),
            ],
            ["575071", navy, navy],
        )
        for j in [0.21, 0.54]:
            p = bottom.lerp(hip, j)
            tube([(p, 11.7, 12.6), (p + V((0, 0, 1.05)), 11.7, 12.6)], "695578")
        for j in [-0.8, 0, 0.8, 1.6, 2.4, 3.2, 4]:
            t = V((11.4 * sin(j), 11.8 * cos(j), 0))
            line(bottom + t, hip + t, 0.46, "755675")
        swing = -dy * 0.81 if walk else 1
        if entry is not None:
            swing = sign * 15 * cos(pi*(step+u))
            if step == 15:
                swing *= 1-u
        shoulder = V((sign * 23, lean, h + 47))
        elbow = shoulder + V((sign * 6, swing * 0.53, -28 + abs(swing) * 0.19))
        hand = elbow + V((sign * 1, 6 + swing * 0.6, -25 + abs(swing) * 0.19))
        if sign == 1:
            elbow = elbow.lerp(shoulder + V((13, 22, 15)), reach)
            hand = hand.lerp(shoulder + V((17, 40, 39)), reach)
        elbow = elbow.lerp(shoulder + V((sign * 9, 5, -26)), crouch)
        hand = hand.lerp(shoulder + V((sign * 1, 30, -29)), crouch)
        if fight:
            elbow, hand = shoulder + V(bend), shoulder + V(fist)
        for j in range(4):
            cast(shoulder.lerp(elbow, j / 4), 10)
            cast(elbow.lerp(hand, (j + 1) / 4), 8)
        arm = (hand - elbow).normalized()
        tube(
            [
                (shoulder + V((0, 0, 5)), 6, 7),
                (shoulder, 10, 11),
                (shoulder.lerp(elbow, 0.72), 9.2, 9.2),
                (elbow, 8.7, 9.5),
                (elbow + arm * 3, 9.3, 9.6),
                (hand - arm * 6, 7.7, 7.8),
                (hand - arm * 5, 6.7, 6.4),
                (hand, 6, 6),
            ],
            [coat, coat, coat, rust, coat, seam, rust],
        )
        if oilskin:
            # Brass binding on both sleeves follows the forearm through each stride.
            tube([(hand - arm * t, r, r) for t, r in [(16, 9.7), (13, 9.4), (11, 9), (10, 9)]],
                 [warm, dark, warm])
        blob(hand + arm * 6, (4.8, 4, 6) if arm.z < 0 else (4.5, 5.1, 5), skin)
        blob(hand + arm * 4 + V((-sign * 3, 3, 0)), (2, 2.6, 3), skin)
        if reach and sign == 1:
            for j in range(4):
                p = hand + arm * 8 + V(((j - 1.5) * 2, 0, 0))
                line(p, p + arm * (5 - abs(j - 1.5)) + V((j - 1, 0, 1)), 1.15, skin, 0.84)
    tube(
        [
            ((0, 0, h - 3), 21, 15),
            ((0, 0, h + 1), 22, 16),
            ((0, 0, h + 4), 23, 17),
            ((0, 0, h + 7), 24, 18),
            ((0, lean * 0.46, h + 22), 21, 16),
            ((0, lean, h + 44), 27, 17),
            ((0, lean, h + 51), 23, 15),
            ((0, lean, h + 54), 14, 11),
        ],
        [dark, rust, coat, rust, coat, coat, rust],
        16,
    )
    for sign in [-1, 1]:
        line((sign * 19, lean - 10, h + 33), (sign * 11, lean - 13, h + 36), 0.65, rust)
        line((sign * 18, 11, h + 12), (sign * 15, lean * 0.6 + 13, h + 23), 1, dark)
    tube(
        [
            ((0, 17, h), 6, 2),
            ((0, 18.2, h + 7), 6, 2),
            ((0, lean * 0.7 + 17, h + 33), 8, 2.1),
            ((0, lean + 14, h + 48), 12, 2.7),
            ((0, lean + 9, h + 52), 9, 2.5),
        ],
        sock,
    )
    if not indoor:
        for sign in [-1, 1]:
            tube(
                [
                    ((sign * 6, 17, h), 1.2, 1.2),
                    ((sign * 6, 18, h + 7), 1.2, 1.2),
                    ((sign * 8, lean * 0.65 + 17, h + 35), 1.4, 1.4),
                    ((sign * 16, lean + 12, h + 50), 4, 3.6),
                    ((sign * 17, lean + 10, h + 53), 3, 2.5),
                ],
                [dark, seam, warm, coat],
            )
            # Fold the collar away from the thermal and pick out the pocket flap.
            line((sign * 9, lean + 16, h + 35), (sign * 18, lean + 12, h + 48), 1.6, dark)
            line((sign * 13, lean + 15, h + 32), (sign * 21, lean + 10, h + 33), 1.6, seam)
            line((sign * 13, lean + 15, h + 33), (sign * 21, lean + 10, h + 34), 1.1, warm)
            line((0, lean * .8 - 18, h + 35), (sign * 21, lean * .85 - 11, h + 38), 1.2, seam)
            line((0, lean * .8 - 18, h + 36), (sign * 21, lean * .85 - 11, h + 39), 0.6, warm)
        band(0, lean, [(h + 48, 12, 10), (h + 53, 16, 12), (h + 56, 17, 12)], [dark, rust])
    if oilskin:
        # Flared storm skirt and a rain cape over the shoulder seams.
        band(0, 0, [(h-16, 28, 21), (h-14, 28, 21), (h-11, 27, 20), (h+10, 24, 19)],
             [dark, warm, coat], 16)
        band(0, lean, [(h+36, 34, 20), (h+37, 34, 20), (h+40, 33, 20),
                       (h+48, 31, 19), (h+54, 16, 14)], [dark, warm, coat, coat], 16)
    z = h + 72
    y = lean + 3 + 4 * crouch
    for j in range(7):
        cast(V((0, lean * j / 6, h + j * 8)), 22)
    cast(V((0, y, z)), 17)
    cast(V((0, y, z + 8)), 14)

    def tr(p):
        xx = p.y * cos(ang) - p.x * sin(ang)
        yy = -p.y * sin(ang) - p.x * cos(ang)
        # Orthographic ground projection for chapter exploration at 50 degrees.
        depth, height = (.766, .643) if high else (.436, .9)
        return (
            xx + offset.x + 200 * (colno + 0.5 - cols / 2),
            yy * height - p.z * depth,
            (yy - offset.y) * depth + p.z * height + 250 * ((N - 1) / 2 - row) - 77,
        )

    nx, _, nz = tr(V((0, lean + 1, h + 47)))
    portrait(nx, nz, round(d) % 8, reach)
    mesh = bpy.data.meshes.new("cell")
    mesh.from_pydata([tr(p) for p in v], [], faces)
    mesh.update()
    obj = bpy.data.objects.new("cell", mesh)
    scene.collection.objects.link(obj)
    mesh.materials.append(mat)
    att = mesh.color_attributes.new(name="ink", type="FLOAT_COLOR", domain="CORNER")
    values = []
    for poly, c in zip(mesh.polygons, colors):
        x, y, z = poly.normal
        # Quantize the studio key, cool rim and edge ink into face colors.
        k = -0.58 * x - 0.36 * y + 0.72 * z
        rim = max(0, x * 0.74 + y * 0.35 + z * 0.55) ** 6
        edge = 0.24 if abs(y) < 0.17 else 1
        light = 1.23 if k > 0.64 else 0.9 if k > 0.22 else 0.55 if k > -0.14 else 0.29
        rgb = col(c)
        paint = [
            (rgb[i] * light * [1.18, 0.98, 0.84][i] + [0.009, 0.009, 0.026][i] + rim * [0.12, 0.18, 0.41][i])
            * edge
            for i in range(3)
        ] + [1]
        values += paint * len(poly.vertices)
    att.data.foreach_set("color", values)


barefoot = False
for row in range(N):
    for colno in range(cols):
        if row < 8:
            draw(colno, row)
        else:
            entry = (row - 8)*cols + colno
            draw(0, 1 if entry < 21 else 2, entry)
assert len(shadows) == N * cols * 51 * 4
(root / "Shadows.bin").write_bytes(shadows)
scene.render.filepath = str(root / "Jack.png")
bpy.ops.render.render(write_still=True)

# The entry descent and the standalone courtyard keep the original lens.
# Reproject each walking pose from its geometry for the higher chapter view.
high = True
for sheet in ("Overhead", "Thermal", "ThermalWalk", "Fight", "ThermalFight", "Oilskin"):
    oilskin = sheet == "Oilskin"
    indoor = sheet.startswith("Thermal")
    barefoot = sheet == "Thermal"
    # First keep the eight compass views used by fixed blocking and the
    # portrait sheet. Fill the gaps at 15 and 30 degrees from the 3D poses.
    N = 26 if sheet == "ThermalFight" else 24
    cam.data.ortho_scale = 250 * N
    scene.render.resolution_percentage = 75
    scene.render.resolution_y = N * 320
    shadows.clear()
    for obj in list(scene.objects):
        if obj.type == "MESH":
            bpy.data.objects.remove(obj, do_unlink=True)
    if indoor:
        jacket = dark, rust, coat, seam, warm
        dark, rust, coat, seam, warm = "88664f", "b78e68", "dbbd97", "9d7754", "ffdeb5"
    if oilskin:
        dark, rust, coat, seam, warm = "0d2431", "126365", "24a597", "105057", "ffcc61"
    for row in range(N):
        for colno in range(cols):
            # The final two thermal rows hold all 24 idle bearings with
            # clogs and the eight fallen poses. Stopping preserves the turn.
            extra = (row-24)*cols + colno
            view = row if row < 24 else extra % 24
            turn = view if view < 8 else (view-8)//2 + (1+view%2)/3
            if row >= 24:
                draw(15 if extra >= 24 else 0, turn)
            else:
                draw(colno, turn, fight=sheet.endswith("Fight"))
    scene.render.filepath = str(root / (sheet + ".png"))
    bpy.ops.render.render(write_still=True)
    if indoor:
        dark, rust, coat, seam, warm = jacket
    if sheet == "Fight":
        assert len(shadows) == N * cols * 51 * 4
        (root / "Fight.bin").write_bytes(shadows)
