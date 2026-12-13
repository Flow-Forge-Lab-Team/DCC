# One sock · illustrated rescue

At 2:17 a.m. Duchess jumps from the open upstairs window onto a snowy branch. Jack comes down the stairs after her. Move to skip the opening. Bring her back down. There is no timer, and nothing past the rescue is simulated. Listen for footsteps and a short chime when she lands.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Walk across the snow | WASD | Left stick |
| Coax from a distance | E | Bottom face button |
| Catch after coaxing | E | Bottom face button |
| Reach directly when close | F | Left face button |
| Replay at any time | R | Top face button |
| Quit | Escape | |

Follow the gold ring under the branch. Coaxing draws Duchess toward its tip. Step under her new position before catching her. Reaching from directly below skips that step. After the landing you can move around with her on your shoulder.

## Review in motion

[Watch the rescue](rescue/Rescue.mp4) from the open window through the landing, walk and replay. This silent 20.83-second clip uses the packaged Mac game’s fixed-step frame output at 1280 × 720 and 24 fps. The separate, unedited 1920 × 1080 captures below come from the same build running `-SnowTest`.

| [Sill](rescue/Sill.png) | [Jump from the window](rescue/EscapeLeap.png) | [Stair descent](rescue/Stairs.png) |
| --- | --- | --- |
| ![Duchess on the upstairs sill](rescue/Sill.png) | ![The gap above the branch](rescue/EscapeLeap.png) | ![Jack hurrying downstairs](rescue/Stairs.png) |

![Jack looking up at Duchess alongside his dialogue portrait](rescue/Reaching.png)

[View the shoulder landing](rescue/Shoulder.png). Duchess faces the direction of travel on Jack’s right shoulder. [Front view](rescue/CarryFront.png) · [Side view](rescue/CarrySide.png). The jacket and fingers are simpler than the head artwork. Physical gamepad input remains unverified.

Watch where Jack plants his feet and how Duchess shifts her weight. Can you tell when she is ready to jump without reading the hint? Does she look like a large house cat both on the branch and on the shoulder?

The scene uses a fixed, elevated illustration with screen-space movement, sprite animation and moving cast shadows. The opening descent is scripted. The player can skip it by moving. There is no free orbit, depth simulation or dynamic cloth. Jack’s shadow follows the streetlamp and the pose of each foot, limb and torso. The snow acts as a single flat receiver, so the shadow can spill across a painted object near the edges. Duchess has contact shading on the branch and shoulder. The paw-to-ear height on the branch is about one quarter of Jack’s standing height. The tail hangs below the branch. The earlier 3D environments remain separate launch modes.

## Sources and recovery

The initial 2026-12-13 clean export matched the six illustration files and pose generator in revision `919c315`. It rebuilt the atlas and shadow samples in Blender and loaded them in the packaged scene. The first apartment check crashed during startup. The complete four-mode test sequence passed on rerun with the same executable. The cause remains unresolved. A later clean export on the same day matched all seven art sources and the revised pose generator. The updated stair and shoulder build passed all four packaged checks on the first run. The checksum for `Ride.png` is `8944ab6370a1b402f99fae8a2aa6c44125cd82f68f9505857d82660b659dbb0c` (SHA-256).

Use the [Mac prerequisites](../M0.md#run-locally) and run `scripts/check` and `scripts/mac --test` from a clean checkout. The Mac build stages the PNGs and regenerates the player atlas and audio. The packaged game needs no editor, Blender, accounts or network. The test drives movement, coaxing, catch, landing, carrying and reset through the player controller. It also runs the earlier courtyard and apartment checks.

The reference was an original generated illustration of a snowy brick courtyard, a mechanic wearing one sock and a silver Maine Coon. ImageGen produced the courtyard, portrait and cat sheet. Two more passes brought the open sash close to the tree, then raised it above the branch. The gap makes the downhill jump easier than the return. Pawprints mark the sill and the tree casts a shadow across the snow. See the [opening sequence](game-design.md#the-last-quiet-night-on-earth). The portrait isolates the tired mechanic in a rust jacket. The transparent sheet places four poses in a two-by-two grid, facing left in order of sitting, gathering, leaping and riding. For the shoulder pose, two further ImageGen passes used the cat sheet to draw a cat perched with paws draped over a narrow support, then a two-by-two [turnaround](../Art/Rescue/Ride.png) showing front, right, rear three-quarter and back views. The renderer mirrors the side views and attaches her chest to the shoulder sample of the active pose. Restore these specific files to preserve registration. Generating again changes their boundaries.

Blender renders an original posed body from eight directions. ImageGen used the dialogue portrait to produce the transparent [head turnaround](../Art/Characters/JackTurn.png). The top row shows front, three-quarter and profile views. The bottom row shows three-quarter rear, rear and looking up. Blender anchors each view at the animated neck and bakes the head and body together. Left-facing poses mirror the art. Keep the source grid at three columns by two rows. Only the baked atlas ships with the game. Each of the first eight rows contains a rest pose, ten walking phases, three reach poses and two crouches. The ninth row alternates support legs over two treads, with eight samples per footfall. Two more rows carry the motion onto the snow and bring the feet together. The ankle targets stay fixed in world space while the free foot clears the tread edge. The painted stairs project to 24 pixels across and 37.5 down per step. Update both the Blender projection and `SnowRescue::Descent` if the stairs move.

The same bake emits `Shadows.bin` alongside `Jack.png`. Each pose stores 51 ground projection samples in atlas order. Each sample has four bytes for camera-aligned horizontal position and ground depth biased by 128, height above the snow and radius, all in centimetres. The 48 entrance poses bias the height by 32 to encode steps below the moving origin. The game projects these away from the lamp and softens the shadow with height. Rebuild both files together when changing the pose generator.

The labels are rasterized Georgia Bold in six 100-pixel strips. The soft mask is a white radial fade. Snow step and landing sounds are generated from filtered noise and tones. No font binaries or marketplace assets are required.
