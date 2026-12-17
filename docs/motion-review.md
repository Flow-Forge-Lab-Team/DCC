# Underworks motion review

## What a player needs to see

In a crowded room, can both players tell where they are, what landed and where to roll next? Keep the wide 36° view for this test. These trailers are useful for judging what stays visible. Edited footage cannot tell us how long an input waited or how generous the dodge window was.

* [Minecraft Dungeons II, 0:31](https://www.youtube.com/watch?v=vBNE3bKMpu8&t=31s) keeps colored marks visible at the players’ feet while a hit lights up a particular enemy. Look again during the beam at 1:03. In the Underworks, keep the gold diamond and paired teal chevrons visible even when effects overlap.
* [Hades II, 1:34](https://www.youtube.com/watch?v=U8lJRcUeEMs&t=94s) separates a cool directional dash, a gold swing and sparks on the target. A miss in the Spillway should still show the weapon arc. Reserve the contact flash for a creature that took damage.
* [No Rest for the Wicked Together, 0:12](https://www.youtube.com/watch?v=RmTU-DbFOd4&t=12s) shows the red-clad fighter roll past a threat. The changed distance and the weapon on recovery make the next attack easy to anticipate. Check both in Jack’s roll.

## What changed in play

In the earlier packaged Spillway recording the sword glinted above the shell at 0.83 seconds into the clip. The warhammer knockout read well at 4.55 seconds, but the hammer vanished during the roll at 5.06. The more surprising problem was in the simulation. With a full rightward input and repeated quick strikes, Jack started and ended at x = 578 with every weapon.

Repeat the held-attack case in `TestRecovery` in [the portable tests](../tests/finale.cpp) at 60 Hz. With the stick held right through the attack string, the sword now moves about 139 world units, the mace 136, the greatsword 146 and the warhammer 127. Jack can steer in the last 64% of recovery. A roll tapped up to 90 ms before impact remembers the requested direction and starts after contact. The target recoils from the point of impact over 105 ms. The roll now finishes its forward travel before the last planted poses.

## Gameplay-scale comparison

These are uncropped, 1920 × 1080 packaged Mac frames with scripted inputs. The left column is the [illustrated opening](art-direction.md#opening-visual-benchmark). The room comparison includes the [mushroom beds and sluices](underworks.md#gameplay-scale-review).

| Freight lift | Underworks |
| --- | --- |
| ![Lift mechanism and lit gate](night/Lift.png) | ![Jack compares a sword with a warhammer at the workshop](underworks/FieldKit.jpg) |
| ![Lift mechanism and lit gate](night/Lift.png) | ![Duchess draws a stamp onto the marked vent](underworks/Custodian.jpg) |

Keep the bronze machine against the blue stone. Its shoulders and bright furnace read from across the room. The field kit makes reach and recovery easy to compare, though the enlarged figures look softer than the frame. The new planters and sluices explain where feet must turn. In the Bell Gardens a pack can still cover Duchess’s body. Her chevrons are easier to find than her silhouette. The two brass circles looked too alike in the first pass, so the active vent now carries a moving arrow.

## Checks on the couch

1. Walk in one slow circle on an analog stick. Travel follows the filtered stick but the character selects one of 24 rendered bearings. Watch for jumps near a pose boundary. A keyboard still gives eight directions.
2. Strike and roll across a charging hunter, then reverse direction. Look for a second dodge, a lost hit or sliding after landing. The roll still uses the same unarmed pose sequence for all weapons. The next art pass should preserve a readable grip through the tumble.
3. Have player two call the vent before the red rings settle. Repeat after handing Duchess back to the computer. The Custodian changes stations and rises before impact, but its arms remain in one painted pose. Test whether the pose alone gives enough warning with the HUD hidden.
4. Time a first attempt. A scripted fighter who tracks the machine and absorbs hits can win in roughly 16–23 seconds. Check whether a new player can discover the vent route before that happens.
