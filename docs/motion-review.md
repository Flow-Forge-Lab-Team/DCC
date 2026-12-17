# Underworks motion review

## What a player needs to see

In a crowded room, can both players tell where they are, what landed and where to roll next? Keep the wide 36° view for this test. These trailers are useful for judging what stays visible. Edited footage cannot tell us how long an input waited or how generous the dodge window was.

* [Minecraft Dungeons II, 0:31](https://www.youtube.com/watch?v=vBNE3bKMpu8&t=31s) keeps colored marks visible at the players’ feet while a hit lights up a particular enemy. Look again during the beam at 1:03. In the Underworks, keep the gold diamond and paired teal chevrons visible even when effects overlap.
* [Hades II, 1:34](https://www.youtube.com/watch?v=U8lJRcUeEMs&t=94s) separates a cool directional dash, a gold swing and sparks on the target. A miss in the Spillway should still show the weapon arc. Reserve the contact flash for a creature that took damage.
* [No Rest for the Wicked Together, 0:12](https://www.youtube.com/watch?v=RmTU-DbFOd4&t=12s) shows the red-clad fighter roll past a threat. The changed distance and the weapon on recovery make the next attack easy to anticipate. Check both in Jack’s roll.

## What changed in play

In the earlier packaged Spillway recording the sword glinted above the shell at 0.83 seconds into the clip. The warhammer knockout read well at 4.55 seconds, but the hammer vanished during the roll at 5.06. The more surprising problem was in the simulation. With a full rightward input and repeated quick strikes, Jack started and ended at x = 578 with every weapon.

Repeat the held-attack case in `TestRecovery` in [the portable tests](../tests/finale.cpp) at 60 Hz. With the stick held right through the attack string, the sword now moves about 139 world units, the mace 136, the greatsword 146 and the warhammer 127. Jack can steer in the last 64% of recovery. A roll tapped up to 90 ms before impact remembers the requested direction and starts after contact. The target recoils from the point of impact over 105 ms. The roll now finishes its forward travel before the last planted poses.

The Underworks now uses a separate shoulder roll for each weapon. The one-handed weapons sweep out beside the tuck. On the greatsword and warhammer, Jack shifts his grip, releases one hand for the turn, then sets both hands for the landing. Both jackets use the same contact timing. Turning between strides has twice as many views as swinging. See the [pose layout](assets.md) for how to keep the weapon and its inlay aligned.

## Jack’s stride

The old walk slowed down a single high-knee run. The boots landed far apart and the knees bent out to the sides. This close view compares the same light stick input at the 36° gameplay angle. Look at the line from the hip through the knee to the planted boot, especially from behind.

![Jack walking toward, across and away from the camera with the sword, before and after](underworks/Stride.jpg)

The walk now rolls from heel to toe with a short swing close to the floor. The jog and sprint lift the heel farther behind the body. The planted foot carries Jack’s weight while the other passes. The same foot leads through a turn or a change of pace. The wider stance returns when he stops to guard. See the [Mushroom Beds crossing](underworks/RunCrossing.jpg) for the view from the couch.

## From guard to contact

In the earlier take Jack’s boots jumped from 30 cm apart to 51 cm as soon as he drew the sword back. Watch his right knee, on the left of each view. In the revised take his rear foot stays under him until he pushes into the cut.

![The same sword windup from the front, rendered close up from the two 3D takes](underworks/Guard.jpg)

The blade leads a forward step, the mace has a short weight shift, the greatsword opens the stance sideways and the hammer plants for the downstroke. The roll shares the guard at takeoff and landing. When you steer out of a strike, Jack picks up the stride on the last moving beat of recovery. Release the stick, push into a wall or queue a second strike and he stays in guard.

## Gameplay-scale comparison

These are uncropped, 1920 × 1080 packaged Mac frames with scripted inputs. The left column is the [illustrated opening](art-direction.md#opening-visual-benchmark). The room comparison includes the [mushroom beds and sluices](underworks.md#gameplay-scale-review).

| Freight lift | Underworks |
| --- | --- |
| ![Lift mechanism and lit gate](night/Lift.png) | ![Jack rolls past Duchess in the orange charge lane at the first seal](underworks/CounterweightsRoll.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![The same roll with player markers and health bars hidden in the preview](underworks/CounterweightsHidden.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![Jack compares a sword with a warhammer at the workshop](underworks/FieldKit.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![Duchess draws a stamp onto the marked vent](underworks/Custodian.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![Both rams land as Jack clears the target](underworks/CustodianImpact.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![The furnace turns blue after Jack dodges a committed stamp](underworks/CounterOpen.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![The shutters close as Jack lands the counter](underworks/CounterStrike.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![Jack is visible behind the raised arm with both player markers hidden](underworks/CustodianBehind.jpg) |

In the previous capture the whole machine floated up and the arms stayed still. The hit flash then hid the upper body. Compare the boots and the piston faces as the target locks. The space under each arm opens up while the feet stay planted. The rims turn gold with the ground ring, then the arms drive down in the last 150 ms. The shadow separates from the boots only when the machine travels between stations.

Jack’s successful roll exposes a blue opening. The cross folds away and stays open until the first hit or the end of the 1.8-second window. On a counter the shutters snap shut and blue sparks mark the bonus. The bronze rim keeps the moving shutters legible against the flash.

Watch the gold sparks separately. Eight long streaks used to cross Jack’s back and follow him into the next step. The new sparks come off the lower edge of the hammer and fall forward. A miss gives no contact flash. A power strike with Echo also sends a ring across the floor from Jack’s position at impact. Step away during recovery to check that both effects stay where the blow landed.

The machine’s bronze shoulders stand out against blue stone. In the first overlap test, Jack walked behind one arm and the whole machine faded. The second pass shows his silhouette through the metal. The other arm and the furnace stay solid. A player marker can still cross one raised rim. Both rims and the circle on the floor carry the timing cue.

The field kit uses two close renders of the same guard so the sword edge, hammer head and boots stay sharp. The planters and sluices explain where feet must turn. The two brass circles looked too alike in the first pass, so the active vent now carries a moving arrow.

At the first Counterweights seal, follow Duchess’s silver tail as Jack rolls. His shadow used to leave only her chevrons visible. Now each player shows through the pack once, even with the HUD off. Enemy health bars move clear of the players, their markers and the brass arrows. A hunter standing directly on the seal can still hide part of the arrow. Check that the orange lane and the edge of the seal are enough to line up a charge from the couch.

### Capture notes

The Custodian captures use the Development Mac build at 1920 × 1080 on an M5 Max with 36 GB of unified memory. The 3,072 × 2,304 texture needs 27 MiB of RGBA8 pixels. The old painting loaded at 512 × 512 and needed 1 MiB.

For a timing check, run the saved wheel route from `scripts/mac --test` with `-RenderOffscreen -NoSound -NoVSync -benchmark -csvCaptureFrames=3000 -csvCompression=0`. In Unreal’s CSV, compare frames 2300–2998 of the same fight. The median was 8.24 ms before and 8.27 ms after. The 95th percentile was 11.83 ms before and 10.84 ms after. Each frame over 33 ms coincided with an automated screenshot, seven in the earlier run and fourteen in the new one. The longest frame without a capture was 13.7 ms before and 13.0 ms after. These two runs check for a large slowdown. They cannot establish a speed gain or controller latency.

## Checks on the couch

1. Walk toward the camera with a light stick tilt and away at full tilt. Press L3 to sprint and ease back to a walk in a slow circle. Look for the knees swinging out, the boots sliding or the leading leg changing abruptly. Jack has 48 views during travel and 24 for strikes and rolls. A keyboard still gives eight directions.
2. Take one light step toward the camera, swing and keep walking. Repeat with a power strike and release the stick as it lands. Watch for a pause or a sideways hop. Roll across a charging hunter, then reverse direction. Check the hand on the haft at takeoff and landing. Repeat in both the jacket and the oilskin.
3. Have player two draw a stamp onto a vent. Repeat after handing Duchess back to the computer. Walk behind a raised arm with the HUD off. Can you still find Jack and see the other arm turn gold? Roll late inside a target away from the vent. Can your partner recognize the blue furnace and land the bonus hit before the shutters close?
4. Time a first attempt. A scripted fighter who tracks the machine and absorbs hits can win in roughly 16–23 seconds. Check whether a new player can discover the vent route before that happens.
