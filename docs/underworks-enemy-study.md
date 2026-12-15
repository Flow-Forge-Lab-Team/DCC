# Can you read the attack from above?

**Keep the two Blender poses as modeling references. Reject both generated meshes for integration.** At 50° in silhouette, Cindermaw points down the lane with a low head between two reaching paws. Bellcap spreads out under a broad canopy. The shapes suggest a rush and a spreading threat, but the canopy cannot tell the player where spores will land. The rings still have to do that work.

## Opening visual check

All four candidates fall short of the [illustrated opening](art-direction.md#opening-visual-benchmark). I reviewed the [apartment](night/Home.png) for painted surface variation and the [courtyard](night/Tree.png) for weight and contact shadows. The [freight lift](night/Lift.png) is the closest match for metal, masonry and player scale.

Open `benchmark/index.html` in the evidence folder. **Actual size** pairs a detail of the packaged 1920 × 1080 lift frame with each offline lineup on the local Sump painting. The [two-enemy zoom](../Source/Undercast/PumpScene.cpp) of 0.94 gives 971 screen pixels for 900 floor units. The right panels are static composites with studio lighting.

The winch catches small broken highlights along worn edges. The modeled plates look like polished beads, and Bellcap's evenly spaced spots and angular roots look molded. The predictions lose more contrast, especially the pale cap against the white pulse. Their vertex colors already carry light and shade, which the studio lights can exaggerate. For another pass, paint chipped bronze with narrow amber highlights, vary the growth against deep green and cool shadows, and ground individual toes and roots instead of relying on a soft oval shadow.

## How to read the comparison

Open `Comparison.html` in the external evidence folder. Start in **Silhouettes**, switch to **Lit models** for the anatomy, then **Differences** to separate missing area (orange) from new area (teal). The rows show 50° gameplay, front, side, rear and overhead. The first view uses a 34° yaw to expose the leading limbs. The remaining inspection views are square to the axes.

I built the shapes from Blender primitives and swept profiles, using the [Sump designs](sump.md#sources-and-recovery) for visual reference. For each prediction, TRELLIS received one new 1024 × 1024 transparent orthographic render at 34° yaw and 25° elevation. Both used seed 42. One closest-point fit per mesh selected a rotation, translation and uniform scale against the known control. All views then shared a fixed 2.8 m frame and a target 0.55 m above the floor. This favors the prediction. Silhouette intersection over union (IoU) measures overlap at alpha ≥128/255. It cannot establish attack recognition, joint separation or balance.

| TRELLIS vs. control | Front | Side | Rear | Overhead | Gameplay | Raw triangles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Cindermaw | 79.75% | 82.78% | 79.75% | 71.87% | 76.70% | 790,356 |
| Bellcap | 74.67% | 74.49% | 74.67% | 91.28% | 72.70% | 1,075,044 |

Front and rear outlines mirror each other in orthographic projection. Check the lit rear views for detail. For Bellcap I used the best forward-facing fit from the 60° yaw starts. The slightly closer 90° start turned its face aside. The fit changes mean sampled distance by less than 0.1 mm.

- **Cindermaw.** The footprint shrinks from 2.02 to 1.81 m nose to rear in modeling space. The generated hind legs flare out, the front paws draw in and the teeth merge into a pale strip. The rear loses the layered plate edges. All four paw regions sit 6.6–7.5 cm above the control floor after fitting. Keep the original long stance. Rebuild a hinged jaw, shoulder clearance and separate armor over four planted leg chains before rigging.
- **Bellcap.** The high overhead score hides the damage beneath the brim. The two eyes become a row of spots, the gills flatten and new dark pits break the dome. Thickened roots stick past the canopy. The lowest points in the four quadrants range from 3.0 cm below the floor to 6.8 cm above it. Keep the original tilted brim and taper the roots. Give the trunk room to bend, with distinct root chains and a separate canopy for the pulse.

Both raw meshes are watertight but have 12 and 8 connected components respectively. Those pieces do not correspond to useful joints. Neither has deformation topology or a rig. The dimensions above describe the fit before encounter scaling.

## Reading the floor

[The Sump](sump.md#reading-a-fight) asks the player to sidestep a charge or leave a marked patch before the rings meet. The lineup tests how much of those marks remains visible behind opaque bodies. It is a local composite of Blender renders on a grid. The [project cutouts](../Art/Rescue/Works.png) remain the design reference.

- [Enemy and player drawing](../Source/Undercast/PumpActors.inl) at `d567b9f` uses 130 × 112 and 108 × 112 sprite boxes. I matched the side-on **width** of each control to 130 or 108 floor units and carried that uniform scale through to its prediction and second bearing. Heights came out at 93 and 117.5 units on the controls. I used a neutral 1.80 m figure at 1.28 × 0.9 units/cm and anchored all three at the floor origin of each model.
- [Encounter geometry](../Source/Undercast/PumpRoom.h) gives 0.766 depth compression, a lane half-width of 77 and spore radius of 195. The player stands 345 units from the charger. The lane runs 95 units past the player, with a semicircular end and arrows every 68 units starting at 24. Both plates freeze the white pulse at 65% of the radius.
- Side-on, the caster stands 195 units right of the player, over the violet boundary. In the second layout it stands 127 units right, over the white pulse. The charge points away from the camera. Each percentage below counts stroke pixels overlapped by that creature alone, using a 2× raster and an alpha cutoff of 128/255. No glow, camera motion, player fade or depth sorting enters the measurement.

| Shape hiding the cue | Control | TRELLIS |
| --- | ---: | ---: |
| Cindermaw over arrows, side-on | 13.69% | 12.32% |
| Cindermaw over arrows, facing away | 24.45% | 21.77% |
| Bellcap over violet edge, 195 units | 8.10% | 8.77% |
| Bellcap over white pulse, 127 units | 12.16% | 13.12% |

The side-on head and foreleg hide most of the first arrow. Facing away, the body also obscures part of the next one, while both straight rails remain readable. Bellcap interrupts the right arc and part of the orange lane end in the side-on setup. Its wider generated outline covers more of either ring. Preserve the gaps between roots and keep the charging shoulders low. These two snapshots cannot establish player recognition in motion.

## Evidence and rights

The [asset policy](assets.md#external-prop-experiments) applies. The blockouts, poses, materials and render inputs are original project studies. The predictions use the [pinned TRELLIS setup](prop-pipeline.md#models-code-and-licenses) with its PyTorch attention patch. The evidence includes notices for TRELLIS code and image-large weights (MIT), DINOv2 and FlexiCubes (Apache 2.0). Those terms do not establish separate clearance for the generated meshes. No import, runtime change or creative approval.

Only two stripped PNGs and the experiment code went to Colab. The PNGs contain just IHDR, IDAT and IEND chunks. Existing project art, the opening frame, control meshes and comparison work stayed local. The run used existing units with no purchase, new grant or Drive mount.

On 2026-12-15 UTC one L4 allocation was refused and another timed out. Neither named session was present afterward. A single Tesla T4 ran both studies in 44.45 s and 50.58 s of inference respectively. Estimated cost was **0.099 units** for 271 s from allocation request through stop at 1.32 units/hour. The account showed 359.50 before the T4 and 359.46 after. Other studies shared the account, so the balance change cannot establish this run's cost. Each attempt had a timeout and a preinstalled stop trap scoped to its own name. After download, Colab acknowledged the T4 stop and showed zero sessions and zero usage rate.

| SHA-256 | Stripped input | Raw GLB |
| --- | --- | --- |
| Cindermaw | `379d0126a4f9793183f4cfd0d398547d0c8067b78af61dc4beaf894365362e50` | `7aa58fb685d4ff8599a1f10ed739107ab1724d98245d3265cfcd89e32a5e488f` |
| Bellcap | `282c1f8e2c1b4fec9acdb594be0a74be5729b888cb5904662e3dbd730cdd32c5` | `a9fcd691aed6f8015bd91d5a7689ebb20ef4dbcee9cc2149e566f053840ea8f2` |

The external folder `~/dev/.artifacts/DCC/underworks-enemies/flo-5256` holds the Blender recipes and controls, run code, notices, `usage.txt`, `results.json`, raw and aligned GLBs, `42/fit.json`, `42/metrics.json` and both offline sheets. Its independent copy is `/Volumes/SamsungDev/Backups/dev/DCC/underworks-enemies/flo-5256/v1-c712b876da0f`. The SHA-256 of `SHA256SUMS` is `c712b876da0f9613e38253c5a2bb3c729b7df293bd9f179352d972573cbd07cc`.

On 2026-12-15 UTC I restored from that second disk to an empty scratch directory. All 101 files passed `shasum -a 256 -c SHA256SUMS`. With networking disabled I opened both pages, checked all 56 images and three comparison modes on the main sheet and inspected the lift comparison at actual size. Running `study.py` on the restored GLBs and saved renders reproduced the measurements and left all 101 hashes unchanged. See the retained `README.md` for offline replay.
