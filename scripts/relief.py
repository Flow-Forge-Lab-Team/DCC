import sys
from math import radians, tan
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, median_filter, zoom

RANGE = 2400

painting, depth, folder, elevation = sys.argv[1:]
name = Path(painting).stem
art = np.asarray(Image.open(painting).convert("RGB")).astype(np.float32) / 255
height, width = art.shape[:2]
raw = np.load(depth).astype(np.float32)
raw = zoom(median_filter(raw, 3), (height / raw.shape[0], width / raw.shape[1]), order=1)

rows, columns = np.mgrid[0:height, 0:width].astype(np.float32)
floor = (slice(int(height * .52), int(height * .86)), slice(int(width * .3), int(width * .7)))
basis = np.stack([np.ones_like(rows[floor]), columns[floor], -rows[floor]], -1).reshape(-1, 3)
kept = np.ones(len(basis), bool)
target = raw[floor].ravel()
for _ in range(6):
    fit = np.linalg.lstsq(basis[kept], target[kept], rcond=None)[0]
    error = np.abs(basis @ fit - target)
    kept = error < 2 * np.median(error)
scale = 1 / tan(radians(float(elevation))) / fit[2]
relief = (raw - np.median(raw[floor])) * scale
far = RANGE * .3
room = RANGE / 2 - far
shallow = np.where(relief > far, far + room * (1 - np.exp(-(relief - far) / room)), relief).clip(-RANGE / 2)
print(name, "side slope", round(float(fit[1] * scale), 3), "floor residual",
      round(float(np.median(error[kept]) * scale), 2), "cm, depth", shallow.min().round(), shallow.max().round())

luma = art @ np.array([.2126, .7152, .0722], np.float32)
smooth = gaussian_filter(relief, 2.2)
dx, dy = np.gradient(smooth, axis=1), np.gradient(smooth, axis=0)
steep = np.hypot(dx, dy)
limit = np.minimum(1, 2.2 / np.maximum(steep, 1e-3))
grain = sum(weight * (gaussian_filter(luma, size) - gaussian_filter(luma, 4 * size))
            for size, weight in ((.8, 5), (2, 7)))
grain = np.clip(grain, -1.1, 1.1)

low, high = art.min(-1), art.max(-1)
nx = dx * limit - np.gradient(grain, axis=1)
ny = -dy * limit + np.gradient(grain, axis=0)
length = np.sqrt(nx * nx + ny * ny + 1)

local = luma - gaussian_filter(luma, 9)
warm = np.clip((art[..., 0] - art[..., 2]) * 1.8, 0, 1) * np.clip((high - low) * 1.6, 0, 1)
rough = .56 - 1.1 * np.clip(local, 0, .25) - .16 * warm + .5 * np.clip(low - .45, 0, .4)
rough = np.clip(gaussian_filter(rough, .7), .2, .9)

surface = np.stack([nx / length * .5 + .5, ny / length * .5 + .5, rough], -1)
Path(folder).mkdir(parents=True, exist_ok=True)
Image.fromarray((surface * 255 + .5).astype(np.uint8)).save(f"{folder}/{name}Surface.png", optimize=True)
half = zoom(gaussian_filter(shallow, .8), .5, order=1)
Image.fromarray(((half / RANGE + .5) * 65535).astype(np.uint16)).save(f"{folder}/{name}Depth.png")
