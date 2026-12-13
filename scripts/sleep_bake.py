"""Bake the two extreme poses in Blender centimetres, then swap X/Y for Unreal."""
import shutil
import struct
from pathlib import Path

import bpy
import numpy as np
from mathutils.bvhtree import BVHTree


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-8)


def smooth(lo, hi, x):
    t = np.clip((x-lo)/(hi-lo), 0, 1)
    return t*t*(3-2*t)


def normals(p, tri):
    a, b, c = p[tri].transpose(1, 0, 2)
    area = np.cross(b-a, c-a)
    n = np.zeros_like(p)
    for col in tri.T:
        np.add.at(n, col, area)
    return unit(n)


def write(out, p, n, uv, detail, weight, triangles):
    data = np.column_stack((p[:, [1, 0, 2]], n[:, [1, 0, 2]], uv, detail, weight)).astype('<f4')
    index = np.asarray(triangles, dtype='<i4').ravel()
    assert data.shape[1] == 11 and np.isfinite(data).all() and index.max() < len(data)
    print("Jack", len(data), len(index)//3)
    out.write(struct.pack("<ii", len(data), len(index)))
    data.tofile(out)
    index.tofile(out)


def throw(out, hands, tips):
    # Grid pitch near the hands is 3 mm. Continue the same cloth down the front rail.
    u, v = np.meshgrid(np.r_[np.linspace(-167, -95, 241), -94:-16],
                       np.r_[np.linspace(0, 54, 181), 55:136])
    x = u + 3*np.sin(v*.086)*smooth(36, 66, abs(u+107))
    y = -87-np.minimum(v, 60) + 3*np.sin(.11*u+.04*v)*smooth(52, 95, v)
    ridge = np.exp(-((x+83)/24)**2-((v-36)/27)**2)
    fold = (2.6+1.8*np.sin(.12*v+.08*u))*np.sin(.27*u+.08*v+ridge*2)
    fold += 1.3*np.sin(.51*u-.105*v+ridge*3)+.49*np.sin(.98*u+.31*v)
    z = -32+19*ridge + fold - 11*smooth(-72, -31, u)
    z -= 11*smooth(16, 37, -u-129) + .83*np.maximum(v-58, 0)
    # Fit a smooth lower envelope to the underside of the palms, pads and thumbs.
    # A soft shoulder around the print lets the uncompressed wool rise between digits.
    patch = (slice(0, 181), slice(0, 240))
    xx, yy = x[patch], y[patch]
    imprint = np.full(xx.shape, 100.)
    for a, b, h in hands:
        i, j = round((-87-b)/.3), round((167+a)/.3)
        area = np.s_[max(i-18, 0):i+19, max(j-18, 0):j+19]
        r2 = (xx[area]-a)**2+(yy[area]-b)**2
        imprint[area] = np.minimum(imprint[area], h+.015+.215*r2)
    seat = -18.85+.045*(xx+129)+.205*(yy+116)
    zone = smooth(29, 18, abs(xx+129))*smooth(24, 12, abs(yy+119))
    z[patch] += zone*(seat-z[patch]+.27*fold[patch])
    # Keep cloth clear of the bent knees, then spill down in front of the feet.
    support = -26.0-.003*(x+91)**2-.013*(v-34)**2
    z += np.logaddexp(0, support-z)*smooth(65, 54, v)
    z[patch] = np.minimum(z[patch], imprint)
    for _ in range(12):
        z[1:-1, 1:-1] = (4*z[1:-1, 1:-1]+z[2:, 1:-1]+z[:-2, 1:-1]+z[1:-1, 2:]+z[1:-1, :-2])/8
    # Curl the free edges into the seat and round over the shins.
    z -= 13*smooth(65, 75, abs(u+92)) + 6*smooth(10, 0, v)
    y -= 6*np.sin(np.clip(v-60, 0, 16)*.096)
    y += fold*smooth(46, 65, v)
    p = np.stack((x, y, z), -1).reshape(-1, 3)
    rows, cols = u.shape
    idx = (np.arange(rows-1)[:, None]*cols + np.arange(cols-1)).ravel()
    tri = (idx[:, None]+[0, cols, 1, cols, cols+1, 1]).reshape(-1, 3)
    # Verify each distal pad against the final triangles, including smoothing
    # and folds. Measure vertical clearance from below, in centimetres.
    tree = BVHTree.FromPolygons(p, tri, all_triangles=True)
    assert len(tips) == 10
    for label, tip in tips.items():
        gaps = np.array([h-tree.ray_cast((a, b, -120), (0, 0, 1))[0].z for a, b, h in tip])
        count = (abs(gaps) < .25).sum()
        print(label, "minimum gap (cm)", round(gaps.min(), 3), "contact samples", count)
        assert -.2 < gaps.min() < .15 and count > 15
    write(out, p, normals(p, tri), np.zeros((len(p), 2)), np.zeros((len(p), 2)),
          np.zeros(len(p)), tri)


def groom(out, rest, posed, tri, head):
    # Sample the posed scalp, brow and jaw by area. Sweep wavy, tapering locks
    # along the temple, with shorter individual filaments at the beard line.
    rng = np.random.default_rng(216)
    n = normals(posed, tri)
    a, b, c = posed[tri].transpose(1, 0, 2)
    area = np.linalg.norm(np.cross(b-a, c-a), axis=1)*head
    face = tri[rng.choice(len(tri), 50000, p=area/area.sum())]
    w = rng.dirichlet([1, 1, 1], len(face))[:, :, None]
    x, y, z = (rest[face]*w).sum(1).T
    line = 89.0-.57*np.cos(x*1.54)-5*smooth(5, 8, abs(x))-12*smooth(-11, -1, y)
    line += rng.normal(0,.68,len(z))
    scalp = (z > line) & ((z > 85) | (y > -4) | (abs(x) > 7.7))
    brow = (abs(z-85.1+.13*(abs(x)-3.5)**2) < .72) & (abs(x)>1) & (abs(x)<6.1) & (y < -12)
    beard = (z < 77.2+.10*x*x) & (z > 69) & (y < -7) & (z < 81)
    beard &= ((abs(z-75) > 1.02) | (abs(x) > 2.85)) & ((abs(x) > 3) | (y < -14))
    keep = (scalp | brow | beard) & (y > -20)
    root = (posed[face]*w).sum(1)[keep]
    normal = unit((n[face]*w).sum(1)[keep])
    count = len(root)
    wave = np.sin(x[keep]*.93+y[keep]*1.2)
    axis = np.stack((.65*wave+.31, .59+.43*wave, np.full(count, -1.)), axis=1)
    fringe = scalp[keep] & (y[keep] < -11)
    axis[fringe, 1] = -1.3
    axis[fringe, 0] = 1.7+1.46*wave[fringe]
    axis[brow[keep]] = np.stack((np.sign(x[brow]), wave[brow[keep]]*.13, -.5*np.sign(x[brow])), 1)
    flow = unit(axis-normal*(axis*normal).sum(1, keepdims=True)+rng.normal(0,.16,normal.shape))
    side = unit(np.cross(normal,flow))
    t = np.linspace(0, 1, 7)[None, :, None]
    length = np.where(scalp[keep], rng.uniform(3.3, 7.4, count),
                      np.where(brow[keep], .73, rng.uniform(.15,.4,count)))
    lift = .08*t+.34*np.sin(t*3.28)
    lift = np.where(scalp[keep, None, None], lift, .22*t)
    path = root[:, None]+length[:, None, None]*(
        flow[:, None]*t + normal[:, None]*lift + side[:, None]*.27*np.sin(6*t+.3*np.sin(6*t))*wave[:, None, None])
    width = np.where(scalp[keep], rng.uniform(.018, .11, count), .022)
    strip = (side*width[:, None])[:, None]*(1-.96*t)
    p = np.stack((path-strip, path+strip), 2).reshape(-1, 3)
    idx = (np.arange(count)[:, None]*14+np.arange(0, 12, 2)).ravel()
    uv = np.tile(np.stack((np.tile([0, 1], 7), np.repeat(t.ravel(), 2)), 1), (count, 1))
    details = np.stack((rng.random(count), scalp[keep]), 1)
    write(out, p, normal.repeat(14, 0), uv, details.repeat(14, 0),
          np.zeros(len(p)), idx[:, None]+[0, 1, 2, 2, 1, 3])


def bake(body, scene, output):
    # Carry rest positions through subdivision to cut the cloth before posing.
    attr = body.data.attributes.new("RestCM", "FLOAT_VECTOR", "POINT")
    for slot, vertex in zip(attr.data, body.data.vertices):
        slot.vector = vertex.co*100
    body.modifiers.new("Surface", 'SUBSURF').levels = 1

    def sample(frame):
        scene.frame_set(frame)
        obj = body.evaluated_get(bpy.context.evaluated_depsgraph_get())
        return obj.data, np.array([(obj.matrix_world @ v.co)[:] for v in obj.data.vertices])*100

    _, inhale = sample(47)
    mesh, p = sample(1)
    delta = inhale-p
    rest = np.array([a.vector[:] for a in mesh.attributes["RestCM"].data])
    mesh.calc_loop_triangles()
    tri = np.array([f.vertices[:] for f in mesh.loop_triangles])
    loops = np.array([f.loops[:] for f in mesh.loop_triangles])
    uv = np.array([a.uv[:] for a in mesh.uv_layers.active.data])
    uv[:, 1] = 1-uv[:, 1]
    x, y, z = rest.T
    cuff = np.minimum(abs(x)-39, .47*abs(x)-.65*y-.60*z-24)
    neck = z-63-.026*x*x-.26*y
    head = neck[tri].mean(1)>0
    hand = cuff[tri].mean(1)>0
    skin = head | hand
    boundary = np.intersect1d(tri[skin], tri[~skin])
    # Smooth the actual neckline and wrist loops, then stitch the openings
    # to the skin. The cuffs turn under at the last ring.
    links = np.concatenate([tri[:, [k, (k+1)%3]] for k in range(3)])
    rim = links[np.isin(links, boundary).all(axis=1)]

    def relax(points, edges, steps, weight):
        a, b = edges.T
        count = np.bincount(a, minlength=len(points)).clip(1)
        active = np.unique(a)
        for _ in range(steps):
            avg = np.stack([np.bincount(a, points[b, i], minlength=len(points))/count
                            for i in range(3)], 1)
            points[active] += weight*(avg[active]-points[active])

    relax(p, rim, 5, .42)
    arm = abs(x) > 21
    # Rib and cuff bands, gathered fabric and shallow compression at the elbow.
    phase = np.where(arm, cuff, z)+1.1*np.sin(.5*x+.33*y+.17*z)
    fold = .42*np.sin(phase*1.06)+.19*np.sin(phase*2.3+.66*x)
    edge = np.maximum(cuff, neck)
    thickness = (1.34+fold)*smooth(0,-5,edge)+.38+.48*smooth(-5,-4.7,edge)
    cloth = p+normals(p,tri)*thickness[:, None]
    relax(cloth, links, 5, .45)
    cloth[boundary] = p[boundary]
    delta[boundary] = 0
    assert .45 < np.linalg.norm(delta, axis=1).max() < .7
    assert np.linalg.norm(delta[tri[hand]], axis=2).max() < .001
    # Use the weighted anatomy to place short nail beds and knuckle folds.
    # Store their masks in the hand region of the face-coordinate channel.
    groups = {g.index: g.name for g in body.vertex_groups if g.name.startswith("finger")}
    digits = {name: [] for name in groups.values()}
    for i in np.unique(tri[hand]):
        for g in mesh.vertices[i].groups:
            if g.weight > .5 and g.group in groups:
                digits[groups[g.group]].append(i)
    tips = {}
    detail = rest[:, [0, 2]].copy()
    detail[np.unique(tri[hand])] = (100, 0)
    for name, ids in digits.items():
        if "-3." not in name:
            continue
        digit = int(name[6])
        proximal, middle, distal = [digits[name.replace("-3.", f"-{j}.")] for j in (1, 2, 3)]
        a, b, c = [p[part].mean(0) for part in (proximal, middle, distal)]
        axis = unit(c-b)
        lateral = unit(np.cross(axis, [0, 0, 1]))
        up = np.cross(lateral, axis)
        local = p[distal]-c
        size = .82 if digit == 5 else 1.
        nail = np.hypot((local @ axis-.28)/(.84*size), (local @ lateral)/(.61*size))
        detail[distal, 0] += smooth(1.31, .71, nail)*smooth(.24, .54, local @ up)
        ids = proximal+middle+distal
        crease = np.minimum(abs((p[ids]-(a+b)/2) @ axis), abs((p[ids]-(b+c)/2) @ axis))
        detail[ids, 1] = smooth(.63, 0, crease)*smooth(-.1, .31, (p[ids]-b) @ up)
        tips[name] = p[distal]
    with (output/"Content/Cast/Jack.bin").open("wb") as out:
        i = tri[skin].ravel()
        write(out, p[i], normals(p,tri)[i], uv[loops[skin].ravel()],
              detail[i], np.zeros(len(i)), np.arange(len(i)))
        # The trouser legs disappear beneath the opaque throw at the knees.
        i = tri[~skin & (z[tri].mean(1)>-27)].ravel()
        knit = np.stack((x+.42*np.maximum(0,y+6), z+.39*y), 1)
        write(out, cloth[i], normals(cloth,tri)[i], knit[i],
              delta[i][:, [1, 0]], delta[i, 2], np.arange(len(i)))
        groom(out, rest, p, tri, head)
        throw(out, p[np.unique(tri[hand])], tips)
    shutil.copyfile(Path(__file__).resolve().parents[1]/"Art/Characters/Complexion.jpg",
                    output/"Apartment/Complexion.jpg")
