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

The walk now rolls from heel to toe with a short swing close to the floor. The jog and sprint lift the heel farther behind the body. The planted foot carries Jack’s weight while the other passes. The same foot leads through a turn or a change of pace. The wider stance returns when he stops to guard. See the [Bell Gardens crossing](underworks/RunCrossing.jpg) for the view from the couch.

## From guard to contact

In the earlier take Jack’s boots jumped from 30 cm apart to 51 cm as soon as he drew the sword back. Watch his right knee, on the left of each view. In the revised take his rear foot stays under him until he pushes into the cut.

![The same sword windup from the front, rendered close up from the two 3D takes](underworks/Guard.jpg)

The blade leads a forward step, the mace has a short weight shift, the greatsword opens the stance sideways and the hammer plants for the downstroke. The roll shares the guard at takeoff and landing. When you steer out of a strike, Jack picks up the stride on the last moving beat of recovery. Release the stick, push into a wall or queue a second strike and he stays in guard.

## Gameplay-scale comparison

These are uncropped, 1920 × 1080 packaged Mac frames with scripted inputs. The left column is the [illustrated opening](art-direction.md#opening-visual-benchmark). The room comparison includes the [mushroom beds and sluices](underworks.md#gameplay-scale-review).

| Freight lift | Underworks |
| --- | --- |
| ![Lift mechanism and lit gate](night/Lift.png) | ![Jack compares a sword with a warhammer at the workshop](underworks/FieldKit.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![Duchess draws a stamp onto the marked vent](underworks/Custodian.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![The furnace turns blue after Jack dodges a committed stamp](underworks/CounterOpen.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![The hammer connects before the opening closes](underworks/CounterStrike.jpg) |

In the two counter frames Jack lands with his boots under him and braces for the hit. The change in stance is clearest on the way down. At contact the bright spark hides part of the grip, and the machine’s flash washes out the blue opening. Keep the wide camera for the pair. Check the hand placement in the close view.

The machine’s bronze shoulders stand out against blue stone. The field kit uses two close renders of the same guard so the sword edge, hammer head and boots stay sharp. The planters and sluices explain where feet must turn. In the Bell Gardens a pack can still cover Duchess’s body. Her chevrons are easier to find than her silhouette. The two brass circles looked too alike in the first pass, so the active vent now carries a moving arrow.

## Checks on the couch

1. Walk toward the camera with a light stick tilt and away at full tilt. Press L3 to sprint and ease back to a walk in a slow circle. Look for the knees swinging out, the boots sliding or the leading leg changing abruptly. Jack has 48 views during travel and 24 for strikes and rolls. A keyboard still gives eight directions.
2. Take one light step toward the camera, swing and keep walking. Repeat with a power strike and release the stick as it lands. Watch for a pause or a sideways hop. Roll across a charging hunter, then reverse direction. Check the hand on the haft at takeoff and landing. Repeat in both the jacket and the oilskin.
3. Have player two draw a stamp onto a vent. Repeat after handing Duchess back to the computer. The Custodian rises, hangs and slams down, but its arms remain in one painted pose. Try a late dodge under a red ring away from the vent with the HUD hidden. Can your partner spot the blue furnace and get the bonus hit?
4. Time a first attempt. A scripted fighter who tracks the machine and absorbs hits can win in roughly 16–23 seconds. Check whether a new player can discover the vent route before that happens.
