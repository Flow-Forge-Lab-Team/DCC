# Offline asset studies

## When to use Colab

Start with a local reference at the game camera angle. Pick a measurable improvement, such as a readable windup, stationary feet or foam that reaches the hunter on the pickup tick. Include upload, setup, retries and cleanup when comparing time and credits per usable result.

| Work | Where to start | What to bring back |
| --- | --- | --- |
| A new human movement with fixed grips or footfalls | Colab for a small batch of constrained takes when local inference needs CUDA or is too slow | Joint transforms. Fit the project rig, weapon paths, grips and contact frames locally. |
| Water, exhaust, dust, spores or debris with many interacting particles | Colab for repeatable GPU simulations across several strengths or seeds | Height fields, masks or particle tracks. Match perspective, brass edges, lighting and actor overlap locally. |
| A prop with precise openings, a moving machine or a fixed camera composition | Local modeling and animation. Try image-to-mesh only on a disposable proxy with a known silhouette. | Compare against the modeled control below. Reject lost openings or extra cleanup that costs more than modeling. |
| Gameplay timing, collision, shaders, audio, atlas packing, Unreal builds and small revisions | Local tools | Verify in a packaged room. Reuse the saved simulation for changes to cropping, timing or colour. |

### Running a study

1. Use the approved scope and compute unit ceiling. If either is missing, agree on it before spending credits. Check available units, running assignments and the actual rate on allocation. Budget setup and retries together. Set a deadline with time left to download and shut down. Stop if the available GPU, rate or time breaks the budget.
2. Stage only the standalone programs and rights-cleared inputs the study needs. Prefer numeric constraints and proxies. Keep the repository, credentials, private material, saves and builds off the runtime. Record input hashes, licenses, model revisions, dependencies, GPU, parameters and seeds.
3. Install cleanup before allocation. Bound calls, checkpoint each candidate and verify downloaded checksums. Delete only the assignment created for this run, including on error. Confirm it disappeared and its usage stopped. Record elapsed time, displayed balances and estimated units separately.
4. Keep sources and rejected takes in the study archive. Compare the best take with the local reference and [illustrated opening](art-direction.md#opening-visual-benchmark) at gameplay scale and speed. Check weak and strong effects, both sides, warning visibility and player silhouettes. Get approval before integration.
5. Bake the approved result locally and document the source, costs, rights and recovery in the [catalog](assets.md). Run `scripts/check` and `scripts/mac --test` for gameplay changes. The packaged game and its build must work without Colab, model weights or a network call to generate art.

## Static prop pipeline with TRELLIS

This guide makes the two-prop image-to-3D experiment repeatable and says when a generated static prop is worth keeping. Neither test prop is in the game. No mesh, weight, script or texture from this experiment is in this repository, imported into Unreal or loaded at runtime. The [asset catalog](assets.md#external-prop-experiments) records the same boundary.

Two studies ran on 2026-12-13. Their evidence stays outside the repository in an artifact folder named `colab-probe`:

- `colab-probe/2bded81f` — the TripoSR baseline on a Colab T4. Start at its `README.md`.
- `colab-probe/2bded81f-models` — TRELLIS with seeds 42 and 137 on a Colab L4, plus simplification and texture-transfer tests. Start at its `README.md`. It expects the baseline folder beside it.

A later study (`underworks-props/flo-5192`) ran seed 42 on the [Underworks barrel, crate and lantern](underworks-props.md#image-to-mesh-comparison). Its copy of `start.sh` sets the stop trap before `colab new`, bounds every call with `gtimeout` and starts inference detached, because a long `colab exec` lost its connection. Its fit tries twelve yaw starts per pitch, since near-symmetric props settle in turned poses.

Filenames below are relative to those folders. Both studies include an offline `Comparison.html` with every render.

**Recommendation.** Use TRELLIS seed 42 for the next batch of static prop *studies*. Keep a modeled original for anything the player operates, and keep moving parts as explicit geometry on their own pivot. A generated prop has not yet passed the checklist below for game use.

## Provenance

### Inputs

Both studies used the same two inputs. Neither contains game art or project data.

| Input | How it was made | SHA-256 |
| --- | --- | --- |
| `chest.png` — brass-banded chest | `originals.py` builds the chest from Blender primitives. `render.py -- control` renders it. `prepare.py` strips the PNG metadata. | `09b422e3c938c2e98596ed72381c3f055eb6e76380e4e21a83db155d7bb38ae1` |
| `valve.png` — pump with a raised six-spoke handwheel | Same scripts | `15b41cf750ae95f9f60b1d835544eca58f0b9a57e724907d99ec5f360ea788f3` |

Each input is one 1024 px square, transparent, orthographic view at 25° elevation and 25° yaw. The original Blender solids (`chest-control.glb`, `valve-control.glb`) are the reference for every score. They stayed local and were never sent to a runtime. Hashes are in each study's `results.json`. The baseline also has `SHA256SUMS`.

### Models, code and licenses

| Part | Pinned revision | License |
| --- | --- | --- |
| [TripoSR code](https://github.com/VAST-AI-Research/TripoSR/tree/107cefdc244c39106fa830359024f6a2f1c78871) | `107cefdc244c39106fa830359024f6a2f1c78871` | MIT |
| [TripoSR weights](https://huggingface.co/stabilityai/TripoSR/tree/5b521936b01fbe1890f6f9baed0254ab6351c04a) | `5b521936b01fbe1890f6f9baed0254ab6351c04a`. `probe.py` checks the checkpoint SHA-256. | MIT |
| DINO ViT-B/16 tokenizer config | Not pinned. `probe.py` fetched `facebook/dino-vitb16` `config.json` from `main` with no revision or checksum. This is an unrecorded dependency. The retained raw GLBs still allow an offline replay. | Not recorded in the study |
| [TRELLIS code](https://github.com/microsoft/TRELLIS/tree/193e0502b5cb3eb5997ec457d5340e95d09b158e) | `193e0502b5cb3eb5997ec457d5340e95d09b158e` | MIT (`TRELLIS-LICENSE`) |
| [TRELLIS-image-large weights](https://huggingface.co/microsoft/TRELLIS-image-large/tree/25e0d31ffbebe4b5a97464dd851910efc3002d96) | `25e0d31ffbebe4b5a97464dd851910efc3002d96`. `setup_model.py` checks all four safetensor checkpoints. | MIT |
| [DINOv2 code](https://github.com/facebookresearch/dinov2/tree/7764ea0f912e53c92e82eb78a2a1631e92725fc8) and ViT-L/14 reg4 backbone | `7764ea0f912e53c92e82eb78a2a1631e92725fc8`. The backbone hash is in `results.json`. | Apache 2.0 (`DINOv2-LICENSE`) |
| [FlexiCubes](https://github.com/MaxtirError/FlexiCubes/tree/815e075a2a400d06c48d94c347674344ed6ae5c5) | `815e075a2a400d06c48d94c347674344ed6ae5c5` | Apache 2.0 (`FlexiCubes-LICENSE.txt`) |

These licenses cover the software and weights. They are not a separate clearance of generated assets. Record any future input's origin and rights before it goes to a runtime.

### Seeds, hardware and software

| Study | Hardware | Seeds | Recorded versions |
| --- | --- | --- | --- |
| TripoSR | One standard-memory Tesla T4 | Deterministic single pass | torch 2.14.1+cu130, scikit-image 0.25.2, 224³ extraction grid |
| TRELLIS | One NVIDIA L4 | 42 and 137, default 25 steps per sampling stage | torch 2.14.1+cu130, Python 3.13.18, spconv-cu126 2.3.8, trimesh 4.7.4. The full list is in `results.json`. |

Local analysis used Blender 5.2.1, Python 3.12, uv and ImageMagick.

### Limitations

- Two clean synthetic inputs and two seeds cannot predict success rates for painted or photographed inputs.
- The Colab base image and upstream dependencies can change. A fixed seed may still give different meshes.
- Scores are 2D silhouette intersection over union (IoU) after one rotation, translation and uniform scale fit per object against a known original. A real prop with no original would need manual alignment, so these numbers flatter the models.
- The two studies ran on different GPUs and decoders. Their timings are not a controlled comparison.
- TRELLIS ran with local patches. `setup_model.py` drops unused pipelines, swaps Kaolin's shape check for a small function and replaces xformers attention with PyTorch SDPA (`sdpa_ops.py`). `execute.py` disables CUMM and spconv JIT builds.
- No result was imported into Unreal, placed in a level or seen by a player.

## Results at the 50° game view

The game view uses 50° elevation and the same 25° yaw. Percentages are silhouette IoU against the original.

| Method | Chest at 50° | Pump at 50° | Chest rear | Pump rear | Wheel openings | Open fraction | Rim tilt |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Original | 100% | 100% | 100% | 100% | 6 | 52.7% | 0.0° |
| TripoSR | 84.8% | 71.8% | 82.8% | 65.4% | 6 | 39.1% | 7.6° |
| TRELLIS seed 42 | 89.7% | 76.7% | 91.9% | 80.1% | 6 | 47.9% | 0.3° |
| TRELLIS seed 137 | 89.2% | 73.7% | 91.4% | 78.7% | 8 | 44.2% | 0.2° |

**Wheel gaps.** The wheel test clips everything below height 1.055 in the aligned frame, renders from above and counts enclosed transparent regions of at least 50 px. TripoSR keeps six openings, but they shrink and the rim tilts 7.6°. Seed 42 keeps six level openings, offset about half a spoke from the original, which also lowers its pump IoU. Seed 137 invents two extra openings (`137/wheel-predicted.png`). In every result the wheel is fused to the pump and cannot turn on its own.

**Rear defects.** No prediction has the chest's two rear hinges. Both TRELLIS chests carry heavy baked shadows on the back, and seed 137 adds a dark strip over the lid. Both TRELLIS pumps invent a second gauge on the back and extra geometry underneath. TripoSR's rear pump IoU (65.4%) is the weakest score in the table.

**Mesh health.** The seed 42 chest is watertight with one component, and the seed 42 pump is watertight with 18 components. The seed 137 chest has four boundary edges and seven components, and its pump has a degenerate triangle. The TripoSR meshes each had two degenerate triangles and two edges shared by four faces.

### Triangle and texture cost

| Result | Triangles | File | Color |
| --- | ---: | ---: | --- |
| TripoSR chest / pump | 116,656 / 139,492 | — | Vertex color |
| TRELLIS 42 chest / pump, raw | 900,716 / 1,250,156 | 18.0 MB / 25.0 MB | Vertex color |
| TRELLIS 137 chest / pump, raw | 897,278 / 1,227,544 | 17.9 MB / 24.6 MB | Vertex color |
| TRELLIS 42 chest / pump, 10k | 10,000 each | 223 KB / 218 KB | Vertex color, chest lock and rim bolts smeared |
| TRELLIS 137 chest / pump, 10k | 9,996 / 9,988 | 223 KB / 230 KB | Vertex color, 25 and 111 components |
| TRELLIS 42 chest / pump, 10k baked | 10,000 each | 2.05 MB / 2.61 MB | One 2048 × 2048 color map, unlit |

Blender's collapse decimator kept 99.89% (chest) and 99.43% (pump) silhouette IoU against the full prediction at 50°. Baking full-density color onto the 10k mesh cut mean absolute RGB error from 18.8 to 0.8 (chest) and from 15.9 to 1.4 (pump), in 8-bit values. This measures fidelity to the prediction, not to the input. Only seed 42 was baked. Sources: `42/lite.json`, `42/baked.json` and `137/lite.json`.

A 2048² RGBA8 map is about 16 MiB uncompressed before mipmaps. That figure is calculated, not measured in Unreal. A block-compressed import would be smaller. The baked map holds lighting from the input image and has no normal, roughness or metal maps.

### Compute: measured and estimated

| | TripoSR (T4) | TRELLIS (L4) |
| --- | --- | --- |
| Measured per-call time | 2.46 s first call, 0.82 s warm, plus 1.6–1.9 s extraction | 18.3–24.9 s per call, including preprocessing and decoding |
| Measured peak PyTorch memory | 2,125 MiB | 10,840–11,505 MiB |
| Measured session wall time | 70 s, creation to teardown | 281 s, including two failed launches |
| CLI usage rate | 1.32 units/hour | 2.73 units/hour |
| Estimated session cost | about 0.026 units (rate × wall time) | about 0.21 units (rate × wall time) |
| Displayed balance | 359.91 before and after | 359.91 before, 359.81 after shutdown |

Per-call times exclude model loading, GLB writing and transfer. Session cost is an estimate, not a billed figure. The displayed balance change for TRELLIS is not a confirmed final debit. Both runs ended with zero active assignments and zero usage rate (`usage.txt`).

## Worked checklist

The commands replay the TRELLIS benchmark. Run them from a copy of `colab-probe/2bded81f-models` with a copy of `colab-probe/2bded81f` beside it. Set up the shell once, for both the live and the offline path:

```bash
export SCR="$(mktemp -d "${SCRATCH_ROOT:?set to a scratch directory}/trellis.XXXXXXXX")"
export TMPDIR="$SCR" UV_CACHE_DIR="$SCR/uv"
export BL="${BLENDER:?set to the Blender 5.2.1 executable}" PY="$SCR/env/bin/python"
uv venv "$SCR/env" --python 3.12
uv pip install --python "$PY" numpy==2.5.5 scipy==1.18.1 pillow==13.0.0 trimesh==5.2.5 shapely==2.2.0
```

Keep `SCRATCH_ROOT` on the external scratch volume under the [storage rules](assets.md#storage-rules).

**Adapting to a new prop.** The scripts are hard-wired to `chest.png` and `valve.png`. `start.sh` uploads those two names, `infer.py` loops over them, and `unpack.py` copies the benchmark controls into each seed folder. For a new prop, change the prop name list in every script that names `chest` or `valve`: in this folder `start.sh`, `infer.py`, `unpack.py`, `simplify.py`, `bake.py`, `lite_stats.py`, `baked_stats.py`, `overview.py` and `report.py`, and in the baseline copy `originals.py`, `prepare.py`, `fit.py`, `render.py`, `inspect_mesh.py` and `measure.py`. Model the new control in `originals.py` and set its camera center and `ortho_scale` in `render.py`, `simplify.py` and `bake.py` so the whole object fits. Then, in the baseline copy, run `render.py -- control` and `prepare.py` to make the new control views and input PNG before `unpack.py` copies them into each seed folder. The wheel test and its 1.055 clip height apply only to the pump. Without a modeled original, skip `fit.py` and the IoU scores. Align the mesh by hand in Blender and judge it side by side with the input at the same views.

### 1. Prepare an isolated input

1. Model or paint an original. Do not use third-party game art. Record its origin and rights.
2. Render one 1024 px square RGBA view with full transparency outside the object. The scripts assert that alpha spans 0–255. Use 25° elevation and 25° yaw, or record the angle you chose.
3. Strip metadata as `prepare.py` does. Record the input's SHA-256.
4. Keep any original mesh local for scoring. Never upload it.

### 2. Keep project data local

Send only the input PNGs and the experiment code (`infer.py`, `sdpa_ops.py`, `setup_model.py`, `execute.py`). Never send repo files, project art, private paths, credentials, tokens or control meshes. Do not mount Drive. The setup script fetches public pinned sources only and needs no token.

### 3. Use existing units only

Make no purchase and add no new authorization. Run only with an already authenticated `colab` CLI. Run `colab usage` first and stop if the balance is too low. Record the balance and rate before and after the run.

### 4. Start and stop only the new runtime

`start.sh` names its session `prop-<random>` and writes the name to `$SCR/session` before creating it. Its `EXIT` trap runs `colab stop -s` on that name alone. It never uses `colab stop --all`.

```bash
colab sessions > "$SCR/before.txt"   # sessions that already exist
colab usage
bash start.sh
"$PY" unpack.py && "$PY" orient.py
colab sessions                       # the name in $SCR/session must be gone
```

`unpack.py` checks every returned mesh and input against the runtime's hashes. The trap is set only after `colab new` returns. If creation fails or times out, or the name is still listed afterwards, run `colab sessions` and compare it with `before.txt`. Stop only a session that is new since `before.txt`, by its recorded name or, if it shows no name, by its endpoint: `colab stop -s <name-or-endpoint>`. Run `colab sessions` again to confirm it is gone. Leave every session in `before.txt` alone. If you cannot tell which session is new, stop nothing and ask the account owner. `colab usage` reports the whole account, so use it for balance and rate, not to identify this session.

Without new units, skip this step and replay the retained raw GLBs.

### 5. Inspect in Blender

```bash
bash local.sh 42      # fit, render, inspect, measure and reduce to 10k
bash local.sh 137
```

Open `Comparison.html` and check each seed at **Game 50°**, **Rear**, **Clay** and **Openings**. Look for missing or invented parts, baked shadows, tilt, floor contact and separate fragments.

### 6. Simplify

`simplify.py` applies Blender's collapse decimator to 10,000 triangles and reimports the GLB. Then run `"$PY" lite_stats.py`. Keep the 10k version only if its 50° IoU against the full prediction stays at or above 99%.

### 7. Transfer the texture

```bash
"$BL" -b -t 10 --factory-startup --python-exit-code 1 -P bake.py
"$PY" baked_stats.py
```

`bake.py` unwraps the 10k mesh, bakes the full-density color into a 2048² map and exports an unlit GLB. `baked_stats.py` confirms the embedded image, UVs and `KHR_materials_unlit`, then reports welded watertightness and color error. Aim for color error below 2.

### 8. Check that the study restores

Restore the evidence copy to a clean location, following [storage rules](assets.md#storage-rules) 3 and 4. Before replaying, run `shasum -a 256 -c SHA256SUMS` in the copy to check the inputs, raw GLBs and retained metrics. Keep the retained `42/metrics.json`, `42/lite.json`, `42/baked.json`, `137/metrics.json` and `137/lite.json` aside, then run steps 5–7, `"$PY" overview.py` and `"$PY" report.py`. Compare the regenerated files with the retained ones. Confirm `Comparison.html` opens offline. `results.json` is not regenerated offline, so it does not prove the replay.

### 9. Reject or keep

Reject the prop for game use if any of these is true:

- Its rear or 50° silhouette IoU is below 85% against a known original. With no original, the prop fails a side-by-side review against the input.
- It invents or loses a part the player must read, such as a hinge, gauge or opening, or changes a count such as the spoke count.
- It needs a moving part, pivot or collision that the fused mesh cannot provide.
- The tilt exceeds 2° or the prop cannot rest flat on the floor.
- It is still above 10,000 triangles or a 2048² color map after simplification. The 10k version could not hold 99% IoU or color error below 2.
- The simplified mesh is not closed after welding, or the raw mesh has holes.
- Its input origin, rights or hashes are unrecorded.

On these rules, both seed 42 props are usable only as reference and blockout. The chest fits a non-interactive prop after review. The pump fails because its handwheel must turn. Seed 137 fails because its pump has eight openings and its chest has boundary edges. TripoSR fails on IoU and rim tilt.

A kept prop still needs an asset catalog row, an approved Unreal import, collision, material review against the game's painted floor and lighting, and a packaged check with `scripts/mac --test`. That work is a separate issue.

## Recording a new run

Use a new artifact folder, never overwrite a retained one. Update the written observations and figures in that folder's README. Keep absolute private paths, account details and session names out of anything shared.
