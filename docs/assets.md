# Asset catalog and recovery

Target **$0 additional spending**. Check owned resources, included subscription allowances, free licensed libraries and custom Blender or Unreal work first. For a paid proposal, show price, alternatives tried, limitations, expected improvement and recurring costs. Obtain individual approval before purchasing.

## Register an asset

Add a row when selecting a source. Include approved concept references, audio and generated work. Keep personal information, keys, receipts and private download links outside the repository. Use a public source URL or a non-sensitive library reference.

| Asset ID and category | Origin and version | License and credit obligations | Source location and changes | Unreal destination | Quality, cost and approval | Backup and restore check |
| --- | --- | --- | --- | --- | --- | --- |
| M1-cast, M1-room, M1-sleep and M1-listen · concept v1 | Built-in OpenAI ImageGen, [inputs](m1/prompts.md) | Original generated studies for project review, no third-party source images | [Cast](m1/cast.png) informed [room](m1/apartment.png), both informed [sleep](m1/jack.png) and [listening](m1/duchess.png). Unchanged PNGs | Reference only, excluded from cook | $0 additional, proposed | Git originals, [restore check](m1/README.md) |
| M1-sill · insert v1 | Project geometry and shaders, UE 5.8.2 basic shapes and Procedural Mesh Component | Project source, engine components under the Unreal license, no separate asset pack | [Model and lights](../Source/Undercast/Apartment.cpp), [material recipe](../scripts/apartment-materials.py) | Runtime pawn, /Game/Apartment in staged project | $0 additional, [packaged review](m1/README.md) pending approval | Regenerate from Git with `scripts/mac --test` |
| M1-room · geometry, lighting, weather and room tone v2 | Original UE 5.8.2 work, engine meshes and Procedural Mesh Component | Project sources and Unreal license | [Set](../Source/Undercast/ApartmentRoom.cpp), [camera and light](../Source/Undercast/Apartment.cpp), [shaders and mono loop recipes](../scripts/apartment-materials.py) | Apartment pawn and /Game/Apartment | $0 additional, [environment review](m1/environment.md) pending | Rebuild from Git with `scripts/mac --test` |
| M1-finishes · five scan pairs | Poly Haven [floorboards](https://polyhaven.com/a/old_wooden_floor_02) and [worn table](https://polyhaven.com/a/wood_table_worn) at 2K, [plaster](https://polyhaven.com/a/grey_plaster), [wool](https://polyhaven.com/a/poly_wool_herringbone) and [linen](https://polyhaven.com/a/rough_linen) at 1K | [CC0](https://polyhaven.com/license), no required attribution | [Diffuse and DX normal JPEGs](../Art/Apartment) with metadata stripped losslessly. World projections, tints, roughness and plaid in the shader | /Game/Apartment/Surfaces | $0, environment study | Source files in Git. Editor import during Mac build |
| M1-Duchess · base | [Mint Maine Coon](https://mint.gg/free-3d-models/maine-coon-cat), Mint Modeler library GLB, 2026-12-02 | CC0 1.0, modification and redistribution allowed, no credit required | [Original GLB](../Art/Characters/MaineCoon.glb), including three embedded maps. Only the diffuse enters the game | Staged Tabby texture and Cast/Duchess.bin | $0, static source adapted for this study | Git original, [checksums and restore](m1/listening.md#recovery) |
| M1-Duchess · posed coat and performance | Original [Blender recipe](../scripts/duchess.py), [motion](../Source/Undercast/Listening.h), [Unreal shaders](../scripts/apartment-materials.py) and [mesh loader](../Source/Undercast/Duchess.cpp) | Project work with CC0 base, Unreal components under engine license | Lowered pose, silver coat, ear tufts, guard hairs, eye surfaces, toe folds, timed movement | /Game/Apartment and staged Cast data | $0, [packaged study](m1/listening.md), review pending | Regenerate with scripts/mac --test |
| M1-Jack · fitting topology | [MPFB data at 0bf1118](https://github.com/makehumancommunity/mpfb2/tree/0bf1118c5918b60c6f86c7ad7f05fa3cf1012613/src/mpfb/data), [bundled asset license §C](https://github.com/makehumancommunity/mpfb2/blob/0bf1118c5918b60c6f86c7ad7f05fa3cf1012613/LICENSE.md) | CC0 base, rig and weights. No add-on code used | [Fit.json.gz](../Art/Characters/Fit.json.gz), body faces and positions only, standard joint positions, rolls, parents and body weights rounded to six decimals | Rig stays in Blender, evaluated surface enters Cast/Jack.bin | $0, pose study, no likeness approval | [Rebuild the Blender scene](m1/listening.md#jack) |
| M1-Jack · expression and skin | [MPFB targets](https://github.com/makehumancommunity/mpfb2/tree/0bf1118c5918b60c6f86c7ad7f05fa3cf1012613/src/mpfb/data/targets) and [MakeHuman system pack](https://static.makehumancommunity.org/assets/assetpacks/makehuman_system_assets.html) | CC0 data per MPFB §C and the skin material declaration | [Face deltas and UVs](../Art/Characters/Sleep.json.gz), [2048² diffuse](../Art/Characters/Complexion.jpg) with metadata removed | Cast/Jack.bin and /Game/Apartment/Surfaces | $0, no add-on runtime | [Derivation and restore](m1/sleep.md#recovery) |
| M1-Sofa · sleep and contact | [Fitting rig](../scripts/jack-fit.py), [posed surfaces](../scripts/sleep_bake.py), [material graphs](../scripts/apartment-materials.py) | Project work on CC0 sources above | Posed character, hair, thermal, fitted throw, arm support, denser paw coat and lid texture | /Game/Apartment and staged Cast data | $0, [review pending](m1/sleep.md) | scripts/mac --test |
| Rescue · courtyard, portrait and cat | Original ImageGen illustrations, [art notes](rescue.md#sources-and-recovery) | Generated for the project, no third-party game art | Art/Rescue/Court.png, Voice.png, Duchess.png, Ride.png and the portrait-derived Art/Characters/JackTurn.png | Cast/Rescue, turnaround baked into Jack.png | $0, playable study | Restore the PNGs from Git |
| Rescue · player, dialogue and sound | [Blender pose generator](../scripts/rescue-poses.py), raster labels, original synthesized snow cues and existing street loop | Original work with rendered system type | Art/Rescue/Lines.png and Soft.png, scripts/apartment-materials.py | Cast/Rescue and Apartment/Surfaces | $0, visual review open | [Restore and test](rescue.md#sources-and-recovery) |
| Night · backgrounds and survivors | Built-in OpenAI ImageGen, original [scene briefs](night.md#sources-and-recovery) and existing project paintings | Generated project studies, no external game art | Ten PNGs under Art/Rescue, including the separate jacket state and the two-by-two character sheet | Cast/Rescue | $0 additional, review open | Git originals and [source checksums](night/sources.sha256) |
| Night · player and sound | Project Blender rig, portrait turnaround and original PCM synthesis | Original work, Unreal components under engine license | scripts/rescue-poses.py and scripts/apartment-materials.py | Cast/Rescue/Overhead.png and Thermal.png, Apartment/Surfaces audio | $0 additional, review open | Regenerate with scripts/mac --test |
| Sump · chamber and cutouts | Original ImageGen studies, [brief and recovery](sump.md#sources-and-recovery) | Project illustrations, no external game assets | Art/Rescue/Sump.png and Works.png | Cast/Rescue | $0 additional, review open | Git originals and [checksums](sump/sources.sha256) |
| Sump · poses and audio | Project Blender rig, existing portrait and original synthesized cues | Project work with existing cast sources above | scripts/rescue-poses.py and scripts/apartment-materials.py | Cast/Rescue/Fight.png and Fight.bin, Tumble.png and ThermalTumble.png, Apartment/Surfaces | $0 additional, playable study | Restore the two rolls from Git. Regenerate the fight poses and cues with scripts/mac --test |
| Underworks · landing and walk poses | Built-in OpenAI ImageGen with project lift and pump floor references, [brief and comparison](underworks.md#landing-art) | Project illustration and Blender rig, no external art | Art/Rescue/Landing.png, scripts/rescue-poses.py | Cast/Rescue/Landing.png and ThermalWalk.png | $0 additional, packaged comparison complete | Git original and pose bake via `scripts/mac --test` |
| Underworks · pump keeper | Built-in OpenAI ImageGen, [brief and comparison](underworks.md#landing-art) | Original transparent illustration, no external art | Art/Rescue/Keeper.png | Cast/Rescue/Keeper.png for figure and dialogue crop | $0 additional | Git original via `scripts/mac --test` |
| Underworks · pump gallery | Built-in OpenAI ImageGen with the landing as reference, [brief and comparison](underworks.md#landing-art) | Original project illustration, no external art | Art/Rescue/Gallery.png | Cast/Rescue/Gallery.png behind the grate and inside the gallery | $0 additional | Git original via `scripts/mac --test` |
| Underworks · approaches | Four original OpenAI ImageGen backdrops based on the project’s gallery, 36° shared camera checked against the lift | Project artwork, no external art | Art/Rescue/RunIntake.png, RunNursery.png, RunScales.png and RunConfluence.png | Cast/Rescue, existing articulated cast and world cues in UnderworksFX.inl | No external asset purchase, [packaged comparison](underworks.md#five-rooms) | Git originals staged by scripts/mac |
| Underworks · playable gallery | Original project ImageGen [paired paintings](pump-gallery/README.md#sources-and-recovery), hybrid SVG HUD with existing portraits, a title drawn per room and a deeper top shadow, same rig and motions as the Spillway rendered with Jack’s oilskin | Project art and existing licensed motion sources below | Art/Rescue/GalleryCold.png, GalleryFlow.png, GalleryHUD.png, GalleryCoat0–3.png, EchoJacket.png and EchoOilskin.png | Cast/Rescue, shared 1672 × 941 room, trimmed pose sheets | $0 additional | Restore the sheets and Turns.bin from the same Git revision. Each oilskin sheet uses the corresponding Spillway take. Echo sheets contain depth-tested inlays for all four takes, cropped from the central 160 px of each pose. |
| Underworks · Spillway practice room | Project Pump Gallery painting and portrait studies from built-in ImageGen, hybrid SVG interface, original articulated cast and creatures, [KinemIQ / Quaternius motion](https://github.com/Kinemiq/free-game-animations/releases/tag/v1.0) | Project illustrations and models with CC0 base motion | Art/Rescue/Spillway.png, Drill*.png and Turns.bin | Cast/Rescue, loaded on entering practice | Local development study | Restore the baked images from Git and run `scripts/mac --test` |
| Underworks · Custodian | Original 3D press modeled from the project's painted concept in Blender 5.2.1 LTS | Project meshes, shaders and poses, no imported motion | [Custodian.png](../Art/Rescue/Custodian.png), Cycles CPU, 44 samples, 800 px square per view at 36° | Cast/Rescue/Custodian.png, 27 MiB decoded RGBA8 | [Packaged movement review](motion-review.md#gameplay-scale-comparison), $0 additional | Restore the texture and frame selection from the same revision. See [pose order](#the-custodian). |
| Opening and room voices | Original Qwen cast, mlx-community/Qwen3-TTS-12Hz-1.7B-VoiceDesign-8bit, revision f90d617, MLX Audio 0.6.11 | Original script and locally synthesized performances | Art/Voices/VC*.wav and CastLines.h, 24 kHz mono PCM | Apartment/Surfaces, one spoken line at a time | $0, offline | Restore the 118 WAVs from Git and run scripts/mac --test. The 17 earlier takes are unchanged. For the 101 additions, local Qwen3-TTS-12Hz-1.7B-Base-8bit (mlx-community, e7dd058) used original synthetic cast references and four new VoiceDesign supporting roles. No runtime model or network access. The short rescue prompts can cut off as the player advances. Menus, objectives and item descriptions remain text only. |
| Opening · skyline and rail collapse | Local Blender rigid bodies with projected opening paintings, procedural dust and locally synthesized stereo sound | Project work | Art/Rescue/CityFall.bin and Art/Apartment/CityFall.wav | Cast/Rescue and Apartment/Surfaces | Offline | Restore both files from Git and package normally. |
| Warhammer · power strike | [Kimodo SOMA RP 1.2](https://huggingface.co/nvidia/Kimodo-SOMA-RP-v1.2) motion with hand and foot constraints, retargeted locally with two-hand grip and ground correction | Project character and equipment, NVIDIA model used offline | Art/Rescue/Heavy.bin, HeavyJacket.png and HeavyOilskin.png | Cast/Rescue | Existing Colab credits | Restore the shared index with all eight power sheets. |
| Power strikes · lit bursts | Smoke, ejecta and spark simulation by [strike.py](../scripts/strike.py), 256 × 256 × 128 cells in PyTorch. The sword has sparks only | Project work | Art/Rescue/Strike.png (warhammer), Mace.png and Greatsword.png, 200 cells of 320 × 240 each. Strike.bin, Sword.bin, Mace.bin and Greatsword.bin, 260 sparks × 70 steps of four 16-bit floats each | Cast/Rescue, drawn by StrikeFX.inl and lit by Stage.cpp | Local run, about 25 s per weapon on the development Mac | Restore each weapon’s files from Git together. They share one clock. A repeat run gives the same sparks and matches the smoke to within GPU rounding. |
| Underworks and Sump · relief for strike light | Depth estimated offline with [DA3MONO-LARGE](https://huggingface.co/depth-anything/DA3MONO-LARGE), revision f465978, then fitted to the floor by [relief.py](../scripts/relief.py), at 36° in the Underworks and 50° in the Sump | Apache-2.0 model, project paintings | Art/Rescue/Relief, one 16-bit depth and one normal and roughness map per room | Cast/Rescue/Relief | Local run. The floor fits its plane within 6 cm | Restore from Git. Bake again after repainting a room. |
| Sword, mace and greatsword · power strikes | Kimodo SOMA RP with numeric constraints, project rig and local grip correction | Same offline model as the hammer, project characters | Art/Rescue/Power*.png and Heavy.bin | Cast/Rescue | Existing Colab credits shared with the two effects below | Restore all four weapons together. |
| Custodian · stamp | Simulated exhaust, dust, debris and sparks | Project work | Art/Rescue/PressSteam.png | Cast/Rescue | Same run | Restore with the stamp clocks and furnace draw. |
| Intake · valve release | Shallow-water simulation, ballistic spray and local foam composite | Project work | Art/Rescue/Undertow.png and Current.png | Cast/Rescue | Same run | Restore both sheets with the lane projection. |
| Power hits, press and jet | Local synthesis, stereo 48 kHz | Project work | Art/Apartment/Power*.wav, PressImpact.wav and Undertow.wav | Apartment/Surfaces | Local | Reimport with scripts/apartment-materials.py. |
| Mushroom Beds · planter spores | Buoyancy and drifting particles simulated with CuPy and composited locally | Project work | Art/Rescue/BedSpores.png | Cast/Rescue | Existing Colab credits | Restore the sheet from Git. The separate puffball effect below signals damage. |
| Mushroom Beds · spore cloud | Original procedural particles and curling dust, projected at 36° | Project work | [SporePuff.png](../Art/Rescue/SporePuff.png), 24 cells of 448 × 304, six per row, feet at (224, 172) | UnderworksFX.inl, 0.65 s from release | Local render | Restore the baked sheet from Git. The front travels from 12 to 169 floor units in 155 ms. |
| Spillway · trails and contact cues | Project effects drawn at runtime and original synthesized audio | Project work | SpillwayScene.cpp and scripts/apartment-materials.py | Silver, Knock, Bronze, Hammer and Spores in Apartment/Surfaces | Local development study | Rebuild with `scripts/mac --test` |
| Underworks props · barrel, crate and lantern v1 | Original [Blender 5.2.1 recipe](../Art/Underworks/Props/props.py), [study](underworks-props.md) | Project work, no third-party meshes, textures or images | Art/Underworks/Props: recipe, renderer, restore check and manifest. GLBs are regenerated, not stored | Not imported. Candidate static props | $0, review open | `restore.sh` against [manifest.json](../Art/Underworks/Props/manifest.json) |

A planned character or candidate library is not an imported asset. For generated material, record the tool, repeatable inputs where permitted and source edits. Evaluate geometry, rig, materials, texture memory, distance behavior and frame cost as applicable. Verify usage rights before sharing files.

## Spillway at gameplay scale

| Freight lift · packaged Mac gameplay | Spillway · packaged Mac gameplay |
| --- | --- |
| [![Jack at the lift](night/Lift.png)](night/Lift.png) | [![Jack's amber arc with the HUD hidden](night/Arc.jpg)](night/Arc.jpg) |

Both captures are 1920 × 1080. The wider camera keeps the lift's warm metal highlights and cool shadows while fitting the pair and seven creatures. Compared with the [first shared flash](night/Spillway.jpg), the silver streak, blue fragments, amber crescent and low cracks separate the four actions at contact. Jack is smaller than in the opening. His hands are hard to read against a creature and the sword streak is the easiest to miss. Keep this in practice until a pair can identify the actions from the couch without the HUD.

In the [puffball capture](night/Crossfire.jpg), the Cindermaw recoils out from behind the cap and the orbiting stars identify the stunned creature. Orange lane arrows and purple rings remain visible with the HUD hidden. The lower cap fades when Jack stands behind it, so the shape of the ring matters more than the cap's color during the lure.

Jack uses 24 body bearings at 15° intervals during chapter exploration and the first story fight. In training and the five-room Underworks run he turns in 7.5° steps when idle or running and 15° steps during attacks and rolls. Story head portraits, fixed blocking and the standalone courtyard retain the eight compass views. The chapter bake keeps the eight anchor rows first, then two intermediate rows per sector. The fight bake puts the extra thermal poses last. In training and the five-room run, Duchess also has 24 bearings. The analog stick has a radial dead zone of 0.14. Movement uses the full input direction.

The game renders each angle from the 3D pose and stores only the rectangle containing visible pixels. Each 8-byte record in `Turns.bin` holds little-endian 16-bit atlas X and Y, byte width and height, then byte offsets into the original cell. Each bank has 4,224 records. Jack's 208 × 192 cell has its ground pivot at (104, 137) to fit the greatsword at full extension. Duchess uses 192 × 192 at (96, 137) and the crystal inlay uses the central 160 × 160 at (80, 121).

| Bank | Contents | Pose order |
| --- | --- | --- |
| 0–3, 4–7 | Jacket, then oilskin. Each has sword, mace, greatsword and warhammer. | 48 views × 66 poses, then 24 views × 44 actions |
| 8 | Duchess | 24 views × 64 slots, padded to the same bank length |
| 9–12, 13–16 | Jacket and oilskin crystal inlays | Same indices as the matching weapon |

Jack’s first 3,168 records hold six idle poses, then 20 each for walking, jogging and sprinting in each direction. Foot contact comes half a cycle apart. Advance the loop by distance covered on the ground, including the depth correction. A full cycle covers 100, 154 or 194 ground units, respectively. Keep the phase on turns and speed changes. The [motion review](motion-review.md) shows the stride at the shared camera angle.

The [field kit](underworks/FieldKit.jpg) uses a separate close render of the third idle pose from the same rig. Restore `Art/Rescue/KitPoses.png` with the pose sheets. The four columns follow weapon order. The first two rows show the in-hand and comparison views in the jacket. The last two repeat those views in oilskin. Each 600 × 360 cell draws at 300 × 180 in the panel, independent of room zoom.

Each of Jack’s 24 action views has 24 poses for a single swing, with contact at pose 13. The next 20 poses show push-off, inversion and landing. Both takes begin and end at the third idle pose of the matching travel view. Jack steps into a wider brace under load, then brings his boots back under his hips. A separate weapon transform keeps the grip on the handle through inversion. The second hand returns to the heavier weapons on landing. Tumble.png and ThermalTumble.png hold the high-camera roll at 50° in 24 rows of 20 cells. Duchess retains six idle, fourteen stride, sixteen pounce and twelve dodge poses per direction. The seventh pounce pose marks contact.

On entry the game decodes the four equipped-outfit sheets alongside the room and creates their textures on the game thread. It releases the references on exit. Run `scripts/mac --test` and compare the five `Spillway` and four `Crossfire` captures in the desk exercise with `NightLift`. The three `Controllers` captures show one pad, zero pads and two pads in that order. The exercise uses writable Apple controller snapshots with sound disabled. Pairing, latency and audio balance on the couch still need a physical playtest.

## Charged hammer, planters and skyline

Power strikes keep the same damage and recovery clocks in practice and story combat. Quick strikes use the original sheets.

| Weapon in index order | Selected take | Contact | Finish |
| --- | --- | --- | --- |
| Sword | 02 | 295 ms | 560 ms |
| Mace | 01 | 310 ms | 600 ms |
| Greatsword | 00 | 335 ms | 655 ms |
| Warhammer | Earlier hammer study | 360 ms | 700 ms |

`Heavy.bin` uses the same eight-byte records and pivots as `Turns.bin`, ordered by weapon, outfit (jacket then oilskin), bank (body then Echo), bearing and pose. Each bank has 24 bearings × 24 poses. Pose 12 lands the blow. Keep the equipment tint, crowd outline and occlusion redraw on the same pose.

The two beds release spores 1.7 and 5.8 seconds into a ten-second cycle. `BedSpores.png` has eight columns and eight rows of 320 × 240 cells at 16 fps. The game draws these below warnings and silhouettes and hides them when the route choice appears.

The opening reads 274 independent 1152 × 648 JPEG frames at 24 fps from `CityFall.bin`. The first 275 little-endian 32-bit values give byte offsets from the end of the directory, including the final end offset. The score starts with the first image. At 11.4 seconds the original aftermath scene takes over. Restoring the packaged source files requires no model, network or Blender simulation.

### Strike light

Each of Jack’s power strikes burns for 1.17 seconds. During that time the painted scene goes to a render target instead of the screen, and [Stage.cpp](../Source/Undercast/Stage.cpp) shows it on a plane that Unreal can light. The room’s relief map and each sprite’s outline supply depth and normals. One light flashes at the contact and two follow the brighter sparks. The interface is drawn on top at full sharpness.

Each weapon has its own burst. The sword throws a narrow streak along the cut with a cold flash and no dust. The mace bursts in every direction from chest height. The greatsword’s sparks and flash follow the blade across its arc. The warhammer drives a ring of dust along the floor. In the Sump Jack fights bare-handed and his fist uses the mace’s burst at the creature he hits. The [practice room capture](underworks/PowerStrikes.jpg) shows the sword and mace above the greatsword and warhammer. The [Sump capture](sump/PowerStrike.jpg) shows a landed fist.

Between strikes the game draws exactly as before and the lighting costs nothing. A miss raises the same dust with a third of the sparks and 40% of the light. The lighting covers the practice room, the five Underworks rooms and the Sump. `-StrikeTest` strikes and misses with all four weapons in the practice room, with six weapon and room pairs in the Underworks and bare-handed in the Sump. It draws the frozen hit with and without the lights. It fails if the sparks, the dust or the light on Jack, the creature or the floor is missing, if a miss adds over 75% of a hit’s light or shows as many sparks, if a weapon’s sparks lose their own spread, or if the idle picture moves by more than 2 of 255 in over 0.1% of pixels.

### Gameplay comparison

Both columns show packaged Mac gameplay at 1920 × 1080. Open any frame to inspect the full view. The test runs with sound disabled.

| Illustrated opening | Motion in play |
| --- | --- |
| ![Freight lift and winch](night/Lift.png) | ![Jack holding the hammer overhead in the Spillway](underworks/HeavyHammer.jpg) |
| ![Cool light from the lift gate](night/Lift.png) | ![Spores above the left planter during a puffball warning](underworks/RunNursery.jpg) |
| ![Snowy railway above the street](night/Street.png) | ![Dust covers the skyline behind the train](night/Rail.jpg) |

**Warhammer.** Keep the longer hold. The head clears the wall and the burst lights the target, Jack and the floor in [all four rooms](underworks/HammerContact.jpg). The handle is harder to see against the masonry, but the change in height reads at room scale.

**Mushroom Beds.** Keep the spores near the planters. The plume above the left bed is faint against the windows, especially in a thumbnail. The violet warning ring and both players remain visible in the crowded center.

**Collapse.** Keep the delay between the skyline and railway falling. The warm windows in the [intact skyline](night/Skyline.jpg) go dark behind the still-lit train. The dust softens the background, and the skip prompt stays clear. The moving image is softer than the street painting at full screen.

## Combat studies

The archive `colab-combat-817b9366` holds the selected motion, particle tracks, flow fields and checks. The L4 assignment took 311 seconds including retries, an estimated 0.236 compute units across all three studies. Only numeric targets and standalone programs went to the GPU. A second offline bake from the archive reproduced every new sheet, the index and the five individual sounds byte for byte. Restore the baked files from the same Git revision for an offline build.

The new game art and audio add about 29.5 MiB to the source assets. Only the equipped outfit loads. Relative to the previous sheets, RGBA8 pixels add about 35 MiB in practice and 119 MiB total in story combat, including the floor flow and press. These are decoded pixel sizes. Engine allocations and temporary copies can raise peak memory.

`PressSteam.png` holds 42 frames in eight columns of 480 × 360 cells at 25 fps. Frame 5 lands on impact, counting from zero. The exhaust stays over the original deck during transfer. The bottom two rows hold 16 frames each of 240 × 180 ground debris at 30 fps and furnace sparks at 20 fps. The sparks start 100 ms after impact and stop when the counter closes. The [Intake](underworks.md#intake-jet) uses separate timing for the horn and the floor.

### Packaged combat comparison

Both columns are 1920 × 1080 Mac captures. The replay runs muted. The attacks, markers and warnings use the normal game camera.

| Illustrated opening | Combat |
| --- | --- |
| ![Freight lift and winch](night/Lift.png) | ![Sword contact between hunters](underworks/SwordContact.jpg) |
| ![Warm highlights on the lift mechanism](night/Lift.png) | ![Press exhaust, deck debris and two impact circles](underworks/PressSteam.jpg) |
| ![Cool floor and bright exit](night/Lift.png) | ![Right valve and moving crest on the diagonal](underworks/IntakeSlope.jpg) |

**Sword.** The turn and flash make contact visible in a crowd. The weapon briefly overlaps the near hunter on the way in. The packaged frame covers the sword. The mace and greatsword comparisons are in the offline reel.

**Press.** The orange debris stays close to the rams and the white circles remain distinct over the dust. The highest exhaust can disappear under subtitles. Keep the warning rings in front.

**Intake.** The brass remains visible at the source, with a broken line of foam across the stone. The pale cat briefly blends into the wake. The blue marker helps. See [all three lanes](underworks.md#intake-jet).

## The Custodian

The press has its own 3,072 × 2,304 sheet. Each of the eight rows contains eight 384 × 288 views. Halve the 800 × 800 renders with alpha-weighted filtering and crop at (8, 46) in the resulting image. Leave at least four transparent pixels on every side. The shipped sheet has at least twelve. Draw the full cell at 324 × 243 with the point (192, 239) over the station. Both feet stay put as the arms turn, extend and strike.

Read across each row from zero. Frames 0–7 play in both directions at rest. Frames 8–23 lift the rams and 24–31 light the rims and drop them. Frames 32–43 show a closed stamp and 44–55 show the same impact with the furnace open. Hold 55 until a counter connects or the clock reaches its last 200 ms. Frames 56–63 close the unused opening. A hit closes it immediately.

Recover the PNG with [the fight clocks](../Source/Undercast/Custodian.inl) and [drawing code](../Source/Undercast/SpillwayScene.cpp). Keep the original size when loading. This sheet is independent of `Turns.bin`. A normal build needs only the PNG. In the offline source archive, `press.py` generates the geometry and poses, `pack.cjs` prepares the sheet and `Custodian.blend` exposes each indexed pose at frames 600–663.

## External prop experiments

Apply the [opening visual benchmark](art-direction.md#opening-visual-benchmark) to modeled and generated candidates alike. Include the side-by-side comparison and verdict with the study evidence before recommending a candidate for import.

The chest and pump image-to-3D studies (TripoSR and TRELLIS on Colab) are external experiments. They have no catalog row because nothing was imported. No generated mesh, weight, script or texture is in this repository, the Unreal project or a package, and the game has no runtime dependency on either model. The evidence stays in the out-of-repo `colab-probe` artifact folders. [Static prop pipeline](prop-pipeline.md) records the inputs, pinned revisions, licenses, results, the repeatable workflow and the rejection criteria. A second study ran TRELLIS on the [Underworks starter props](underworks-props.md#image-to-mesh-comparison) and kept the modeled versions. Its evidence is in the `underworks-props/flo-5192` artifact folder. A prop that passes still needs its own row, approval and import before it enters the game.

## Storage rules

1. Keep project definitions, approved editable sources, recipes and necessary game assets versioned wherever licenses allow. Decide how a teammate can restore each large binary before importing it. Confirm quota and cost before adopting Git LFS.
2. Keep bulky working libraries on SamsungDev. Place disposable caches, intermediates and large temporary builds under `/Volumes/SamsungDev/AgentScratch/DCC/<session-id>`. Stop large build work if the volume is absent.
3. Give irreplaceable sources a versioned second copy on independent storage. Record the revision or checksum and last successful restore. A second folder on the same disk cannot protect against disk loss.
4. Restore to a clean location, compare the source, repeat the import or load the saved asset, and inspect a representative scene before retiring a working copy.

## First controller playtest

| Opening at 1920 × 1080 | Training at 1920 × 1080 |
| --- | --- |
| ![Original freight lift](night/Lift.png) | ![Jack and Duchess turning off axis in training](night/Training.jpg) |
| ![Lift ready after the last dial](night/NightLiftReady.jpg) | ![The gap after both clues](night/NightGrateTrail.jpg) |

The [mode menu](night/PlaytestMenu.jpg) groups the three temporary runs together. In the packaged comparison, the gold arrows hold up against the blue floor. The earlier capture shows the segmented gauges that preceded the continuous red bars. The controller hints along the bottom are still small at couch distance. Check the off-axis turns on a physical stick and listen for voice balance during combat before tuning either further.
