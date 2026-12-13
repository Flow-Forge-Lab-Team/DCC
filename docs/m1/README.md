# The Apartment · 2:17 a.m.

This page records M1.1 at FLO-5161. For the current build and controls see the [M1.2 apartment review](environment.md).

The first M1 build tests one detail from the opening. Can the player tell that someone lives here, that it is cold outside and that the TV is still running? Hold the camera still long enough to watch the light change. Judge this shot before expanding the room.

## Concept art · awaiting creative review

![Proposed Jack and Duchess casting and contact study](cast.png)

Check Jack's tired eyes, uneven stubble, hands and working build. Check Duchess's scale against his forearm, the shape of her muzzle, green eyes and silver ruff. This is a casting and contact reference. The long shorts are a wardrobe variation. Keep the scripted boxers and single sock for the opening.

![Sleep and hand contact reference](jack.png)

Jack's cheek should flatten against the cushion. Let his fingers sink into the blanket. The pale ring mark is a proposed detail for his recent separation.

![Duchess listening from the sofa](duchess.png)

Duchess hears a passing engine. Move one ear before she raises her chin. Keep both paws planted as the weight shifts. Judge the eyes and whiskers at the same exposure as the wide.

![Proposed composition of the living room, with Jack asleep and Duchess listening](apartment.png)

Keep the kitchen door as the warm source, the TV as moving fill and the snowy window as separation for Duchess's ears. The clock and mug locate the insert in the wide. These are [generated studies](prompts.md). The build uses no concept images.

## Packaged Mac study

Run `scripts/try 5` to reopen this study. Space or the bottom face button cuts between the sill and clock. Escape quits. These are development inspection controls. Use `-Courtyard` to return to [M0](../../M0.md).

![Packaged Unreal frame of the sill](sill.png)

Compare [the same framing two seconds later](spill.png). Watch the moving flakes beyond the lower sash, then the change in the blue reflection on the mug. The display should stay legible through both phases. The light comes from an off-camera rectangle standing in for the broadcast.

![Packaged Unreal clock close-up](clock.png)

The clock, ceramic profile, handle, sash, glass and exterior lights are real-time geometry. The 17.4 cm case and 10.57 cm mug set the scale. The clock holds at 2:17 for this study. The two lenses use horizontal fields of view of 39° and 34° with focus on the sill and the face respectively.

**Still open.** The regular snowbanks and clean edges give away the model. Check the sharpness of shadows under both props and the depth of the glass. The [M0 courtyard](../../M0.md) proved movement and rescue, but its hard-edged lighting and primitive figures cannot establish the standard for skin, fur or contact. Review the cast first, then the room and insert. Continue with the full room blockout, on-screen weather, spatial fridge and traffic sound, then performances in the same light. Hold gameplay expansion for the apartment review.

## Reproduce the study

Use the [Mac prerequisites](../../M0.md#run-locally). The stock editor Python plugin builds materials in the disposable staged project. Use that project for editor inspection. A bare source checkout has no generated materials. The packaged game runs offline without Python. No paid assets, runtime services or new subscriptions.

`scripts/mac --test` runs the courtyard, then checks the apartment view target, moving snow, varying light, Space in both directions and screenshot writes. Find `test.log` and `apartment.log` in the printed session directory. Look for Sill, Spill and Clock PNGs in the [sandbox capture directory](../../M0.md#packaged-route). From the app's folder, use this command to measure without capture stalls.

```sh
/usr/bin/time -l ./Undercast.app/Contents/MacOS/Undercast -ApartmentTest -NoApartmentShots \
  -unattended -windowed -ResX=1440 -ResY=900 -NoSound -NoSplash -stdout
```

### FLO-5161 · Mac Development

UE 5.8.2, Metal, Apple M5 Max, 36 GiB, macOS 27.0, 862 MiB package. Windowed, TAA, default render scaling, fixed exposure, motion blur and sound off. The PNGs above are unedited 1440 × 900 captures. The test samples wall time between pawn ticks for about seven seconds after two seconds of warmup. It includes both camera cuts. Compare runs without capture for pacing.

| Viewport | Samples | Mean fps | p95 | Slowest | Max RSS / peak footprint |
| --- | --- | --- | --- | --- | --- |
| 1440 × 900 | 840 | 120.0 | 8.77 ms | 10.59 ms | 725 / 2433 MiB |
| 1920 × 1080 | 420 | 59.9 | 17.06 ms | 17.39 ms | 724 / 2454 MiB |
| 2560 × 1440 | 420 | 59.9 | 17.08 ms | 17.33 ms | 724 / 2477 MiB |

For the larger windows add `-ForceRes`, change both dimensions and check the last `systemresolution` lines in stdout. Without it Unreal reported 1500 × 1125 for both requests. With three screenshots at 1440 × 900 the slowest interval rose to 129.75 ms. These brief runs cover only the insert. Internal pixel count, sustained GPU cost and performance with actors remain unverified.

One earlier rapid relaunch exited before the game log opened. The macOS stack showed Unreal's memory tracker in AppKit activation. Five subsequent uncaptured launches passed. The cause remains open. The M0 check also missed its route once with the camera turned away. The test now restores the initial view before walking and passed in both subsequent builds.

### Restore check

On 2026-12-13 all four concept PNGs matched byte for byte after checkout from the Git index into a clean directory. Restore this revision for the originals. The [catalog](../assets.md) links the inputs. A fresh Mac package regenerated both materials, and the three frames above came from the final staged executable using that cook.
