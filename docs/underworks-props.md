# Underworks starter props

Three original static props for dungeon dressing: an oak barrel, a slatted crate and a caged floor lantern. A [Blender recipe](../Art/Underworks/Props/props.py) builds each prop from code, so the repository holds the source rather than a binary. None of them is in the game. No room, level, runtime code or package changes. A prop still needs its own import, collision, material review and packaged check before it can be placed.

![The three props at the Sump's 50-degree camera with a 1.8 m reference post](underworks-props/Lineup.png)

## Look and scale

The props take the Underworks palette from the [Sump painting](../Art/Rescue/Sump.png) and its [cutouts](../Art/Rescue/Works.png): aged brass, red-oxide enamel like the pipes, blackened iron, dark oak and amber light. A damp green-black film darkens every part near the floor. Each prop has its own silhouette and hue:

- **Barrel**: a round bulging silhouette in warm dark oak. Black iron hoops sit at the ends and red enamel hoops at the quarters. It has a brass spigot and a bung.
- **Crate**: a low square silhouette in weathered grey-brown pine. It has open slat gaps, a diagonal brace, rope handles, skids and iron corner straps. It has no lock, curved lid or brass bands, so it does not read as the Sump's reward chest.
- **Lantern**: tall and narrow, with a glowing amber globe in a six-bar iron cage. It stands on an octagonal plinth, with a red valve knob, a brass hood and a carry hoop.

The lineup uses the Sump's camera: orthographic, 50° elevation, looking straight north. In the room, 1 cm is 1.152 floor units (the pose atlas's 1.28 px/cm × `PlayerScale` 0.9). On a 1920 × 1080 screen at zoom 1, one floor unit is 1.148 px, so props render at 1.3225 px/cm. [The footprint render](underworks-props/Footprint.png) is drawn at exactly that scale:

![The lineup at its intended 1080p screen size](underworks-props/Footprint.png)

| Prop | Size W × D × H | On screen at 1080p, zoom 1 (zoom 0.89–1.01) | Triangles | Vertices | Materials |
| --- | --- | --- | ---: | ---: | --- |
| Barrel | 0.64 × 0.74 × 0.93 m (depth includes the spigot) | 84 × 135 px (120–136 px tall) | 4,904 | 2,720 | Wood, Iron, Brass, Enamel |
| Crate | 0.85 × 0.64 × 0.66 m (width includes the rope handles) | 113 × 117 px (104–118 px tall) | 3,008 | 1,670 | Wood, Rope, Iron, Brass |
| Lantern | 0.31 × 0.35 × 0.75 m | 42 × 80 px (71–81 px tall) | 3,362 | 1,779 | Iron, Brass, Enamel, Glow |

For comparison, the Sump draws its pump cutout 271 floor units wide (about 311 px), and its chest 144 units (about 165 px). All three props stay readable at that size: round, square and tall, in brown, grey and amber. Sizes and counts come from [manifest.json](../Art/Underworks/Props/manifest.json). Screen sizes are measured from the alpha bounds of the 50° view. Triangle counts are of the exported mesh after triangulation.

## Views

Each sheet shows front, side, rear, top and 50° views, then front, side and rear in clay. All were inspected. Rear details are deliberate: the crate has a brace on both long sides, the barrel's spigot is on the front only, and the lantern's valve knob faces front.

![Barrel views](underworks-props/Barrel.png)
![Crate views](underworks-props/Crate.png)
![Lantern views](underworks-props/Lantern.png)

## Materials

Colour lives in the `COLOR_0` vertex attribute, with per-board variation, a floor film and dust on upward faces. Each material sets only its finish:

| Material | Metallic | Roughness | Emission |
| --- | ---: | ---: | --- |
| Wood | 0 | 0.74 | — |
| Iron | 0.82 | 0.52 | — |
| Brass | 0.9 | 0.34 | — |
| Enamel | 0.12 | 0.44 | — |
| Rope | 0 | 0.92 | — |
| Glow | 0 | 0.30 | Amber (1, 0.42, 0.09) at strength 7.5 |

There are no textures or UVs. The lineup's slate floor, cavern lights, lantern point light and reference post belong to [render.py](../Art/Underworks/Props/render.py) and are not part of the props. Each prop is one mesh of separate closed and open parts, so it is not one watertight solid. Collision would need its own simple shape.

## Image-to-mesh comparison

All three props went through the [static prop pipeline](prop-pipeline.md) with TRELLIS seed 42 and were compared with their modeled versions. **The modeled version is selected for every prop.**

The inputs were new 1024 px renders of the modeled props at 25° elevation and 25° yaw, with metadata stripped. Only those three PNGs and the experiment code went to a fresh Colab L4. No repository file, project art, private path or credential was sent. Each mesh came back with its hash checked. Locally, each was fitted to its modeled control with one rotation, translation and uniform scale. The props are nearly symmetric, so the lowest-distance fit turns them. The final pose was chosen by eye from previews of 24 starts, with the spigot, tag and valve facing forward. Every view was then rendered from identical cameras, and each mesh was reduced to 10,000 triangles.

| Input and output | SHA-256 |
| --- | --- |
| barrel.png input | `6987ba11ff733a4dd0250eabf33c03f5b03f068e294bb4c79ed2758379b9af46` |
| crate.png input | `9962ca3fd0c51c82885b3a4611b0f6276908c9e8a297e31cafb87bf4348293d7` |
| lantern.png input | `959fc77aa094a3eab6f75f813dc2116f9a2677abffc641eacb48d4166edd185a` |
| barrel raw TRELLIS mesh | `3d2e5225818c66024fd03a08b71d0303beb7eeee4ac252ca1873a91e0a2123f0` |
| crate raw TRELLIS mesh | `2bb2176d9d9fcfa5ba7bc29ec4be8a1c259999e71ab4071bdb9f1d9133dcd3a5` |
| lantern raw TRELLIS mesh | `399ce4125d974e46f387b3ad37cf47e9a64fe33363307e3c9e35c1126d743d2c` |

![Rows barrel, crate, lantern. Columns: modeled 50°, TRELLIS 50°, modeled rear, TRELLIS rear, modeled side, TRELLIS side, TRELLIS clay 50°, TRELLIS 10k 50°](underworks-props/Trellis.png)

| TRELLIS seed 42 | Barrel | Crate | Lantern |
| --- | ---: | ---: | ---: |
| Silhouette IoU at 50° | 98.2% | 96.5% | 90.9% |
| Rear / front / side IoU | 98.1 / 97.7 / 96.3% | 95.4 / 87.8 / 88.6% | 87.1 / 82.1 / 84.1% |
| Openings at 50°, modeled → TRELLIS | 0 → 0 | 8 → 1 | 1 → 3 |
| Raw triangles | 1,037,340 | 1,485,726 | 406,424 |
| Connected parts (raw) | 90 | 10 | 6 |
| 10k IoU against full prediction, 50° / rear | 99.8 / 99.8% | 99.9 / 99.9% | 99.7 / 99.5% |
| Inference time, peak GPU memory | 21.4 s, 10.9 GiB | 26.4 s, 11.9 GiB | 11.2 s, 9.7 GiB |
| Watertight (runtime check) | No | No | Yes |

IoU is the overlap of the two silhouettes (alpha ≥ 128 at 640 px). Openings are enclosed transparent regions of at least 30 px. The time covers one synchronized pipeline call.

**Defects found.**

- **Barrel.** The closest result, but its rear grows dark holes between the hoops that the input never showed. The gaps around the spigot handle close up and the spigot fuses to the staves. Lighting from the input is baked into the vertex colours. The 10k version smears the colours into blotches. The mesh breaks into 85–90 fragments and has no material separation for metal and wood.
- **Crate.** The slat gaps fill in (eight openings become one). The front matches, but the back gains a second brass tag and its brace runs the other way. The silhouette scores clear the checklist's 85% line. The invented tag and the reversed brace fail its rule against changed readable parts.
- **Lantern.** It clears the checklist's 85% line at 50° and rear (90.9% and 87.1%). Front and side overlap less (82.1% and 84.1%). The cage gaps break into 9–11 small holes where the modeled lantern shows one opening under the hoop, which changes a readable part. The glowing globe becomes plain pale vertex colour with no emission, so it cannot light the room.

**Why the modeled versions win.** Each is 3,000–4,900 triangles, against 10,000 after reduction. Each has exact dimensions, separate metal, wood and emissive finishes, a flat base on Z = 0 and an editable recipe. Each restores bit-for-bit. The checklist rejects the crate and the lantern for changed readable parts. The generated barrel passes on silhouette but has baked lighting, 90 fragments, an open raw mesh and invented rear holes. Its only advantage, a small amount of painterly colour noise, is not worth the cleanup. Image-to-mesh stays useful for quick reference blockouts of props with no modeled source.

**Compute.** Three attempts, each on a fresh, uniquely named L4 that was stopped by name. The first lost its CLI connection during inference and hit its 420 s step timeout. The second could not reach Hugging Face. The third launched inference detached, polled it, and finished in 178 s. Every attempt ended with zero active sessions and a 0.00/h rate. At the CLI's 2.73 units/hour, the 722 s across all three cost an estimated 0.55 units. The displayed balance moved from 359.81 to 359.61. No purchase, new authorization or Drive mount.

## Recovery

| File | SHA-256 of output |
| --- | --- |
| barrel.glb | `fff448b7c937230e1c1340b8a8b6fece07de952a21f18a7b2c6213bcd6514f85` |
| crate.glb | `dbac69266b9a920a0c1965e4b6e96b01933a725c086a793e81797eb17ab7f351` |
| lantern.glb | `3da51349bcbe2523fb255140fc12930bde6ef6d5c8d9a72c79cab3e9e88fa3c8` |

The GLBs export byte-identically from Blender 5.2.1. Rendered PNGs carry Cycles timing text, so the restore compares their decoded pixels instead. [manifest.json](../Art/Underworks/Props/manifest.json) records the GLB hashes, the triangle, vertex, material, size and geometry hashes, and the pixel hashes of both lineup renders.

Restore from a clean export with only Blender. No checkout, network, credentials or cloud runtime is needed:

```bash
git archive HEAD Art/Underworks/Props | tar -x -C "$CLEAN"
BLENDER=/Applications/Blender.app/Contents/MacOS/Blender \
  sandbox-exec -p '(version 1)(allow default)(deny network*)' \
  bash "$CLEAN/Art/Underworks/Props/restore.sh" "$CLEAN/out"          # add --views for every view
```

`restore.sh` builds the three GLBs, renders the lineup at both sizes and prints `Restore matches manifest.json`. It exits non-zero on any difference. The recipe writes nothing into its own folder. On 2026-12-14 UTC, a restore from `git archive` in an empty folder outside the checkout, with network access denied and an empty environment, matched the manifest. It took 16 s on an Apple M5 Max. The views take about 35 s more. GLB hashes should match on any machine running Blender 5.2.1. Pixel hashes are proven only on this Mac. Another CPU or denoiser build may change render pixels, so check the GLBs and statistics first.

Rights: original procedural work for this project, with no third-party meshes, textures, scans or images. Cost: $0, local CPU rendering. The TRELLIS study used the MIT and Apache 2.0 software listed in the [pipeline guide](prop-pipeline.md#models-code-and-licenses). Its generated meshes are evidence only and are not kept in the repository. The study's inputs, code, logs, raw, aligned and 10k meshes, metrics and every render are retained outside the repository, in an artifact folder named `underworks-props/flo-5192`, with a `SHA256SUMS` list. Large intermediates stay on the scratch volume under the [storage rules](assets.md#storage-rules).
