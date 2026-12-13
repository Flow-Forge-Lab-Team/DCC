# The Apartment · M1.4

**FLO-5170 · Mac Development · creative review pending**

Jack sleeps at the end of the sofa. Watch the placket rise and settle as Duchess listens. His hands should carry weight through the pads of the fingers without moving with the chest. The two characters are separate studies in the same room. Story and play remain unchanged.

## Inspect the build

Run `scripts/try main` after merge. The [apartment controls](environment.md#inspect-the-build) and [courtyard](../../M0.md) are unchanged. Space cycles the seven original views and the [four listening views](listening.md), then Jack, Hand and Pair. R returns to the wide. F toggles free flight. Launch the packaged executable with `-Portrait=5`, `-Portrait=6` or `-Portrait=7` for the three new cameras.

| M1.1 concept | M1.4 packaged Mac |
| --- | --- |
| ![Apartment target](apartment.png) | ![Apartment wide](sleep/ApartmentWide.png) |
| ![Face and hand target](jack.png) | ![Jack on the bolster](sleep/Jack.png) |
| ![Face and hand target](jack.png) | ![Fingers and blanket](sleep/Hand.png) |
| ![Listening target](duchess.png) | ![Duchess listens](sleep/Duchess.png) |

[Both characters](sleep/Pair.png) · [Second TV phase](sleep/ApartmentSpill.png) · [Eyes](sleep/Eyes.png) · [Paws](sleep/Paws.png)

The PNGs are unedited Unreal captures. Watch [the two-shot](sleep/Pair.mp4), [the room](sleep/Wide.mp4), [Jack](sleep/Sleep.mp4), [contact](sleep/Contact.mp4) and [Duchess](sleep/Listening.mp4). Each clip is nine seconds of consecutive fixed-step frames encoded as silent H.264. Fixed-step capture shows timing and movement. Use the live measurements below to judge frame rate.

## What the package does

Blender evaluates the fitted armature twice. The thermal stores the change between rest and inhale as a three-component vertex offset. Unreal blends over 112 frame intervals at 24 fps with a longer exhale. The head and hands stay still. Only the posed mesh, surface maps and movement deltas ship. The armature, source character archives and concept images stay out of the package.

The first render exposed a gap around each cuff, widely splayed fingers and part of a knee through the throw. Matching the hand pivots to the shorter arms, stitching the cuffs, lowering the shoulders and reshaping the fabric changed the silhouette. An intermediate cook silently used a default shader for skin. The packaged smoke test now checks the material log for that failure.

The throw uses a 3 mm grid around the hands. The bake fits cloth under the palms and fingertips, smooths the folds, then casts rays up to the final triangles from underneath each distal pad. The test requires at least 16 samples within 2.5 mm of the blanket per digit and checks the tightest clearance. Arms, garment, blanket and bolster are specific to this pose. There is no live cloth solver.

Duchess has more short hairs over the toes, less even separations between pads and finer direction changes on the eyelids. Her timing and the ear-first listening gesture are unchanged.

## What still looks wrong

The wide carries the pose better than the inserts. From the hand camera, a dark trough follows the fingers and makes some pads look suspended even when the surfaces touch. The fingers still lie too evenly, the nail borders are too sharp and the cuff reads like a tight tube. In the face shot, the fringe breaks into spikes, the beard has a hard upper edge, and the gap between the lips is flat. The cheek needs more compression into the bolster. The shirt follows the torso too closely. Jack still falls short of the M1.1 target.

Treat this version as a staging reference. The next character test should start with a rigged human. Keep the camera positions, cushion landmarks, motion timing and capture route. Before refining the likeness, pose a single hand from the side, then test the same pose from the front and below.

The clean index export matched all four source checksums. Its apartment and portrait tests passed, including the skin shader check. The courtyard keyboard test timed out at reset and once during the initial walk. Both an offscreen rerun and the original windowed command passed on the same app. No courtyard code changed. The intermittent timeout remains unexplained.

## Recovery

Use the [M0 prerequisites](../../M0.md#run-locally), Blender 5.2.1 with bundled NumPy and glTF support, and the [catalog](../assets.md). The packaged app needs none of the authoring tools. The M1.3 [editable rig command](listening.md#jack) still writes a wire fit. Use an output directory with the staged Apartment and Content/Cast folders to bake geometry instead. The Mac script sets this up.

Restore the revision into a clean directory on SamsungDev, then run the following from its root.

```sh
shasum -a 256 Art/Characters/*
scripts/check
scripts/mac --test
```

```text
95e294340f39bfc22b25e1062c3788d4339a13bb0c3844d8bcdeeb4ff08fb8b6  Art/Characters/Complexion.jpg
a62afade26f42583b420b4e501c9c0daee19329a7aabf2949d54dc231bdaf5cd  Art/Characters/Fit.json.gz
d40f76e4aa40933adaf8c681e57e337c29b1b17595aed8cc4bc22472759b3f83  Art/Characters/MaineCoon.glb
73b843646ff50d5bfa7980511acc490fb48b8cb19f2e4c589c714eb24c2c4ce4  Art/Characters/Sleep.json.gz
```

The source archive for the diffuse was makehuman_system_assets_cc0.zip, SHA-256 `b542127a8e25547c7c29c19f2d1d2adb9a664c80396ecd694095dbc8028a0107`. The middleage_caucasian_male folder contains the 2K lightskinned male diffuse. Strip metadata and encode at JPEG quality 93. Only the processed texture is required for restoration.

Sleep.json.gz stores the body group’s per-corner UV pairs from the same MPFB base as Fit.json.gz, followed by a map from vertex index to offset. The offsets combine the caucasian male young and old macrodetails at 77% and 23%, both eye closure units at 102% and the mouth open unit at 6.8%. Convert XYZ to X, −Z, Y, add (0, 0.038, −0.80) and blend in over base heights 5.45–6.17 in the source units. Round to five decimals. The rig builder applies these edits before posing. No external downloads are part of the build.

## Measurement

Repeat the [native M1.2 route](environment.md#reproduce-the-measurements) at both resolutions with 100% primary and secondary scale. For screenshots remove `-NoApartmentShots` and `-NoSound`, then repeat with `-PortraitTest` alongside `-ApartmentTest`. For video replace the test flags with `-DumpMovie -UseFixedTimeStep -FPS=24 -Seconds=10 -NoSound` at 1280 × 720, adding the portrait number when needed. Collect new MovieFrame PNGs from the [sandbox](../../M0.md#packaged-route) on SamsungDev and encode 216 frames after the first 14.

Apple M5 Max, 36 GiB, macOS 27.0, UE 5.8.2 Development, Metal SM6, TAA, fixed exposure, no motion blur. The app occupies 906.0 MiB on disk, up from 895.2 MiB. Both viewport and internal render counters matched. The seven-view route samples about 11 seconds after two seconds of warmup. Sound and screenshot writes were off for timing.

| Resolution | Build | Frames / seconds | Mean fps | p95 / max ms | Game / render / GPU ms | Max RSS / peak footprint MiB |
| --- | --- | --- | --- | --- | --- | --- |
| 1920 × 1080 | M1.3 | 660 / 11.000 | 60.0 | 16.99 / 20.93 | 0.69 / 16.66 / 13.38 | 987 / 3259 |
| 1920 × 1080 | M1.4 | 660 / 11.000 | 60.0 | 16.98 / 22.51 | 0.69 / 16.66 / 12.72 | 1149 / 3604 |
| 2560 × 1440 | M1.3 | 660 / 11.000 | 60.0 | 16.95 / 18.12 | 0.68 / 16.66 / 13.49 | 983 / 3388 |
| 2560 × 1440 | M1.4 | 657 / 11.000 | 59.7 | 17.81 / 51.90 | 1.71 / 16.74 / 14.66 | 1138 / 3680 |

The game, render and GPU counters overlap and can include presentation waits. The 60 Hz limit hides spare capacity.

The route spends little time near Jack. For a separate fixed portrait, replace the test flags with `-Portrait=5 -csvCaptureFrames=600 -csvCompression=0 -Seconds=17` at the same requested sizes and scales. These are Unreal CSV FrameTime and GPUTime over the last 480 of 600 samples. M1.3 had no Jack portrait.

| Portrait window | Mean fps | p95 / max ms | Mean GPU ms |
| --- | --- | --- | --- |
| 1920 × 1080 | 60.0 | 16.91 / 21.02 | 14.09 |
| 2560 × 1440 | 60.0 | 16.88 / 17.35 | 15.31 |

Jack and the blanket add four sections with 580,224 triangles, including 330,132 for hair, brows and stubble and 165,996 for cloth over the lap. Duchess uses 469,108 triangles with 74,000 curved cards. Their staged data occupies 36.9 and 32.8 MiB respectively before compression. Render buffers and CPU mesh copies add to that footprint. A 2K skin diffuse adds about 2.7 MiB with BC1 and mipmaps, or 5.3 MiB at eight bits per pixel. Check actual texture residency before increasing resolution.

This build keeps the same meshes on every lens. Compare reduced hair density in the wide, simplify the underside of the throw and use separate close and room levels of detail before adding more groom layers. The blanket grid is already coarser away from the fingertips. Keep the native scene tests on Apple Silicon even if another GPU is used for art preparation.

## Next creative review

1. Compare the hand insert with a relaxed hand resting over a folded towel under side light. Match the ends of the fingers, the separate arc of the thumb and the compression of the cloth. Judge the palm from below using free flight. A small measured gap says little about a convincing gesture.
2. Compare a complete [MetaHuman UE Optimized High assembly](https://dev.epicgames.com/documentation/metahuman/assembly?application_version=5.8) under the same portrait, contact and wide cameras. Keep the head and hands on one body. Inspect the lids, knuckles, skin and groom before choosing the more expensive Cine version. Record 1440p frame time and peak memory for each. The [Creator setup](https://dev.epicgames.com/documentation/metahuman/getting-started-with-metahuman-creator-in-unreal-engine) needs optional Core Data and network services for rigging and textures. The plugin is present on the test machine, but its Optional folder is absent. No cloud service was used to build Jack.
3. For fully local work, sculpt the individual pads, wrist tendons, cheek and closed lids in the pose. Fit a separate sewn thermal with slack at the elbow, and groom overlapping locks at the temples. Mirror the same changes in the other views before accepting the close-up.
4. Watch Duchess in motion under both TV phases. The ear and gaze remain the strongest cues. Check the painted transition over the iris and how easily the toe shapes read through the thicker coat. Try separate lid geometry next.
