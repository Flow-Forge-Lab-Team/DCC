"""Blender batch bake. All geometry below uses portrait right, forward, up in cm."""
from pathlib import Path
import struct
import sys

import bpy
import numpy as np
from mathutils.bvhtree import BVHTree

source, stage = map(Path, sys.argv[-2:])
bpy.ops.import_scene.gltf(filepath=str(source))
mesh = bpy.context.active_object.data
coat = bpy.data.images["diffuse"].packed_file.data
(stage / "Apartment" / "Tabby.jpg").write_bytes(coat)
rng = np.random.default_rng(217)


def smooth(a, b, x):
    u = np.clip((x-a)/(b-a), 0, 1)
    return u*u*(3-2*u)


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-7)


def fit(x, y, z):
    # Fold the forelegs forward and settle the haunches. Preserve skull and toes.
    paws = smooth(-.42, -.74, z) * smooth(.15, .38, y)
    tail = smooth(-.15, -.38, x) * smooth(-.22, -.49, y)
    h = (z+.847)*28 - 12*smooth(-.81, .19, z)
    # Shallow furrows between the four weight-bearing digits.
    pad = (x-.245)*28 - np.sign(x-.245)*3.66
    grooves = sum(np.exp(-((pad-center)/.205)**2) for center in (-1.28, 0, 1.28))
    toe = paws*smooth(.47, .59, y)*grooves
    h -= .17*toe
    flank = 1+.23*smooth(.24,-.23,z)*(1-tail)
    return np.stack(((x-.245)*28*flank - tail*6 + paws*.92, (y-.48)*28 + paws*4.98 - .28*toe,
                     h - tail*2.1 + paws*(1.12-.23*np.sign(x-.245))), axis=-1)


raw = np.array([(v.co.x, -v.co.y, v.co.z) for v in mesh.vertices])
points = fit(*raw.T)
faces = np.array([p.vertices[:] for p in mesh.polygons])
# Blender to portrait space changes handedness.
a, b, c = points[faces].transpose(1, 0, 2)
area = np.cross(c-a, b-a)
normals = np.zeros_like(points)
# Smooth across UV splits.
_, welded = np.unique(raw, axis=0, return_inverse=True)
welded = welded.ravel()
for column in faces.T:
    np.add.at(normals, welded[column], area)
normals = unit(normals[welded])
uv = np.array([l.uv[:] for l in mesh.uv_layers.active.data])
uv[:, 1] = 1-uv[:, 1]
# Keep per-corner coordinates even when an importer welds UV seams.
corners = faces.ravel()
sections = []


def section(p, n, tex, detail, root, triangles):
    # The last channel pins coat weights to follicle height, including long tips.
    data = np.column_stack((p, n, tex, detail, root[:, 2])).astype('<f4')
    assert data.shape[1] == 11 and np.isfinite(data).all()
    sections.append((data, np.asarray(triangles, dtype='<i4').ravel()))


section(points[corners], normals[corners], uv, np.zeros((len(uv), 2)), points[corners],
        np.arange(len(uv)))


def ribbons(path, normal, width, tex, side):
    count, rows, _ = path.shape
    t = np.linspace(0, 1, rows)
    edges = path[:, :, None, :] + np.array([-.5, .5])[None, None, :, None] * (
        side[:, None, None, :] * width[:, None, None, None] * (1-.94*t)[None, :, None, None])
    detail = np.stack(np.meshgrid([0, 1], t), axis=2).reshape(-1, 2)
    idx = (np.arange(count)[:, None]*rows + np.arange(rows-1))*2

    def repeat(x):
        return np.repeat(x, rows*2, axis=0)

    section(edges.reshape(-1, 3), repeat(normal), repeat(tex), np.tile(detail, (count, 1)),
            repeat(path[:, 0]), idx[:, :, None] + [0, 1, 2, 2, 1, 3])


# Groom in layers. Draw roots uniformly on the posed surface and comb around
# the whisker pads, down the bib, up through the ear and back along the spine.
toepatch = smooth(6, 3.4, a[:, 2])*smooth(2, 5, a[:, 1])
density = np.linalg.norm(area, axis=1)*(1+4.8*toepatch+2.8*smooth(14, 21, a[:, 2])*smooth(2, 7, a[:, 1]))
index = rng.choice(len(faces), 74000, p=density/density.sum())
weights = rng.dirichlet([1, 1, 1], len(index))[:, :, None]
root = (points[faces[index]]*weights).sum(axis=1)
normal = unit((normals[faces[index]]*weights).sum(axis=1))
tex = (uv.reshape(-1, 3, 2)[index]*weights).sum(axis=1)
x, y, z = root.T
face = smooth(14, 20, z)*smooth(5, 10, y)
ear = smooth(27, 31, z)
bib = smooth(5, 12, z)*(1-smooth(17, 24, z))
tail = smooth(-8, -16, x)
toes = smooth(6, 3.4, z)*smooth(2, 5, y)
short = np.maximum(face, toes)
length = (.65 + rng.random(len(x))**2) * (2.2 + 2.8*bib + 2*tail) * (1-.92*short)
eye = (np.abs(x)-2.3)**2 + (z-24.48)**2 < 1.62
inner = smooth(3.3, 5, y)*smooth(27, 30, z)*(1-smooth(31, 34, z))
length *= (1-.6*ear) * (1-.96*eye*face) * (1-.7*inner)
length = np.where(toes > .8, np.clip(length, .15, .44), length)
length += 1.65*smooth(32, 35, z)
length *= smooth(-.1, .9, z+4*tail)
wave = np.sin(2*x + .7*y + .5*z)
flow = np.stack((.46*np.tanh(.45*(x+np.sin(1.2*z)))+.27*wave, -.63+.2*wave,
                 -.95+2.6*ear+.23*np.sin(y+x)), axis=1)
flow[:, 1] += toes*1.19
flow[:, 0] *= 1-.75*toes
flow -= (flow*normal).sum(axis=1, keepdims=True)*normal
comb = unit(flow + .18*rng.normal(size=flow.shape))
side = unit(np.cross(normal, comb) + .25*rng.normal(size=flow.shape))
t = np.linspace(0, 1, 4)[None, :, None]
path = root[:, None, :] + length[:, None, None]*(
    normal[:, None, :]*(t*(.82-.53*t)-.025) + comb[:, None, :]*t +
    side[:, None, :]*wave[:, None, None]*.085*np.sin(4*t))
width = (.095+.234*rng.random(len(x))) * (1-.57*short)
ribbons(path, normal, width, tex, side)

# Convex almond patches conform to the actual facial surface under the lids.
tree = BVHTree.FromPolygons(points.tolist(), faces.tolist(), all_triangles=True)
for sign, center in [(-1, -2.35), (1, 2.27)]:
    u, v = np.meshgrid(np.linspace(-1, 1, 41), np.linspace(-1, 1, 29))
    u, v = u.ravel(), v.ravel()
    x = center + u*1.29
    z = 24.48 + .34*u*sign + .99*v
    # Sample the brow and cheek above and below the painted source eye.
    # Carry their UVs onto the closing lids so no amber iris shows through.
    def project(i, j):
        hit, _, tri, _ = tree.ray_cast((i, 18, j), (0, -1, 0))
        basis = np.stack((b[tri]-a[tri], c[tri]-a[tri]), axis=1)
        s, t = np.linalg.lstsq(basis, np.array(hit)-a[tri], rcond=None)[0]
        return np.array([1-s-t, s, t]) @ uv[3*tri:3*tri+3]

    lid_uv = np.array([project(i, j+np.sign(k)*max(0, .96-abs(k)))
                       for i, j, k in zip(x, z, v)])
    y = np.array([tree.ray_cast((i, 18, j), (0, -1, 0))[0].y for i, j in zip(x, z)])
    p = np.column_stack((x, y+.018+.147*np.maximum(0, 1-u*u-v*v), z))
    n = unit(np.column_stack((.54*sign + u*.76, np.ones_like(u), .14 + v*.77)))
    idx = (np.arange(28)[:, None]*41 + np.arange(40)).ravel()
    section(p, n, np.column_stack((u, v)), lid_uv,
            p, idx[:, None]+[0, 1, 41, 41, 1, 42])

# Staggered mystacial follicles, a bent guard hair, brows and lynx tips.
paths = []
for sign in [-1, 1]:
    for i in range(32):
        if i < 19:
            x, z = sign*rng.uniform(1.1, 2.45), rng.uniform(20.3, 22.1)
            d = np.array([sign*rng.uniform(6, 12), rng.uniform(.6, 4), (i-10)*.34])
        elif i < 23:
            x, z = sign*rng.uniform(2.2, 3.4), rng.uniform(25.8, 26.5)
            d = np.array([sign*rng.uniform(2, 5), 1, rng.uniform(3, 6)])
        else:
            x, z = sign*rng.uniform(6.1, 6.7), rng.uniform(32, 33)
            d = np.array([sign*rng.uniform(.3, 2), -1, rng.uniform(2, 5)])
        hit = tree.ray_cast((x, 18, z), (0, -1, 0))[0]
        if hit is None:
            continue
        t = np.linspace(0, 1, 11)[:, None]
        paths.append(np.array(hit) + t*d + t*(1-t)*[0, 6, 3] -
                     np.maximum(t-.75, 0)*[0, 0, 6 if i == 4 else 0])
count = len(paths)
ribbons(np.array(paths), np.tile([0, 1, 0], (count, 1)), rng.uniform(.033, .057, count),
        rng.random((count, 2)), np.tile([0, 0, 1], (count, 1)))

with (stage / "Content" / "Cast" / "Duchess.bin").open("wb") as out:
    for vertices, indices in sections:
        print("Duchess", len(vertices), len(indices)//3)
        out.write(struct.pack("<ii", len(vertices), len(indices)))
        vertices.tofile(out)
        indices.tofile(out)
