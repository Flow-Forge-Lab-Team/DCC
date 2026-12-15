# Underworks scenery · TripoSG against TRELLIS

**Revise the modeled controls. Keep all six predictions as studies.** TripoSG reproduced the elbow's bend and both mouths, the one clear gain over TRELLIS. Even there, the editable 5,684-triangle original already has a clean bore and separate material colors. TripoSG needs mesh repair and a new finish. Neither model demonstrated a saving in artist time. No asset entered Unreal.

## What survived

Silhouette intersection over union (IoU) compares each full prediction with its control at 640 × 640, alpha ≥ 128. The [static prop checklist](prop-pipeline.md#9-reject-or-keep) requires at least 85% in **both** views. Heights measure the lowest fitted vertex relative to the floor. Tilt fits the lowest 12 mm and can reflect loose fragments.

| Prop | Method | Game / rear IoU | Floor mm | Tilt | Raw defects¹ | Reduced triangles | Reduced defects¹ |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Rubble | TRELLIS | 81.1 / 82.3% | −16.3 | 1.53° | 8 / 4 / 4 | 9,981 | 57 / 0 / 0 |
| | TripoSG | 86.6 / 84.0% | −71.0 | 11.21° | 0 / 315 / 324 | 9,742 | 772 / 24 / 29 |
| Elbow | TRELLIS | 78.8 / 81.2% | +14.5 | 1.53° | 62 / 0 / 0 | 9,998 | 38 / 0 / 0 |
| | TripoSG | **94.3 / 94.9%** | −10.8 | 0.24° | 0 / 165 / 170 | 10,000 | 0 / 11 / 12 |
| Scrap | TRELLIS | 80.5 / 81.7% | −38.8 | 2.73° | 0 / 0 / 0 | 9,997 | 9 / 0 / 0 |
| | TripoSG | 76.6 / 80.3% | −27.3 | 3.05° | 0 / 45 / 50 | 9,988 | 36 / 6 / 6 |

¹ Boundary edges / edges shared by more than two faces / degenerate triangles after welding positions to six decimals. Blender collapsed each prediction toward 10,000 triangles. Counts use the exported GLBs read back from disk, before cleanup. All six reductions fail closure.

- **Rubble.** Neither model preserves the rear brick shelf. The control has no enclosed gaps in the game-view scoring mask. TRELLIS creates two and TripoSG five, counting gaps of at least 30 pixels. TripoSG leaves fragments below the pile and splits into 520 raw components. Its better outline still misses the rear cutoff.
- **Elbow.** TRELLIS creates a third outlet. Its surface crosses the control's curved centerline twice. TripoSG leaves that path clear, including after reduction. Straight rays from the two rims reach 59.8 / 66.1 cm versus 58.9 / 65.2 cm on the control and 16.4 / 78.3 cm on TRELLIS. TripoSG elongates the flange bolts. The bore is worth studying, but the reduced mesh still has 11 non-manifold edges.
- **Scrap.** Both tilt beyond 2°. TRELLIS bows the lower beam. TripoSG turns the upper gear opening into a shallow recess. A vertical probe through the original gear center clears TRELLIS and hits TripoSG. The washer center hits both predictions, near the bottom on TRELLIS and near the top on TripoSG. Both probes clear the originals down to the support. These samples check clearance at fixed points and cannot distinguish every shifted opening from a sealed one. Separate the [control's touching washers](underworks-scenery.md#look-and-scale) before welding.

All reductions retain at least 99% of their own full game silhouettes. TRELLIS loses vertex color detail, with mean absolute RGB errors of 9.71, 12.04 and 18.14 in table order against a target below 2 on an 8-bit scale. TripoSG produces no color, so a clay render cannot establish color fidelity. No texture bake was attempted.

## Cleanup and compute

| Prop | Method | First repair, ms | Closed after repair | Inference, s | Peak MiB | Estimated call units |
| --- | --- | ---: | --- | ---: | ---: | ---: |
| Rubble | TRELLIS | 7.99 | Yes | 15.86 | 10,296 | 0.0120 |
| | TripoSG | 9.02 | Yes | 61.69 | 5,632 | 0.0468 |
| Elbow | TRELLIS | 8.12 | No | 17.63 | 11,077 | 0.0134 |
| | TripoSG | 4.83 | Yes | 52.82 | 5,494 | 0.0401 |
| Scrap | TRELLIS | 8.38 | Yes | 13.56 | 10,225 | 0.0103 |
| | TripoSG | 8.14 | Yes | 47.42 | 5,430 | 0.0360 |

First repair is measured local cleanup on disposable copies of the reductions. It welds, removes degenerate and duplicate faces and unused vertices, fills small holes and moves the lowest point to the floor. Times are medians of seven runs after one warm-up, excluding loading and copying. The TripoSG elbow closed at 9,988 triangles. TRELLIS still had an open elbow at 10,011. Closing edges leaves shape, support and paint problems intact. No manual rebuilding was attempted, so time to an approved asset is unknown.

Inference covers synchronized preprocessing through mesh decoding, excluding setup, export and transfer. Peak is PyTorch allocated memory. TripoSG used roughly half the memory but took 161.93 seconds across three calls versus 47.06 for TRELLIS. Call estimates multiply seconds by 2.73 units/hour and divide by 3,600. They are included in the session estimates.

On 2026-12-15 UTC Colab showed 359.46 units, zero assignments and zero rate before allocation. One named L4 ran at 2.73/hour. The 12-minute wrapper stopped only that runtime after verifying the download. Two inventories confirmed shutdown, with 359.38 units, zero assignments and zero rate. **Estimated TripoSG cost was 0.205 units** for 270 seconds from creation confirmation through shutdown, or 0.228 counting all 301 seconds from request. The shared balance fell 0.08 and cannot establish the bill. The [retained TRELLIS session](underworks-scenery.md#compute-and-rights) cost an estimated 0.132 or 0.179 units on the same bases. No baseline rerun.

## Visual fit · separate review

**All three lineups fail the [opening benchmark](art-direction.md#opening-visual-benchmark).** The local `Gameplay.png` pairs native 1920 × 1080 opening crops with the same 5.12 m offline walkway at 677 px wide (132.25 px/m). Both generated lineups use their reductions. The striped path edge stays clear in all three.

Against the [freight lift](night/Lift.png), TRELLIS washes the stones and pipe toward cream and blurs the flange hardware. TripoSG reads as an elbow, but its plain local bronze and stone swatches give the beams and gears little separation. Those swatches are presentation materials. The modeled control has clearer color breaks, yet the paint looks fresh and the paving too regular. Follow the [apartment tray](night/Home.png) for small metal highlights and deep recesses, and the [courtyard](night/Tree.png) for broken stone edges and cool cast shadows. Keep amber light, worn bronze and deep green growth.

## Matched run

I chose [TripoSG](https://arxiv.org/abs/2502.06608) (February 2025), published after [TRELLIS](https://arxiv.org/abs/2412.01506) (December 2024). It predicts geometry from one image and lists an 8 GB CUDA minimum, so the same Colab L4 could run it. Both studies used PyTorch 2.14.1+cu130 and seed 42 once per prop. A common seed fixes each run's starting point within its own implementation.

- [TripoSG source](https://github.com/VAST-AI-Research/TripoSG/tree/843cf0e38d28f15adb940be9658ba860629c3042) at `843cf0e38d28f15adb940be9658ba860629c3042` has an MIT project license. Its [notices](https://github.com/VAST-AI-Research/TripoSG/blob/843cf0e38d28f15adb940be9658ba860629c3042/NOTICE) also cover Apache-2.0 Diffusers code and [HunyuanDiT portions](https://github.com/VAST-AI-Research/TripoSG/blob/843cf0e38d28f15adb940be9658ba860629c3042/triposg/models/transformers/triposg_transformer.py#L1-L91) under the Tencent Hunyuan Community License, which excludes the EU and restricts use. Review those terms before reuse.
- [Public weights](https://huggingface.co/VAST-AI/TripoSG/tree/2c1c516d22d58db486a058d98d31bb6177344e06) at `2c1c516d22d58db486a058d98d31bb6177344e06` are marked MIT. The runner verified the source archive and all three safetensors, including the bundled DINOv2 encoder. No account grant or background-removal model was needed. This study grants no asset clearance.
- TripoSG used its alpha crop on white, FP16, 50 steps, guidance 7, 2,048 tokens and hierarchical marching cubes at depths 8 and 9. [TRELLIS](prop-pipeline.md#models-code-and-licenses) used two 25-step stages and a vertex-color mesh decoder. Only the three stripped study PNGs and experiment code went to Colab. Project art, opening frames, control meshes, repo files and credentials stayed local. No Drive, purchases or new grants.

I verified the [scenery study's 99 files](underworks-scenery.md#recovery) and reused its exact PNGs, Blender controls, TRELLIS raw meshes, fits, renders and measurements. The 25° yaw and elevation inputs differ from the scoring cameras. The 50° game camera faces north and the rear camera faces south at 15°. TripoSG’s Y-up coordinates were converted to the baseline’s Z-up convention before fitting. Each prediction gets one uniform-scale rigid fit to the known control for all views. The lowest mean two-way distance wins across 24 starts. That access to the answer favors both models. One seed on three synthetic props cannot establish typical performance.

## Reproducible evidence

Open `Comparison.html` under the external DCC artifact root at `underworks-model-comparison/flo-5255`. The [independent offline copy](file:///Volumes/SamsungDev/Backups/dev/DCC/underworks-model-comparison/flo-5255-v1/Comparison.html) lives on SamsungDev at `Backups/dev/DCC/underworks-model-comparison/flo-5255-v1`. Use the path directly if the viewer blocks local links. Only this report belongs in Git.

| Original input | SHA-256 of PNG | SHA-256 of TripoSG raw GLB |
| --- | --- | --- |
| `rubble` | `4524cc7662be3fca36326fb729a6a04d70f57876de23d7be6196d9156e94a792` | `0eed481d9355cdd45ab04d3bd001c9fff201a0b0e92ec5a78087d761b6fff9a4` |
| `pipe` | `e5979ee78d735f9073aea2af960d0a45efe48ae8b8061a28181aa152f7d1a898` | `c0b04c642787e927c69c11f10a011af5d2a0b4a20340106e9427b4ee0c5be9c1` |
| `scrap` | `9b441add320b52faf47a61d1da9f0b651486be6b011ed166d41f9cc40f8283cd` | `dd4616478ad51dc9b08c37f0833c663e0108118703ac2d39a46b95790d5a7eda` |

The folder includes the unchanged baseline under `trellis/`, the new `results.json`, `42/metrics.json`, `openings.json`, `cleanup.json`, `usage1.txt`, licenses and scripts. The SHA-256 of `SHA256SUMS` is `a171a795cc9291d94894c83bb5f23e749609b56dc4b588b2dce68defe5064197`.

Follow the artifact README with Blender 5.2.1 LTS, Python 3.12.12 and the local opening frames from revision `99c5b48`. On 2026-12-15 UTC a clean, network-disabled `bash restore.sh` run from the independent copy verified 195 files. It reproduced the fits, reduction counts, metrics, opening probes, cleanup closure and face counts, HTML and 55 distinct decoded images on this Mac, including the gameplay sheet. See `restore-proof.txt`. Timings vary.
