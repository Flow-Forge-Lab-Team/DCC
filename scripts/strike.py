import math
import sys
from pathlib import Path

import numpy as np
import torch
import torch.nn.functional as F
from PIL import Image

name, out = sys.argv[1], Path(sys.argv[2])
device = "cuda" if torch.cuda.is_available() else "mps" if torch.backends.mps.is_available() else "cpu"

X = Y = 256
Z = 128
WIDTH = 340.
H = WIDTH / X
CENTRE = 22.
SPAN = 1.15
FRAMES = 20
RATE = 60
STEPS = int(SPAN * RATE) + 1
VIEWS = 5
CELL = (480, 360)
PIVOT = (.5, .69)
UNITS = 320.
PITCH = math.radians(36)
GRAVITY = 640.
TIMES = [SPAN * (i / FRAMES) ** 1.55 + .012 for i in range(FRAMES)]

SPARKS = 260
SEED, SPEED, DUST, CHUNKS, BIAS = {"Strike": (3, 2300, 1.15, 96, .5), "Mace": (5, 1500, 1.7, 60, .15),
                                   "Greatsword": (7, 1700, .8, 70, .3), "Sword": (9, 0, 0, 0, 0)}[name]


def axis(n, low):
    return low + (torch.arange(n, device=device, dtype=torch.float32) + .5) * H


gz, gy, gx = torch.meshgrid(axis(Z, 0.), axis(Y, CENTRE - WIDTH / 2), axis(X, -WIDTH / 2), indexing="ij")


def norm(p):
    x, y, z = p.unbind(-1)
    return torch.stack([x / (WIDTH / 2), (y - CENTRE) / (WIDTH / 2), z / (Z * H / 2) - 1], -1)


def sample(volume, p, mode="bilinear"):
    return F.grid_sample(volume[None], norm(p)[None], mode=mode, padding_mode="border", align_corners=False)[0]


home = torch.stack([gx, gy, gz], -1)


def advect(field, wind, dt):
    way = wind.permute(1, 2, 3, 0) * dt
    first = sample(field, home - way)
    back = sample(first, home + way)
    high = F.max_pool3d(field[None], 3, 1, 1)[0]
    low = -F.max_pool3d(-field[None], 3, 1, 1)[0]
    better = first + .5 * (field - back)
    high = sample(high, home - way)
    low = sample(low, home - way)
    return torch.minimum(torch.maximum(better, low), high)


kz = torch.fft.fftfreq(2 * Z, H, device=device)[:, None, None] * 2 * math.pi
ky = torch.fft.fftfreq(Y, H, device=device)[None, :, None] * 2 * math.pi
kx = torch.fft.rfftfreq(X, H, device=device)[None, None, :] * 2 * math.pi
k2 = kx * kx + ky * ky + kz * kz
k2[0, 0, 0] = 1


def project(wind):
    mirror = torch.flip(wind, (1,))
    sign = torch.tensor([1., 1., -1.], device=device)[:, None, None, None]
    whole = torch.cat([wind, mirror * sign], 1)
    waves = torch.fft.rfftn(whole, dim=(1, 2, 3))
    along = (waves[0] * kx + waves[1] * ky + waves[2] * kz) / k2
    waves = waves - torch.stack([along * kx, along * ky, along * kz])
    return torch.fft.irfftn(waves, s=(2 * Z, Y, X), dim=(1, 2, 3))[:, :Z]


def slope(f, d):
    return (torch.roll(f, -1, d) - torch.roll(f, 1, d)) / (2 * H)


def curl(wind):
    u, v, w = wind
    return torch.stack([slope(w, 1) - slope(v, 0), slope(u, 0) - slope(w, 2), slope(v, 2) - slope(u, 1)])


def splat(volume, points, amounts, radius):
    reach = max(1, math.ceil(2 * radius / H))
    side = torch.arange(-reach, reach + 1, device=device)
    oz, oy, ox = [o.reshape(-1) for o in torch.meshgrid(side, side, side, indexing="ij")]
    ix = ((points[:, 0] + WIDTH / 2) / H).long()[:, None] + ox
    iy = ((points[:, 1] - CENTRE + WIDTH / 2) / H).long()[:, None] + oy
    iz = (points[:, 2] / H).long()[:, None] + oz
    inside = (ix >= 0) & (ix < X) & (iy >= 0) & (iy < Y) & (iz >= 0) & (iz < Z)
    dx = (ix + .5) * H - WIDTH / 2 - points[:, :1]
    dy = (iy + .5) * H - WIDTH / 2 + CENTRE - points[:, 1:2]
    dz = (iz + .5) * H - points[:, 2:3]
    weight = torch.exp(-(dx * dx + dy * dy + dz * dz) / (radius * radius)) * inside
    flat = (iz.clamp(0, Z - 1) * Y + iy.clamp(0, Y - 1)) * X + ix.clamp(0, X - 1)
    for channel in range(volume.shape[0]):
        volume[channel].view(-1).index_add_(0, flat.reshape(-1), (weight * amounts[:, channel:channel + 1]).reshape(-1))


def fly(rng, count, speeds, lifts, bias, drag, bounce, spread, height=2., toward=0., start=0.):
    turn = rng.vonmises(0, bias, count) + toward
    speed = speeds(count)
    lift = np.radians(lifts(count))
    velocity = np.stack([np.sin(turn) * np.cos(lift), np.cos(turn) * np.cos(lift), np.sin(lift)], -1) * speed[:, None]
    place = np.stack([np.sin(turn) * spread, np.cos(turn) * spread, np.full(count, height)], -1)
    place[:, :2] += rng.normal(0, 3, (count, 2)) + start
    track = np.empty((STEPS, count, 3), np.float32)
    pace = np.empty((STEPS, count, 3), np.float32)
    fine = 8
    for step in range(STEPS):
        track[step], pace[step] = place, velocity
        for _ in range(fine):
            dt = 1 / RATE / fine
            velocity *= np.exp(-(drag + .0011 * np.linalg.norm(velocity, axis=1)) * dt)[:, None]
            velocity[:, 2] -= GRAVITY * dt
            place = place + velocity * dt
            hit = (place[:, 2] < .6) & (velocity[:, 2] < 0)
            place[hit, 2] = .6
            velocity[hit, 2] *= -bounce * rng.uniform(.5, 1.2, hit.sum())
            velocity[hit, :2] *= .62
            velocity[hit, :2] += rng.normal(0, 26, (hit.sum(), 2))
    return track, pace


def sweep(part, start=.92, span=1.84):
    turn = start - span * part
    return 126 * np.sin(turn), 126 * np.cos(turn) - 97, turn


def sparks(rng):
    count = SPARKS
    if name == "Sword":
        track, _ = fly(rng, count, lambda n: rng.lognormal(math.log(760), .45, n),
                       lambda n: rng.normal(9, 7, n), 26, 2.2, .3, rng.uniform(-34, 30, count), 68)
        life = rng.lognormal(math.log(.2), .4, count).clip(.07, .6)
    elif name == "Mace":
        track, _ = fly(rng, count, lambda n: rng.lognormal(math.log(380), .4, n),
                       lambda n: rng.uniform(-10, 72, n), .1, 2.4, .3, 12, 30)
        life = rng.lognormal(math.log(.21), .4, count).clip(.07, .6)
    elif name == "Greatsword":
        part = np.sort(rng.uniform(0, 1, count))
        x, y, turn = sweep(part, 1.13, 1.85)
        track, _ = fly(rng, count, lambda n: rng.lognormal(math.log(560), .4, n),
                       lambda n: np.abs(rng.normal(10, 14, n)), 9, 1.7, .36, 0, 41 + 52 * part,
                       turn - 1.05, np.stack([x, y], -1))
        life = rng.lognormal(math.log(.27), .45, count).clip(.09, .9)
    else:
        track, _ = fly(rng, count, lambda n: rng.lognormal(math.log(610), .5, n),
                       lambda n: np.abs(rng.normal(8, 24, n)).clip(3, 78), 1.15, 1.5, .42, 9)
        life = rng.lognormal(math.log(.3), .5, count).clip(.09, 1.02)
    size = rng.lognormal(0, .4, count).clip(.45, 2.2)
    clock = np.arange(STEPS)[:, None] / RATE
    heat = np.clip(1 - clock / life, 0, 1) ** .8 * size
    return np.concatenate([track, heat[..., None].astype(np.float32)], -1)


def lights(cloud, clock):
    step = min(clock * RATE, STEPS - 1.001)
    low = int(step)
    now = cloud[low] + (cloud[low + 1] - cloud[low]) * (step - low)
    power = now[:, 3] ** 2
    turn = np.arctan2(now[:, 0], now[:, 1])
    found = []
    for sector in range(6):
        mine = (turn >= -math.pi + sector * math.pi / 3) & (turn < -math.pi + (sector + 1) * math.pi / 3)
        total = power[mine].sum()
        if total < .02:
            continue
        at = (now[mine, :3] * power[mine, None]).sum(0) / total
        found.append((*at[:2], max(5., at[2]), total / 30))
    flash = math.exp(-clock / .045)
    if flash > .01:
        found.append((0., 0., 9., 3.2 * flash))
    return found


def shine(dust, lamps):
    half = F.avg_pool3d(dust[None], 2)[0]
    z, y, x = half.shape[1:]
    p = torch.stack([F.avg_pool3d(g[None, None], 2)[0, 0] for g in (gx, gy, gz)], -1)
    direct = torch.zeros(1, z, y, x, device=device)
    wide = sum(F.interpolate(F.avg_pool3d(half[None], n), size=(z, y, x), mode="trilinear")[0] for n in (2, 4)) / 2
    for lx, ly, lz, power in lamps:
        lamp = torch.tensor([lx, ly, lz], device=device)
        way = lamp - p
        far = way.norm(dim=-1)
        thick = 0
        for i in range(28):
            thick = thick + sample(half, p + way * ((i + .5) / 28))[0]
        thick = thick * far / 28
        fall = 900 / (far * far + 420)
        direct[0] += power * fall * (torch.exp(-thick * .05) + .35 * torch.exp(-thick * .011))
    above = torch.flip(torch.cumsum(torch.flip(wide, (1,)), 1), (1,)) * 2 * H
    sky = torch.exp(-above * .022) * .75 + .25
    return torch.cat([direct, sky])


def render(dust, glow):
    pictures = []
    w, h = CELL
    scale = UNITS / w
    sy, sx = torch.meshgrid(torch.arange(h, device=device) + .5, torch.arange(w, device=device) + .5, indexing="ij")
    right = (sx - w * PIVOT[0]) * scale
    up = (h * PIVOT[1] - sy) * scale
    marks = 150
    reach = 300.
    for view in range(VIEWS):
        aim = math.pi * view / (VIEWS - 1)
        shade = torch.zeros(2, h, w, device=device)
        clear = torch.ones(h, w, device=device)
        for i in range(marks):
            t = reach * (.5 - (i + .5) / marks)
            ground = up * math.sin(PITCH) - t * math.cos(PITCH)
            height = up * math.cos(PITCH) + t * math.sin(PITCH)
            away = ground
            forward = right * math.sin(aim) - away * math.cos(aim)
            side = right * math.cos(aim) + away * math.sin(aim)
            p = torch.stack([side, forward, height], -1)[None]
            d = sample(dust, p)[0, 0]
            inside = (height > 0) & (height < Z * H) & (side.abs() < WIDTH / 2) & ((forward - CENTRE).abs() < WIDTH / 2)
            thick = d * inside * reach / marks * .045
            soak = 1 - torch.exp(-thick)
            shade += clear * soak * sample(glow, p)[:, 0]
            clear = clear * (1 - soak)
        pictures.append(torch.cat([1 - clear[None], shade]).cpu().numpy())
    return np.stack(pictures)


def simulate():
    rng = np.random.default_rng(SEED)
    torch.manual_seed(SEED)
    cloud = sparks(rng)
    count = CHUNKS
    rocks, pace = fly(rng, count, lambda n: rng.uniform(.3, 1, n) * min(900, SPEED * .55),
                      lambda n: rng.uniform(16, 66, n), .9, .5, .3, 14)
    if name == "Greatsword":
        x, y, turn = sweep(rng.uniform(0, 1, count))
        rocks, pace = fly(rng, count, lambda n: rng.uniform(.3, 1, n) * 620, lambda n: rng.uniform(4, 34, n),
                          7, .5, .3, 0, 8, turn - 1.05, np.stack([x, y], -1))
    load = rng.uniform(.4, 1.5, count)

    turn = torch.atan2(gx, gy)
    radius = torch.hypot(gx, gy)
    ridges = sum(math.exp(-n / 26) * torch.cos(n * turn + rng.uniform(0, 2 * math.pi)) * rng.normal()
                 for n in range(2, 60)) * .3
    lobes = (1 + BIAS * torch.cos(turn)) * torch.exp(ridges - .25)
    press = torch.exp(-((radius - 21) / 8) ** 2) * torch.exp(-(gz / 5) ** 2)
    if name == "Mace":
        press = torch.exp(-((torch.hypot(radius, gz - 24) - 15) / 7) ** 2)
    wind = torch.zeros(3, Z, Y, X, device=device)
    dust = torch.zeros(1, Z, Y, X, device=device)
    grain = sum(weight * F.interpolate(torch.rand(1, 1, int(Z * H / cell) + 2, int(WIDTH / cell), int(WIDTH / cell), device=device),
                                       size=(Z, Y, X), mode="trilinear")[0, 0] for cell, weight in ((13., .5), (6., .3), (3.4, .2)))
    noise = ((grain - .36) * 3.4).clamp(0, 2)
    eddy = torch.stack([sum(weight * F.interpolate(torch.randn(1, 1, int(Z * H / cell) + 2, int(WIDTH / cell), int(WIDTH / cell), device=device),
                                                  size=(Z, Y, X), mode="trilinear")[0, 0] for cell, weight in ((22., 1.), (9., .8)))
                        for _ in range(3)])
    out_x, out_y = gx / (radius + 1e-3), gy / (radius + 1e-3)

    clock, frame, pictures = 0., 0, []
    while frame < FRAMES:
        fast = max(120., float(wind.abs().amax()))
        dt = min(.012, 2.6 * H / fast, TIMES[frame] - clock + 1e-6)
        if name == "Greatsword" and clock < .075:
            x, y, turn = sweep(min(1, clock / .07))
            press = torch.exp(-((gx - x) ** 2 + (gy - y) ** 2) / 15 ** 2 - ((gz - 14) / 12) ** 2)
            out_x, out_y = math.sin(turn - 1.05), math.cos(turn - 1.05)
            push = SPEED * 26 * dt
            wind += push * press * torch.stack([out_x * torch.ones_like(gx), out_y * torch.ones_like(gx), .1 * torch.ones_like(gx)])
            wind += eddy * press * push * .4
            dust[0] += 150 * DUST * press * noise * dt
        elif clock < .055:
            push = SPEED * 34 * math.exp(-clock / .018) * dt
            wind[0] += push * press * lobes * out_x
            wind[1] += push * press * lobes * out_y
            wind[2] += push * press * lobes * .2
            wind += eddy * press * push * .5
            dust[0] += 330 * DUST * press * lobes * noise * math.exp(-clock / .02) * dt
        if clock < .3:
            step = min(clock * RATE, STEPS - 2)
            low, part = int(step), step - int(step)
            at = torch.tensor(rocks[low] * (1 - part) + rocks[low + 1] * part, device=device)
            going = torch.tensor(pace[low], device=device)
            fade = torch.tensor(load, device=device, dtype=torch.float32)[:, None] * math.exp(-clock / .11)
            splat(dust, at, 60 * DUST * fade * dt * 2.4, 2.9)
            splat(wind, at, going * fade * dt * 11, 4.2)
        spin = curl(wind)
        strength = spin.norm(dim=0)
        lean = torch.stack([slope(strength, 2), slope(strength, 1), slope(strength, 0)])
        lean = lean / (lean.norm(dim=0) + 1e-4)
        wind += dt * 11 * 1.33 * torch.linalg.cross(lean, spin, dim=0)
        wind[2] += dt * dust[0].clamp(max=3) * 22 * math.exp(-clock / .5)
        wind *= math.exp(-.8 * dt)
        wind[:2, 0] *= math.exp(-9 * dt)
        wind = project(wind)
        dust = advect(dust, wind, dt) * math.exp(-.75 * dt)
        dust = dust * (1 - dt * 1.4 * torch.exp(-dust * 6))
        wind = advect(wind, wind, dt)
        clock += dt
        if clock >= TIMES[frame] - 1e-5:
            pictures.append(render(dust, shine(dust, lights(cloud, clock))))
            frame += 1
    return np.stack(pictures, 1), cloud


def paint(pictures):
    w, h = 320, 240
    sheet = np.zeros((10 * h, 10 * w, 4), np.uint8)
    limit = np.percentile(pictures[:, :, 1], 99.98)
    rim = np.minimum.outer(np.minimum(np.arange(h), np.arange(h)[::-1]), np.minimum(np.arange(w), np.arange(w)[::-1]))
    edge = 1 if name == "Strike" else np.clip(rim / 22, 0, 1)
    for view in range(VIEWS):
        for frame in range(FRAMES):
            solid, glow, sky = pictures[view, frame]
            hot = 1 - np.exp(-np.minimum(glow, limit) * .22)
            fire = np.stack([hot ** .8, .47 * hot ** 1.2 + .17 * hot ** 4, .1 * hot ** 1.9 + .2 * hot ** 6], -1)
            colour = fire * np.array([1.15, 1.127, 1.035]) + sky[..., None] * np.array([.36, .325, .31])
            colour = colour / np.maximum(solid, .02)[..., None]
            colour /= np.maximum(1, colour.max(-1, keepdims=True))
            colour = np.where(colour <= .0031308, colour * 12.92, 1.055 * colour ** (1 / 2.4) - .055)
            alpha = np.clip(solid * 1.1, 0, .94)
            cell = np.dstack([colour * alpha[..., None], alpha]).astype(np.float32)
            cell = np.stack([np.asarray(Image.fromarray(cell[..., i]).resize((w, h), Image.LANCZOS))
                             for i in range(4)], -1).clip(0, 1)
            cell[..., :3] /= np.maximum(cell[..., 3:], 1 / 255)
            cell[..., 3] *= np.clip((1 - frame / FRAMES) * 3, 0, 1) * edge
            top, left = (2 * view + frame // 10) * h, frame % 10 * w
            sheet[top:top + h, left:left + w] = (cell.clip(0, 1) * 255 + .5).astype(np.uint8)
    return sheet


if name == "Sword":
    cloud = sparks(np.random.default_rng(SEED))
else:
    pictures, cloud = simulate()
    Image.fromarray(paint(pictures)).save(out / f"{name}.png", optimize=True)
cloud.astype("<f2").tofile(out / f"{name}.bin")
