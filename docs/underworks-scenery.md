# Underworks scenery study

**Study only. Hold all three props out of the game.** Keep the modeled rubble and elbow as references. **Revise the modeled scrap** where its washers meet. Reject all three TRELLIS meshes for game use. Even the rubble, the best match at the game camera, needs its outline and floor contact rebuilt. Starting from these editable originals, generation saved no modeling step. This small study does not measure the time to build a prop from concept art.

The [starter props](underworks-props.md) use the same game camera. No assets entered Unreal. Import, collision, materials, gameplay and the encounter schedule are unchanged.

## Look and scale

Open `Comparison.html` in the external `underworks-scenery/flo-5253` evidence folder. The first image, `walkway.png`, shows the modeled options in Blender under amber light against dark green growth. The rubble, elbow and scrap sit left to right behind a striped edge. At 50° looking north the edge stays visible across the frame, with a clear strip of paving in front. This is a visual placement check.

| Blender control | Width × depth × height in metres | Triangles | Floor at Z = 0 |
| --- | --- | ---: | --- |
| Rubble | 1.233 × 0.896 × 0.599 | 1,448 | Flat stone bases, small loose chips and broken brick |
| Broken elbow | 0.944 × 0.806 × 0.480 | 5,684 | A ten-bolt flange and a foot under the torn end |
| Industrial scrap | 1.085 × 0.717 × 0.404 | 4,152 | Two lower beams support a crossed beam, gear and washers |

The originals use procedural geometry and vertex colors. Rubble and pipe each consist of closed parts after welding. The scrap control has no boundary edges, but welding the two washer interfaces produces 192 edges shared by more than two faces. Keep the original as the benchmark. Separate the washers or model the stack as one stepped ring before using it as a single welded mesh.

## Visual review against the packaged opening

**The modeled controls fail the style review independently of mesh accuracy.** The local `Gameplay.png` sheet pairs native crops from the [packaged opening](night.md) at 1920 × 1080 with the offline Blender scene. Its 5.12 m width fills 677 px at the [Sump gameplay scale](underworks-props.md#look-and-scale) of 132.25 px/m. The references stayed local.

- [Lift](night/Lift.png) is the closest comparison. The elbow and gear read clearly at this size. Next to the winch, their orange paint looks new and their highlights too even. Break up the flange and beam edges with worn paint, exposed metal and dark grime around the fasteners.
- [Home](night/Home.png) gives the small parts in the gear tray distinct brass edges and deep shadows. The scrap stack lacks that separation. Strengthen contact shadows under the beams and the pipe foot.
- [Tree](night/Tree.png) shows broken stone edges and cool, varied shadows. The rubble reads as broad clean facets and the paving as a regular grid. Add painted variation to the stone and carry cool shadows across the floor, preserving the amber light, bronze and deep greens.

## Image-to-mesh comparison

Each fresh input was an orthographic 1024 × 1024 transparent PNG at 25° yaw and elevation, stripped of metadata. TRELLIS-image-large ran once per input with seed 42. Locally, `fit.py` tried 24 starting rotations and selected the lowest mean two-way surface distance. One rotation, translation and uniform scale per prediction apply to all views. Having a known control helps the fit. The scores depend on that alignment.

In the offline sheet, inspect the control, full prediction and reimported reduction side by side. The front and clay rows pair the two full meshes. Cameras match within each row. Rear is 180° yaw at 15° elevation. Clay removes the material colors to show geometry. Silhouette intersection over union (IoU) uses alpha ≥ 128 at 640 × 640. The [static prop checklist](prop-pipeline.md#9-reject-or-keep) requires at least 85% at both game and rear views.

| Seed 42 vs. control | Rubble | Elbow | Scrap |
| --- | ---: | ---: | ---: |
| Game 50° / rear IoU | 81.1 / 82.3% | 78.8 / 81.2% | 80.5 / 81.7% |
| Lowest point relative to floor | −16.3 mm | +14.5 mm | −38.8 mm |
| Estimated base tilt | 1.53° | 1.53° | 2.73° |
| Raw triangles | 891,810 | 681,686 | 624,340 |
| Raw connected parts | 27 | 23 | 26 |
| Raw boundary / non-manifold edges¹ | 8 / 4 | 62 / 0 | 0 / 0 |
| Simplified triangles / boundary edges | 9,981 / 57 | 9,998 / 38 | 9,997 / 9 |
| Simplified vs. full IoU, game / rear | 99.72 / 99.70% | 99.83 / 99.80% | 99.71 / 99.79% |
| Simplified vs. full game RGB error | 9.71 | 12.04 | 18.14 |
| Inference seconds / peak MiB | 15.86 / 10,296 | 17.63 / 11,077 | 13.56 / 10,225 |

¹ Counts after welding positions to six decimal places, with one face or more than two faces per edge respectively. Blender warned about invalid geometry on all three reduced exports. The table uses the GLBs read back from disk. Tilt fits a plane through the lowest 12 mm of vertices. It estimates the slope of the contact region on uneven shapes. Signed heights are before any floor correction.

- **Rubble — reject.** The main peak survives, but the rear loses the long brick ledge and the side spreads out. The fitted pile sinks through the paving. Four raw triangles degenerate after welding. The reduction softens the stone facets and blurs the brick into its neighbors.
- **Elbow — reject.** The two intended mouths become a tee with a third outlet on the left. The right view sees daylight through it, even after reduction. A ray from the front rim along the control bore hits a surface after 16 cm instead of 59 cm. From the nominal broken end the corresponding distance grows from 65 to 78 cm. These centerline samples measure local depth only. The fitted foot floats. Reduction retains the extra branch and smears the flange bolts.
- **Scrap — reject.** The rear reveals a bowed beam and displaced offcuts. The base sinks deepest and exceeds the 2° tilt limit. Only this raw mesh is closed. Its reduction opens nine boundary edges and loses the color bands on the washers.

All reductions meet the 10,000-triangle budget and the 99% game IoU target against their full predictions. None is closed. Mean absolute RGB error over shared opaque pixels in the relit game views exceeds the target of 2 on an 8-bit scale. This measures the vertex-color reduction, with no texture bake. A bake cannot repair the failed silhouettes or topology.

## Compute and rights

On 2026-12-15 UTC, one named Colab L4 received only the stripped PNGs and experiment code. The controls, project art, repository files and credentials stayed local. No purchase, new grant or Drive mount. The run used the [pipeline's pinned revisions and patches](prop-pipeline.md#models-code-and-licenses) for TRELLIS and its weights (MIT), DINOv2 and FlexiCubes (Apache 2.0). Those licenses cover the software and models. Generated meshes remain comparison evidence. The three modeled controls and scene are original project work with no third-party art.

Inference times cover synchronized pipeline calls, excluding setup, export and transfer. Status polling lost connections, but detached inference completed. A direct download from the same session recovered the archive. All six input and output hashes matched the runtime record.

The account showed 359.61 units, 1.32 units/hour and one other assignment before allocation. After creation only the L4 was listed at 2.73 units/hour. The exit trap stopped it by name and a second inventory confirmed no active sessions. The account then showed 359.50 units and 0.00/hour. At 2.73/hour the 174 seconds from creation confirmation to shutdown cost about **0.13 units**, or **0.18** counting all 236 seconds from the request. The shared balance change cannot isolate this run.

## Recovery

Use the external DCC artifact folder `underworks-scenery/flo-5253` or its independent SamsungDev backup `Backups/dev/DCC/underworks-scenery/flo-5253-v1`. Only this report is in Git. For a later model comparison reuse the exact input bytes, `controls/`, `42/*-raw.glb`, `42/fit.json`, `42/metrics.json` and `results.json`. The latter records per-prop seconds, peak memory, versions and runtime hashes.

| File | SHA-256 |
| --- | --- |
| `controls/rubble.glb` | `d59aaa26177f43b7a11a825a47cd174ace2843482b3bb7a279f911b214846ced` |
| `rubble.png` | `4524cc7662be3fca36326fb729a6a04d70f57876de23d7be6196d9156e94a792` |
| `42/rubble-raw.glb` | `29d09497e90d4e6aa03e03cea0619b4acad95913e594ae6dbe6133b69922ea7c` |
| `controls/pipe.glb` | `33a99ee8d1d2b419e0fd23e207fed46230c2815ca66c0664e4d8fd931e7c6bb9` |
| `pipe.png` | `e5979ee78d735f9073aea2af960d0a45efe48ae8b8061a28181aa152f7d1a898` |
| `42/pipe-raw.glb` | `94db8b99c860ee49281e2039ad626137a05e5169bfbff6d1f49365bc01b6743a` |
| `controls/scrap.glb` | `346407cd6029508e820a44585edea484c29bdf9dd3b3bda3eea184d5001851f0` |
| `scrap.png` | `9b441add320b52faf47a61d1da9f0b651486be6b011ed166d41f9cc40f8283cd` |
| `42/scrap-raw.glb` | `f90193a6a12345e0796a10181a9f75b3dc39d9249583be6659858ee8c42c660e` |

`SHA256SUMS` covers 99 files. Its own SHA-256 is `1f422734c7c5eda2e8dd1bebdb364f5a843a90323cdf8e8025306dd506124e03`. Both copies verified. Open `Comparison.html` offline to inspect the meshes and `Gameplay.png` for the separate style check.

For a clean rebuild, follow the artifact README with Blender 5.2.1 LTS and its pinned Python 3.12 environment. Run `bash restore.sh` under the documented network restriction with fresh scratch space. It checks the manifest and rebuilds the comparison from the recipes, raw meshes and inference record. On 2026-12-15 UTC a network-disabled restore from independent storage matched the three control GLBs and inputs byte for byte, the fits, reduction counts, metrics, HTML and all 52 decoded images including the walkway. See `restore-proof.txt`. Pixel equality is verified on this Mac only. The separate style sheet is retained under checksum and can be recomposed locally with `style.py` and the three packaged frames.
