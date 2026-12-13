# The Apartment · M1.3

**FLO-5165 · Mac Development · creative review pending**

Watch the ear nearest the window. It moves before the eyes open and the chin lifts. The reaction follows the passing car on the room’s 19-second loop. Both forepaws should stay on the same folds of the moss cushion.

Run `scripts/try main` after merge. Use [the M1.2 controls](environment.md#inspect-the-build). Space cycles through the original seven shots, then Duchess, eyes, paws and sofa. R returns to the wide. F toggles free flight. Launch the executable with `-Portrait=1` through `-Portrait=4` to start on one of those four shots. The [courtyard](../../M0.md) still runs with `-Courtyard`.

## Compare the frames

| M1.1 concept | M1.3 packaged Mac |
| --- | --- |
| ![The original living room target](apartment.png) | ![Apartment wide](listening/ApartmentWide.png) |
| ![Listening performance target](duchess.png) | ![Duchess on the sofa](listening/Duchess.png) |

| Drowsy | Ear turns | Head follows |
| --- | --- | --- |
| ![Rest](listening/Drowsy.png) | ![Listening](listening/Listening.png) | ![Alert](listening/Duchess.png) |

[Eye and muzzle detail](listening/Eyes.png) · [Paw contact](listening/Paws.png) · [Sofa and window](listening/Sofa.png) · [Second TV phase](listening/ApartmentSpill.png)

The PNGs are unedited Unreal screenshots. [Portrait recording](listening/Listening.mp4) and [wide recording](listening/Wide.mp4) are consecutive packaged frames encoded as silent H.264 at 1280 × 720, 24 fps. Fixed-step frame dumps show the animation timing. Use the uncaptured runs below to judge real-time performance. No reference image is part of the game.

## What changed

Blender fits a seated mesh to the backrest, combs curved cards over the flank, bib, brow and tail, and casts rays onto the face for the eyes and whisker roots. Unreal samples the original tabby pattern and changes its palette. The close-up uses a shaded iris, pupil and lid mask on a convex surface. The rig moves vertices in the material using follicle height, so the ruff follows the neck and the paws stay still. The cushion has baked-in depressions. This pose cannot move to a different surface without refitting.

The first package showed a black mask across the face. Correcting face winding and adding a broad local fill brought back the forehead stripes and chin. Narrower locks, more roots around the muzzle, lower eye relief and a second paw fit followed. The new sofa shot keeps the wide available for comparison. Broken blanket folds, socket placement, rubbed wood, patchier glass and two snow speeds change the surroundings. Local rectangle lights approximate bounced light. The only shadow-casting layer on the cat is the body. Dynamic GI, virtual shadows and scene reflections remain disabled.

## Jack

[The sleep and hand studies](README.md#concept-art--awaiting-creative-review) remain the target. The installed MetaHuman plugin lacks [Creator Core Data](https://dev.epicgames.com/documentation/metahuman/getting-started-with-metahuman-creator-in-unreal-engine). That route needs an additional installation and online rig and texture work. Compare an optimized assembly on this Mac before committing to it.

For an offline fit, run from the repository with a mounted SamsungDev volume.

```sh
work=$(mktemp -d /Volumes/SamsungDev/AgentScratch/DCC/fit.XXXXXXXX)
/Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup --python-exit-code 1 \
  -P scripts/jack-fit.py -- "$work/Sleep.blend"
open "$work/Sleep.blend"
```

The editable file contains a 188 cm base in wire display, 163 bones, weighted skin, two cuff IK targets, guide points and a 113-frame breathing study. Blender X, Y, Z correspond to sill Y, X, Z in metres. The source is the body group in `3dobjs/base.obj` with rig and weights from `rigs/standard/{rig,weights}.default.json`. The chest moves about 6 mm between frames 1 and 47. Reopening the fit and evaluating frames 1, 47 and 113 gave unchanged wrist positions. The guide points do not solve cloth contact. Sculpt the cheek and bolster together, then fit the thumb and each knuckle against the final throw. Develop the face, stubble, skin and thermal before bringing Jack into the shot. No human mesh ships in this build.

## Recovery

Use [M0 prerequisites](../../M0.md#run-locally) plus Blender 5.2.1 with its bundled NumPy and glTF importer. Set `BLENDER` to override the Mac executable path. The [catalog](../assets.md) records rights and edits. Restore the source revision and verify with `shasum -a 256 Art/Characters/*`.

```text
a62afade26f42583b420b4e501c9c0daee19329a7aabf2949d54dc231bdaf5cd  Art/Characters/Fit.json.gz
d40f76e4aa40933adaf8c681e57e337c29b1b17595aed8cc4bc22472759b3f83  Art/Characters/MaineCoon.glb
```

On 2026-12-13 a clean Git index export on SamsungDev matched these hashes. Rebuilding the fit and running `scripts/check` and `scripts/mac --test` from the export exercises both source paths. The latter runs Blender with factory settings, generates local materials and audio in Unreal, cooks the game and checks rescue, flight, framing, motion parameters, portrait cuts, return to wide and screenshot writes. The app runs offline without the authoring tools.

## Measurement

Follow the [native M1.2 command](environment.md#reproduce-the-measurements) at both sizes. For screenshots remove `-NoApartmentShots` and `-NoSound`, then repeat with `-PortraitTest` alongside `-ApartmentTest`. For a recording use `-DumpMovie -UseFixedTimeStep -FPS=24 -Seconds=10 -NoSound` in place of the test flags, at 1280 × 720. Add `-Portrait=1` for the close shot. Collect new MovieFrame PNGs from the [sandbox](../../M0.md#packaged-route) on SamsungDev and encode 216 frames after the first 14.

Apple M5 Max, 36 GiB, macOS 27.0, UE 5.8.2 Development, Metal SM6, TAA, fixed exposure, no motion blur. The app occupies 895.2 MiB on disk, up from 885 MiB. Both viewport and internal render counters matched. The seven-view route samples about 11 seconds after two seconds of warmup. Sound and screenshot writes were off for timing.

| Resolution | Build | Frames / seconds | Mean fps | p95 / max ms | Game / render / GPU ms | Max RSS / peak footprint MiB |
| --- | --- | --- | --- | --- | --- | --- |
| 1920 × 1080 | M1.2 | 660 / 11.000 | 60.0 | 16.98 / 18.75 | 0.67 / 16.66 / 13.31 | 798 / 3051 |
| 1920 × 1080 | M1.3 | 660 / 11.000 | 60.0 | 16.99 / 20.93 | 0.69 / 16.66 / 13.38 | 987 / 3259 |
| 2560 × 1440 | M1.2 | 660 / 11.000 | 60.0 | 16.93 / 49.90 | 0.69 / 16.66 / 13.33 | 800 / 3127 |
| 2560 × 1440 | M1.3 | 660 / 11.000 | 60.0 | 16.95 / 18.12 | 0.68 / 16.66 / 13.49 | 983 / 3388 |

The M1.2 maximum at 1440p was an isolated stall. Do not infer a speedup from its absence. The game, render and GPU counters overlap and can include presentation waits. The 60 Hz limit hides spare capacity.

The route spends little time near the fur. For a separate fixed portrait, replace the test flags with `-Portrait=1 -csvCaptureFrames=600 -csvCompression=0 -Seconds=17` at the same requested sizes and scales. These are Unreal CSV FrameTime and GPUTime over the last 480 of 600 samples. M1.2 had no equivalent portrait.

| Portrait window | Mean fps | p95 / max ms | Mean GPU ms |
| --- | --- | --- | --- |
| 1920 × 1080 | 60.0 | 16.87 / 17.13 | 14.51 |
| 2560 × 1440 | 60.0 | 16.92 / 17.24 | 14.33 |

The 409,108 triangles include 384,000 for 64,000 curved cards. Five sections use a 28.8 MiB staged mesh before packaging. CPU mesh copies and GPU buffers add memory beyond that file. The single new 2048² opaque color texture requests AutoDXT. Budget roughly 2.7 MiB for BC1 or 5.3 MiB for 8-bit-per-pixel block compression with mips. The source normal and ORM maps stay out of the cook. No distance reduction is active. Test half-density cards on the wide, keep the guard hairs and silhouette, and compare a strand groom only on the close lens. Profile sustained 1440p motion and memory again with Jack present.

## Next creative review

1. Watch the portrait at normal speed before pausing on the middle pose. Does the ear lead read as a sound outside? The turn and the planted feet carry the beat. The lid still slides across the eye like a painted surface in the drowsy pose. Try articulated lids over a recessed cornea and check the blink from the side.
2. Check muzzle width and compare the size of the forepaws with the hands in the casting reference. Duchess sits taller and narrower than the curled reference. The toes are distinct but too evenly divided. Break up the light tips, sculpt asymmetric pressure at the knuckles and check the edge of the far paw against the cushion from below.
3. Scrub the whiskers and backlit ruff at native size. Fine hairs can sparkle. The bib falls in larger clumps than the reference and the tail is a posed curl. Compare a small strand patch at the cheek against the existing cards under both TV phases.
4. Return to the wide. The empty seat, bright forecast, clean joinery and stiff blanket make the room feel staged. Judge the framing again with a clothed, breathing Jack and paired cheek, hand and cushion deformations before expanding the opening. The build has no human contact shot yet.
