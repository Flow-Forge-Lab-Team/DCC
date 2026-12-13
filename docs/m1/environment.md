# The Apartment · M1.2

**FLO-5162 · Mac Development · 2:17 a.m.** The offline app opens in the living room. Follow the pool of light past the chair into the kitchen. The front door is down the parallel hall. Turn the other way for the bedroom and bath. Listen for the compressor near the fridge and a passing engine beyond the sash.

## Inspect the build

Run `scripts/try main` after merge or `scripts/mac --play` in this checkout. See [Mac prerequisites](../../M0.md#run-locally). The staged editor project imports [local maps](../assets.md), synthesizes two mono loops and builds shaders. The app needs neither Python nor a network connection.

| Action | Keyboard and mouse | Controller |
| --- | --- | --- |
| Enter free camera or return to the selected frame | F | Top face button |
| Fly and look | WASD and mouse | Left and right sticks |
| Descend or rise | Q or E | Left or right shoulder |
| Slow inspection or fast travel | Hold left Control or left Shift | — |
| Cycle wide, sill, clock, kitchen, reverse, bedroom, bath | Space | Bottom face button |
| Return to the wide | R | — |
| Quit | Escape | — |

Free flight disables depth of field and has no collision. It can cross walls and leave the set. Reset if you lose the room. These are development controls. No playable apartment exploration is planned for the story.

## Visual review

| M1.1 concept, for direction only | M1.2 packaged Mac, in engine |
| --- | --- |
| ![Concept with the sleeping man and listening cat](apartment.png) | ![Unoccupied living room, shoulder of television at left](environment/ApartmentWide.png) |

The foreground screen and tool tray lead to the worn moss sofa. The warm doorway sits beyond it and the cool window separates the back cushions from the street. In the concept the faces hold the eye. Here the empty seat, moving weather and lit doorway compete for attention. The foreground table and TV take up more of the shot. Compare the [second light phase](environment/ApartmentSpill.png) with the wide and the [free camera](environment/FreeCamera.png) with the [reverse](environment/Reverse.png). The reverse reveals the animated storm cells and the speaker cabinet.

| M1.1 packaged insert | M1.2 packaged insert |
| --- | --- |
| ![Original sill](sill.png) | ![Sill in full room](environment/Sill.png) |
| ![Original clock](clock.png) | ![Clock in full room](environment/Clock.png) |

The same 39° and 34° lenses retain the 17.4 cm case and 10.57 cm mug. The wider sash now frames a branch. The first room test reflected the TV directly across the digits. Reducing the light’s specular contribution brought back the black face and orange numerals. The new mug has a darker handle. Inspect the edge of the glaze and the lead behind the case.

[Kitchen](environment/Kitchen.png) · [Bedroom](environment/Bedroom.png) · [Bathroom](environment/Bath.png)

**Remaining visual gaps.** The blanket is a fixed folded surface. It needs a second pass when the resting pose is known. Compare the sharp cast shadows, clean cabinet edges, repeated props and simple distant windows with the softer contact, surface wear and street depth in the concept. The bathroom mirror has a metallic finish without a live reflection. The exterior is a view from the apartment. It does not join the courtyard route.

## Character preparation

The [casting, sleep and listening studies](README.md) remain targets. The empty upholstery makes the compression, contact areas and lighting visible for review. No final actors, rigs or character motion ship here.

* **Jack.** Fit an original 188 cm mesh to the left seat in the oatmeal thermal, boxers and one sock. Start with shoulder weight. Sculpt paired corrective shapes at cheek and cushion, then fingertips and wool. Anchor the hand while the chest moves. Check the tired eyes, beard shadow and cuff against [the close shots](jack.png).
* **Duchess.** Test the back cushion at the window with both paws planted before moving her head. Key the left ear first, eyes second, chin last. Hold the silver ruff, asymmetrical whiskers and tufted silhouette against the window at the wide exposure. Compare skinned cards with a close-only strand groom for temporal shimmer, frame time and memory on the packaged Mac.
* **Zero-cost prototype.** The installed Blender 5.2.1 Rigify human and cat templates supply starting skeletons. They still need original sculpts, fitted bones, weights and facial controls. Bake deformation keys for Unreal, then check contact in Sequencer. Local MetaHuman Creator lacks the optional core data. Leave it outside the build until the [setup requirements](https://dev.epicgames.com/documentation/metahuman/getting-started-with-metahuman-creator-in-unreal-engine) and character test justify it.

## Reproduce the measurements

Run `scripts/check` and `scripts/mac --test`. The packaged checks replay the M0 rescue, then verify the apartment view target, moving snow, varying TV light, free flight, simulated mouse look, restoration, framing cycle and capture writes. Look for `Rescue test passed` and `Apartment test passed` in the session logs. Find the PNGs in the [sandbox capture folder](../../M0.md#packaged-route).

Run once per resolution from the directory containing the app. Change both dimensions together. For the nine unedited 1920 × 1080 PNGs above, remove `-NoApartmentShots` and `-NoSound`.

```sh
/usr/bin/time -l ./Undercast.app/Contents/MacOS/Undercast -ApartmentTest -NoApartmentShots \
  -unattended -windowed -ForceRes -ResX=1920 -ResY=1080 -NoSound -NoSplash -stdout \
  '-ExecCmds=r.DynamicRes.OperationMode 0,r.ScreenPercentage 100,r.SecondaryScreenPercentage.GameViewport 100'
```

Apple M5 Max, 36 GiB, macOS 27.0, Unreal 5.8.2, Metal SM6, TAA, fixed exposure, motion blur off. The table uses time between pawn ticks for about eleven seconds after two seconds of warmup. It includes the camera moves and cuts. No screenshots or sound during timing. Both the viewport and Unreal’s render counters must report the requested size. For comparison the default 1440 × 900 smoke test rendered at 1253 × 783.

| Native resolution | Frames / seconds | Mean fps | p95 / max ms | Mean game / render / GPU ms | Max RSS / peak footprint MiB |
| --- | --- | --- | --- | --- | --- |
| 1440 × 900 | 1320 / 11.000 | 120.0 | 9.30 / 9.69 | 0.57 / 8.33 / 6.59 | 793 / 3037 |
| 1920 × 1080 | 660 / 11.000 | 60.0 | 16.98 / 18.75 | 0.67 / 16.66 / 13.31 | 798 / 3051 |
| 2560 × 1440 | 660 / 11.000 | 60.0 | 16.93 / 49.90 | 0.69 / 16.66 / 13.33 | 800 / 3127 |

The 49.90 ms interval did not recur in two more 1440p runs. Both averaged 60.0 fps with p95 of 16.96 and 16.95 ms and maxima of 20.47 and 24.02 ms. Keep the outlier visible. The separate 1080p capture run reached 243.39 ms with sound and screenshots on. CoreAudio warned while querying the sample rate, then initialized stereo output buffers.

The standalone app occupies 885 MiB on disk. Game, render and GPU numbers are Unreal's per-frame counters sampled from the game thread. They can overlap, include pacing waits or lag a frame. The mean is a short observation under macOS presentation limits. It does not establish sustained performance with characters or fur. Hardware controller feel and the spatial mix still need a listening and play pass.

**Recovery.** Restored all ten source maps, code, scripts and the concept wide from the Git index on 2026-12-13 and verified byte equality. A clean Mac cook regenerated the maps, shaders and both loops. The screenshots and measurements came from the standalone copy.
