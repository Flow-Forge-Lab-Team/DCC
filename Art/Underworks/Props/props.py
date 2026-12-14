"""Underworks starter props: oak barrel, slatted crate and caged floor lantern.

Original procedural Blender 5.2.1 recipe. Units are metres, Z up, the prop
stands on Z=0 and faces -Y. Colour lives in the COLOR_0 vertex attribute;
each material carries only its finish (metal, roughness, emission).

    Blender -b --factory-startup -P props.py -- <out-dir>

writes barrel.glb, crate.glb, lantern.glb and stats.json to <out-dir>.
"""
import bpy, bmesh, json, hashlib, random, sys
from math import cos, sin, tau, pi, radians
from mathutils import Matrix, Vector

FINISH = {  # name: metallic, roughness, emission strength
    'Wood': (0, .74, 0), 'Iron': (.82, .52, 0), 'Brass': (.9, .34, 0),
    'Enamel': (.12, .44, 0), 'Rope': (0, .92, 0), 'Glow': (0, .3, 7.5),
}
MOSS = (.012, .022, .01)


def rgb(h):
    return Vector([(int(h[i:i + 2], 16) / 255) ** 2.2 for i in (0, 2, 4)])


class Prop:
    """Accumulates parts into one mesh with per-face materials and corner colours."""

    def __init__(self, name, seed):
        self.name, self.rng = name, random.Random(seed)
        self.verts, self.faces, self.mats, self.cols, self.smooth = [], [], [], [], []
        self.slots = []

    def add(self, bm, mat, hexcol, m=Matrix(), jitter=.06, bevel=0, segs=1, smooth=False, grime=.3):
        if bevel:
            edges = [e for e in bm.edges if len(e.link_faces) == 2 and
                     e.link_faces[0].normal.angle(e.link_faces[1].normal, 0) > radians(50)]
            bmesh.ops.bevel(bm, geom=edges, offset=bevel, segments=segs, affect='EDGES',
                            profile=.5, clamp_overlap=True)
        bm.transform(m)
        bm.normal_update()
        if mat not in self.slots:
            self.slots.append(mat)
        base = rgb(hexcol) * (1 + jitter * (2 * self.rng.random() - 1))
        off = len(self.verts)
        self.verts += [tuple(v.co) for v in bm.verts]
        bm.verts.index_update()
        for f in bm.faces:
            self.faces.append([v.index + off for v in f.verts])
            self.mats.append(self.slots.index(mat))
            self.smooth.append(smooth)
            cs = []
            for v in f.verts:
                g = grime * max(0, 1 - v.co.z / .24)  # damp green-black film near the floor
                shade = 1 + .05 * sin(41 * v.co.x + 23 * v.co.y + 7 * v.co.z)  # streaks
                if f.normal.z > .6:
                    shade *= 1.08  # dust on upward faces
                cs.append(tuple(min(1, (c * (1 - g) + MOSS[i] * g) * shade) for i, c in enumerate(base)) + (1,))
            self.cols.append(cs)
        bm.free()

    def build(self):
        me = bpy.data.meshes.new(self.name)
        me.from_pydata(self.verts, [], self.faces)
        me.polygons.foreach_set('material_index', self.mats)
        me.polygons.foreach_set('use_smooth', self.smooth)
        col = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER')
        flat = [c for f in self.cols for corner in f for c in corner]
        col.data.foreach_set('color', flat)
        me.validate()
        me.set_sharp_from_angle(angle=radians(38))
        for s in self.slots:
            me.materials.append(material(s))
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        return ob


def material(name):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    metal, rough, glow = FINISH[name]
    m = bpy.data.materials.new(name)
    tree = m.node_tree
    p = tree.nodes['Principled BSDF']
    a = tree.nodes.new('ShaderNodeVertexColor')
    a.layer_name = 'Col'
    tree.links.new(a.outputs['Color'], p.inputs['Base Color'])
    p.inputs['Metallic'].default_value = metal
    p.inputs['Roughness'].default_value = rough
    if glow:
        p.inputs['Emission Color'].default_value = (1, .42, .09, 1)
        p.inputs['Emission Strength'].default_value = glow
    return m


# ---- primitive builders (each returns a fresh bmesh) ----

def mesh(verts, faces):
    bm = bmesh.new()
    vs = [bm.verts.new(v) for v in verts]
    for f in faces:
        bm.faces.new([vs[i] for i in f])
    return bm


def box(w, d, h):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1, matrix=Matrix.Diagonal((w, d, h, 1)))
    return bm


def lathe(profile, n, caps=True, phase=0):
    """Revolve (radius, z) pairs around Z; zero radius points become poles."""
    verts, faces, rings = [], [], []
    for r, z in profile:
        if r == 0:
            rings.append([len(verts)])
            verts.append((0, 0, z))
        else:
            rings.append(list(range(len(verts), len(verts) + n)))
            verts += [(r * cos(tau * (i + phase) / n), r * sin(tau * (i + phase) / n), z) for i in range(n)]
    for a, b in zip(rings, rings[1:]):
        if len(a) == 1:
            faces += [(a[0], b[i], b[(i + 1) % n])[::-1] for i in range(n)]
        elif len(b) == 1:
            faces += [(a[i], a[(i + 1) % n], b[0]) for i in range(n)]
        else:
            faces += [(a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]) for i in range(n)]
    if caps and len(rings[0]) > 1:
        faces.append(rings[0][::-1])
    if caps and len(rings[-1]) > 1:
        faces.append(rings[-1])
    return mesh(verts, faces)


def cyl(r, h, n=24):
    return lathe([(r, -h / 2), (r, h / 2)], n)


def sweep(points, r, sides=6, closed=False):
    """Tube along a polyline, using a fixed reference axis (planar paths only)."""
    verts, faces, k = [], [], len(points)
    for i, p in enumerate(points):
        p = Vector(p)
        a = Vector(points[(i + 1) % k if closed else min(i + 1, k - 1)]) - Vector(points[(i - 1) % k if closed else max(i - 1, 0)])
        t = a.normalized()
        ref = Vector((0, 0, 1)) if abs(t.z) < .9 else Vector((1, 0, 0))
        u = t.cross(ref).normalized()
        v = t.cross(u)
        verts += [tuple(p + r * (cos(tau * j / sides) * u + sin(tau * j / sides) * v)) for j in range(sides)]
    for i in range(k if closed else k - 1):
        a, b = i * sides, ((i + 1) % k) * sides
        faces += [(a + j, a + (j + 1) % sides, b + (j + 1) % sides, b + j) for j in range(sides)]
    if not closed:
        faces += [list(range(sides))[::-1], list(range((k - 1) * sides, k * sides))]
    return mesh(verts, faces)


def ring(R, r, z, n=32, sides=6):
    return sweep([(R * cos(tau * i / n), R * sin(tau * i / n), z) for i in range(n)], r, sides, True)


def at(x=0, y=0, z=0, rx=0, ry=0, rz=0):
    return Matrix.Translation((x, y, z)) @ Matrix.Rotation(rz, 4, 'Z') @ Matrix.Rotation(ry, 4, 'Y') @ Matrix.Rotation(rx, 4, 'X')


def rivet(P, mat, hexcol, m, r=.009):
    P.add(lathe([(r, 0), (r * .8, r * .45), (0, r * .7)], 6), mat, hexcol, m, jitter=.03, grime=.15)


# ---- props ----

def barrel():
    P = Prop('Barrel', 5192)
    H, Rmid, Rend, T, N = .92, .318, .252, .024, 18
    rad = lambda z: Rmid - (Rmid - Rend) * (2 * z / H - 1) ** 2
    oak = ['5A3620', '6B4027', '7A4A2A', '4A2C1A', '845232', '62402A']
    for i in range(N):
        a0, a1 = tau * i / N + .006, tau * (i + 1) / N - .006
        dz = .006 * (2 * P.rng.random() - 1)
        rows = [H * k / 10 for k in range(11)]
        rows[0] -= 0 if dz > 0 else dz
        rows[-1] += dz
        cols = [a0, (a0 + a1) / 2, a1]
        verts = []
        for z in rows:
            for a in cols:
                for rr in (rad(z), rad(z) - T):
                    verts.append((rr * cos(a), rr * sin(a), z))
        idx = lambda r, c, s: (r * 3 + c) * 2 + s
        faces = []
        for r in range(10):
            for c in range(2):
                faces.append((idx(r, c, 0), idx(r, c + 1, 0), idx(r + 1, c + 1, 0), idx(r + 1, c, 0)))
                faces.append((idx(r, c + 1, 1), idx(r, c, 1), idx(r + 1, c, 1), idx(r + 1, c + 1, 1)))
            faces.append((idx(r, 0, 1), idx(r, 0, 0), idx(r + 1, 0, 0), idx(r + 1, 0, 1)))
            faces.append((idx(r, 2, 0), idx(r, 2, 1), idx(r + 1, 2, 1), idx(r + 1, 2, 0)))
        for r, flip in ((0, True), (10, False)):
            for c in range(2):
                f = (idx(r, c, 0), idx(r, c, 1), idx(r, c + 1, 1), idx(r, c + 1, 0))
                faces.append(f if flip else f[::-1])
        P.add(mesh(verts, faces), 'Wood', P.rng.choice(oak), jitter=.14, smooth=True, grime=.45)
    # Heads: three boards recessed below each chime, a little lighter on top.
    for z, top in ((.035, False), (H - .035, True)):
        R = rad(z) - T + .002
        for j, (x0, x1) in enumerate([(-.99 * R, -R / 3), (-R / 3 + .004, R / 3 - .004), (R / 3, .99 * R)]):
            pts = [(x, (R * R - x * x) ** .5) for x in (x0 + (x1 - x0) * k / 10 for k in range(11))]
            ring_pts = [(x, -y) for x, y in pts] + [(x, y) for x, y in reversed(pts)]
            verts = [(x, y, z - .012) for x, y in ring_pts] + [(x, y, z + .012) for x, y in ring_pts]
            m = len(ring_pts)
            faces = [list(range(m))[::-1], list(range(m, 2 * m))]
            faces += [(i, (i + 1) % m, m + (i + 1) % m, m + i) for i in range(m)]
            P.add(mesh(verts, faces), 'Wood', ('6E4A30', '5F3E27', '765036')[j] if top else '3E2617', jitter=.08,
                  m=at(rz=pi / 2), grime=.2)
    # Hoops: black iron at the chimes, red-oxide enamel at the quarters, riveted.
    for z, mat, col in ((.075, 'Iron', '2A2B2E'), (.25, 'Enamel', '8C2A1B'), (H - .25, 'Enamel', '8C2A1B'),
                        (H - .075, 'Iron', '2A2B2E')):
        h = .05 if mat == 'Iron' else .042
        r0, r1 = rad(z - h / 2) + .007, rad(z + h / 2) + .007
        P.add(lathe([(r0 - .007, z - h / 2), (r0, z - h / 2), (r1, z + h / 2), (r1 - .007, z + h / 2),
                     (r0 - .007, z - h / 2)], 40, caps=False), mat, col, jitter=.05, smooth=True, grime=.2)
        for k in range(6):
            a = tau * k / 6 + .3
            rr = rad(z) + .013
            rivet(P, 'Brass', 'B98A3A', at(rr * cos(a), rr * sin(a), z, ry=pi / 2, rz=a))
    # Brass spigot on the front face and a bung on the top boards.
    sz = .2
    P.add(cyl(.034, .03, 16), 'Brass', 'A8782F', at(0, -rad(sz) - .01, sz, rx=pi / 2), bevel=.004, smooth=True)
    P.add(cyl(.016, .1, 12), 'Brass', 'C09145', at(0, -rad(sz) - .07, sz, rx=pi / 2), smooth=True)
    P.add(cyl(.02, .05, 12), 'Brass', 'C09145', at(0, -rad(sz) - .11, sz - .025), smooth=True)
    P.add(box(.07, .016, .016), 'Iron', '2A2B2E', at(0, -rad(sz) - .085, sz + .03), bevel=.003)
    P.add(cyl(.045, .022, 20), 'Brass', 'B08236', at(.12, .05, H - .02), bevel=.004, smooth=True)
    P.add(cyl(.02, .018, 6), 'Iron', '2A2B2E', at(.12, .05, H - .002))
    return P


def crate():
    P = Prop('Crate', 4207)
    W, D, H, post, gap = .74, .6, .56, .055, .012
    pine = ['7D6E55', '6F6049', '877659', '665843', '74654D']
    z0 = .06  # skids lift the box off the wet floor
    # Skids and floor boards
    for x in (-W / 2 + .09, W / 2 - .09):
        P.add(box(.08, D + .02, z0), 'Wood', '3F3226', at(x, 0, z0 / 2), bevel=.006, grime=.6)
    hb = (H - 2 * .02 - 2 * gap) / 3
    # Long sides (front/back): three boards with gaps, a diagonal brace in front.
    for s in (-1, 1):
        for k in range(3):
            z = z0 + .02 + hb / 2 + k * (hb + gap)
            P.add(box(W - 2 * post, .022, hb), 'Wood', P.rng.choice(pine), at(0, s * (D / 2 - .011), z), jitter=.09, bevel=.004)
        L = ((W - 2 * post) ** 2 + (H - .04) ** 2) ** .5
        ang = (H - .04) / (W - 2 * post)
        from math import atan
        P.add(box(L - .07, .02, .07), 'Wood', '5B4A36',
              at(0, s * (D / 2 + .008), z0 + H / 2, ry=-s * atan(ang)), jitter=.05, bevel=.004)
    # Short sides: three boards and a rope handle.
    for s in (-1, 1):
        for k in range(3):
            z = z0 + .02 + hb / 2 + k * (hb + gap)
            P.add(box(.022, D - 2 * post, hb), 'Wood', P.rng.choice(pine), at(s * (W / 2 - .011), 0, z), jitter=.09, bevel=.004)
        pts = [(s * (W / 2 + .004 + .04 * sin(pi * t / 10)), .11 * cos(pi * t / 10), z0 + H * .7 - .03 * sin(pi * t / 10))
               for t in range(11)]
        P.add(sweep(pts, .011, 6), 'Rope', 'B49A68', jitter=.04, smooth=True, grime=.1)
        for y in (-.11, .11):
            P.add(cyl(.02, .02, 8), 'Iron', '26272A', at(s * (W / 2 + .006), y, z0 + H * .7, ry=pi / 2), smooth=True)
    # Corner posts
    for x in (-1, 1):
        for y in (-1, 1):
            P.add(box(post, post, H), 'Wood', '4E3E2D', at(x * (W / 2 - post / 2), y * (D / 2 - post / 2), z0 + H / 2), bevel=.006)
    # Lid: four boards across the short axis with two battens beneath the edge.
    lb = (W - 3 * gap) / 4
    for k in range(4):
        x = -W / 2 + lb / 2 + k * (lb + gap)
        P.add(box(lb, D, .024), 'Wood', P.rng.choice(pine), at(x, 0, z0 + H + .012), jitter=.1, bevel=.005)
    for y in (-1, 1):
        P.add(box(W, .05, .02), 'Wood', '584632', at(0, y * (D / 2 - .03), z0 + H + .034), bevel=.004)
    # Blackened iron corner straps (top and bottom of each vertical edge) with rivets.
    for x in (-1, 1):
        for y in (-1, 1):
            for z, zs in ((z0 + .05, 1), (z0 + H - .03, -1)):
                for axis in (0, 1):
                    w, d = (.12, .006) if axis == 0 else (.006, .12)
                    cx = x * (W / 2 - .06 + .003) if axis == 0 else x * (W / 2 + .003)
                    cy = y * (D / 2 + .003) if axis == 0 else y * (D / 2 - .06 + .003)
                    P.add(box(w, d, .055), 'Iron', '27282B', at(cx, cy, z), bevel=.002, grime=.15)
                    for t in (.03, .085):
                        rx = x * (W / 2 - t) if axis == 0 else x * (W / 2 + .006)
                        ry = y * (D / 2 + .006) if axis == 0 else y * (D / 2 - t)
                        rivet(P, 'Iron', '3A3B3F', at(rx, ry, z, rx=0 if axis else -pi / 2, ry=x * pi / 2 if axis else 0), r=.007)
    # Stencilled brass tag on the front.
    tz = z0 + .02 + 2.5 * hb + 2 * gap
    P.add(box(.14, .006, .06), 'Brass', 'B28838', at(.16, -D / 2 - .004, tz), bevel=.002, grime=.1)
    for x in (.105, .215):
        rivet(P, 'Brass', 'D0A458', at(x, -D / 2 - .007, tz, rx=pi / 2), r=.006)
    return P


def lantern():
    P = Prop('Lantern', 1931)
    brass, bronze, iron, red = 'B88A3B', '7A4A26', '232427', '8E2B1A'
    # Octagonal plinth, bolts and fuel tank.
    P.add(lathe([(.17, 0), (.17, .035), (.155, .05)], 8, phase=.5), 'Iron', '2B2C30', bevel=.004, grime=.4)
    for k in range(8):
        a = tau * k / 8
        P.add(cyl(.012, .012, 6), 'Brass', brass, at(.135 * cos(a), .135 * sin(a), .053), grime=.2)
    P.add(lathe([(.125, .05), (.135, .07), (.135, .13), (.115, .15), (.09, .155)], 28), 'Brass', bronze, smooth=True, grime=.3)
    P.add(ring(.136, .008, .1, 28, 6), 'Brass', brass, smooth=True)
    # Red valve knob on the tank.
    P.add(cyl(.012, .05, 8), 'Brass', brass, at(0, -.15, .105, rx=pi / 2), smooth=True)
    P.add(lathe([(.03, -.008), (.03, .008), (.012, .014)], 10), 'Enamel', red, at(0, -.178, .105, rx=pi / 2), bevel=.003)
    # Glowing globe and a brighter mantle inside it.
    gz0, gz1 = .16, .44
    prof = [(.06 + .045 * sin(pi * k / 8), gz0 + (gz1 - gz0) * k / 8) for k in range(9)]
    P.add(lathe(prof, 24), 'Glow', 'FFB45A', jitter=0, smooth=True, grime=0)
    P.add(lathe([(.075, gz0 - .012), (.085, gz0), (.085, gz0 + .012), (.075, gz0 + .018)], 24), 'Brass', brass, smooth=True)
    # Cage: six bowed iron bars and two hoops.
    rb = lambda z: .06 + .045 * sin(pi * (z - gz0) / (gz1 - gz0)) + .018
    for k in range(6):
        a = tau * k / 6 + pi / 6
        pts = [(rb(z) * cos(a), rb(z) * sin(a), z) for z in [gz0 + (gz1 - gz0) * t / 8 for t in range(9)]]
        P.add(sweep(pts, .007, 5), 'Iron', iron, smooth=True, grime=.1)
    for z in (gz0 + .09, gz1 - .09):
        P.add(ring(rb(z), .007, z, 24, 5), 'Iron', iron, smooth=True)
    # Brass hood with red-oxide band, vented chimney and a carry hoop.
    P.add(lathe([(.08, gz1), (.13, gz1 + .025), (.13, gz1 + .04), (.07, gz1 + .09), (.045, gz1 + .1)], 28),
          'Brass', brass, bevel=.003, smooth=True)
    P.add(lathe([(.131, gz1 + .025), (.131, gz1 + .04)], 28, caps=False), 'Enamel', red, smooth=True)
    P.add(lathe([(.035, gz1 + .1), (.035, gz1 + .15), (.05, gz1 + .155), (.05, gz1 + .17), (0, gz1 + .175)], 16),
          'Iron', iron, smooth=True, grime=0)
    for k in range(8):
        a = tau * k / 8
        P.add(box(.012, .004, .03), 'Glow', 'FFB45A', at(.0355 * cos(a), .0355 * sin(a), gz1 + .125, rz=a + pi / 2), jitter=0, grime=0)
    hz = gz1 + .2
    pts = [(.095 * cos(pi * t / 12), 0, hz + .1 * sin(pi * t / 12)) for t in range(13)]
    P.add(sweep(pts, .009, 6), 'Iron', iron, smooth=True, grime=0)
    for s in (-1, 1):
        P.add(cyl(.016, .03, 8), 'Brass', brass, at(s * .095, 0, hz - .015), smooth=True)
        P.add(box(.012, .012, hz - gz1 - .07), 'Iron', iron, at(s * .095, 0, (hz + gz1 + .05) / 2), bevel=.002)
    return P


BUILDERS = {'barrel': barrel, 'crate': crate, 'lantern': lantern}


def stats(ob):
    me = ob.data
    xs = [v.co for v in me.vertices]
    lo = [min(v[i] for v in xs) for i in range(3)]
    hi = [max(v[i] for v in xs) for i in range(3)]
    tris = sum(len(p.vertices) - 2 for p in me.polygons)
    h = hashlib.sha256()
    for v in xs:
        h.update(('%.5f %.5f %.5f\n' % tuple(v)).encode())
    for p in me.polygons:
        h.update((' '.join(map(str, p.vertices)) + ' %d\n' % p.material_index).encode())
    return dict(triangles=tris, vertices=len(me.vertices), materials=[m.name for m in me.materials],
                size_m=[round(hi[i] - lo[i], 4) for i in range(3)], geometry_sha256=h.hexdigest())


def make(name):
    """Build one prop into the current scene and return its object."""
    return BUILDERS[name]().build()


def export(out):
    from pathlib import Path
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    report = {}
    for name in BUILDERS:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        ob = make(name)
        bpy.ops.object.select_all(action='DESELECT')
        ob.select_set(True)
        f = out / (name + '.glb')
        bpy.ops.export_scene.gltf(filepath=str(f), use_selection=True, export_yup=True,
                                  export_vertex_color='ACTIVE', export_all_vertex_colors=False)
        report[name] = stats(ob)
    (out / 'stats.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    assert len(args) == 1, 'usage: Blender -b --factory-startup -P props.py -- <out-dir>'
    export(args[0])
