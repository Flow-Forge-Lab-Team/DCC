"""Compare a restore with manifest.json, using only Blender's bundled Python.

    Blender -b --factory-startup -P check.py -- <out-dir> [--write]

Checks each GLB's SHA-256, the recipe statistics, and the decoded RGBA pixels
of the lineup renders. PNG files carry Cycles timing text, so their file bytes
differ between runs; their pixels must not. --write records a new manifest.
"""
import bpy, hashlib, json, sys
import numpy as np
from pathlib import Path

here = Path(__file__).resolve().parent
args = sys.argv[sys.argv.index('--') + 1:]
out = Path(args[0])


def pixels(f):
    img = bpy.data.images.load(str(f))
    px = np.empty(len(img.pixels), np.float32)
    img.pixels.foreach_get(px)
    data = np.rint(px * 255).astype(np.uint8).tobytes()
    return dict(size=list(img.size), rgba_sha256=hashlib.sha256(data).hexdigest())


found = dict(
    glb={f.name: hashlib.sha256(f.read_bytes()).hexdigest() for f in sorted(out.glob('*.glb'))},
    stats=json.loads((out / 'stats.json').read_text()),
    renders={f.name: pixels(f) for f in sorted(out.glob('lineup*.png'))},
    blender=bpy.app.version_string,
)
manifest = here / 'manifest.json'
if '--write' in args:
    manifest.write_text(json.dumps(found, indent=2) + '\n')
    print('Wrote', manifest.name)
    sys.exit(0)
want = json.loads(manifest.read_text())
bad = [k for k in ('glb', 'stats', 'renders') if found[k] != want[k]]
for k in bad:
    print('MISMATCH', k, json.dumps(found[k], indent=1))
if found['blender'] != want['blender']:
    print('Note: manifest made with Blender', want['blender'], 'not', found['blender'])
print('Restore matches manifest.json' if not bad else 'Restore differs from manifest.json')
sys.exit(1 if bad else 0)
