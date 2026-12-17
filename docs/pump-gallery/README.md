# The Pump Gallery

**Offline storyboards.** The [playable chapter](../underworks.md#service-passage) saves the choice of chain or winch and reaches the stalled drive. The encounter below starts at that checkpoint. These frames were made before the [playable encounter](../underworks.md#pump-gallery). The gallery now supports local co-op.

![The charge crosses the plate. Jack is clear of the lane, with Duchess below the right staircase.](Crossfire.jpg)

## One view while the players have control

Keep the same compass direction and tilt through doors, stairs, exploration, fights, a second player joining and the restart. Pan toward the pair and ease out when they separate. Hold the wide view during a charge. Frame the consequence in the room so neither player has to stop moving for a cutaway. Fade only the part of a foreground rail or arch covering a player. Leave its base visible.

| 36° down · Spillway | 50° down · campaign pump floor |
| --- | --- |
| [![Offline rig check at 36 degrees](36.jpg)](36.jpg) | [![The same poses, distances and width at 50 degrees](50.jpg)](50.jpg) |

Both offline renders use the same poses, world positions and horizontal scale. At 36° Jack shows more of his chest and face and more floor fits front to back. At 50° the charging creature separates more clearly from the mushroom. **Try 36° first** for the wide view. Test the tightest overlap in motion before carrying it across floors.

The current [Spillway](../../Source/Undercast/Spillway.h) and [pump room](../../Source/Undercast/PumpRoom.h) really do differ. A 100-unit step into the scene projects to 58.8 or 76.6 units respectively at equal zoom. Use the same projection for feet, dodge travel, control direction, attack boundaries, the environment and character renders. Widen by changing the area shown. A zoom cannot correct a mismatched angle.

## Can you still find Duchess?

| Spillway proportions · offline | 54% of that linear size · offline |
| --- | --- |
| ![At practice scale her ear tips are near Jack's waist](SideOld.jpg) | ![At the proposed scale her shoulder is below Jack's knee](SideNew.jpg) |
| [![Original size in a crowd](Crossfire-large.jpg)](Crossfire-large.jpg) | [![Reduced size in the same crowd](Crossfire.jpg)](Crossfire.jpg) |

**Keep the smaller body for the next test.** Zooming out hides some of the difference but preserves the ratio. In the wide shot, look below the right stair. The pale tail separates from slate. Against bright stair edges the cyan double chevron does most of the work. Keep its screen size stable and leave the body in proportion on the ground, in a pounce and on Jack's shoulder. The HUD portraits stay equally prominent.

The standing views put both rigs on the same ground line. The fight uses the existing [character sheets and feet](../../Source/Undercast/SpillwayScene.cpp) with Jack at 1.54 and Duchess at 1.17 or 0.632. Her marker moves down with her. The cat has a small rim shadow and brighter fur in both mockups. Her body size alone says nothing about her collision or dodge timing.

## What to play through

The target is ten minutes on a first visit. These are proposed beats, with no countdown. Solo players can ask Duchess for the same actions. In co-op, the second player can take over or leave at any point. A handoff should preserve the plate, bypass, discoveries and saved passage.

1. **Arrival, minutes 0–2.** Find the smoking bearing, then follow the brass line to a pressure plate. The keeper's neighbors are passing buckets below. If Duchess scouted, she knows the upper shortcut to the chain. If Jack used the winch, he recognizes the red bypass wheel at the drive. Either route can prime the same cooling line. Latch the first action so a newcomer can take their time.
2. **Detour, minutes 2–4.** The light on the upper workbench invites a look. In the side room, Jack finds an echo crystal that fits a clasp on either coat. Preview the glowing clasp and a brief afterimage when he dodges. Let the player discover that the echo can hold a floor switch. Record that discovery. Fit the crystal in the field, recover it intact at a workshop and keep the coat free of wear. The detour and the keeper's oilskin are optional.
3. **Crossfire, minutes 4–8.** A brief press nudges the pump. Sustained pressure starts it. Either character can stand on the plate or lure a Cindermaw across it as the puffball pulses. A stunned creature should count as weight. Jack can also dodge off the plate and leave his echo there. Let a missed charge set up another attempt. Clearing the room and walking onto the plate also works.
4. **Restart, minutes 8–10.** The bearing cools, the wheel turns and the water falls away from the lower houses. The upstairs door opens even with enemies alive. Give both routes the same completion reward once. Leave the view wide enough to see the lit houses.

## Opening comparison

Left is the [packaged freight lift](../night.md#packaged-mac-captures). Right is an offline study. Each pair uses the same display width and the full gameplay frame. Open either image for detail. The lift sets the bar for finish and contact. Its camera differs from the proposed dungeon view.

| Packaged Mac gameplay | Offline Pump Gallery study |
| --- | --- |
| ![Lift at gameplay distance](../night/Lift.png) | [![Duchess on the high route](Scout.jpg)](Scout.jpg) |
| ![Lift at gameplay distance](../night/Lift.png) | [![Jack recognizes the bypass wheel](Winch.jpg)](Winch.jpg) |
| ![Lift at gameplay distance](../night/Lift.png) | [![Ten enemies share the floor with both players](Crossfire.jpg)](Crossfire.jpg) |
| ![Lift at gameplay distance](../night/Lift.png) | [![Jack's afterimage holds the plate](Echo.jpg)](Echo.jpg) |
| ![Lift at gameplay distance](../night/Lift.png) | [![The pump turns while three enemies remain](Flow.jpg)](Flow.jpg) |

**Keep the lighting and layout for a movement test. Hold the paintings out of production.** The broken highlights on the gear and the cool floor come closest to the lift. The large, uninterrupted center gives threats space but offers few choices for cover.

* **Scout.** The bridge reads against the dark canal. The ring hangs over water, beyond a convincing reach. Bring the chain end up to a paw-height catch inside the railing and test the contact from the shared camera.
* **Winch.** The red control stands apart from the masonry. Show a physical connection to the hot bearing. The two shafts currently look disconnected.
* **Crossfire.** The orange direction marks and purple pulse survive the crowd. They obscure the brass plate where they overlap. Keep its outside teeth visible and add a distinct mechanical click when weight lands.
* **Echo.** The translucent figure shows what remained behind. The clasp itself disappears at this distance. Give it a brighter silhouette in the equipment preview. Reserve a different effect for a player partly hidden by scenery.
* **Restart.** The cool conduit and spinning gear sell the repair. The windows and newly dry steps are easy to miss. Let the bucket line stop and a cheer carry up from below. The two paintings differ slightly in foliage and stonework. Build moving parts over one registered floor before animating.

## First couch test

Start once from each saved passage with an experienced player and a newcomer, then try solo. Ask each player to point to their character, the immediate danger and the next control before explaining the puzzle. Watch whether they can lure a second charge onto the plate without coaching, lose sight of Duchess near the rail, and notice what changed below. Repeat with the upgrade skipped and with a controller handoff while the plate is held. Record time, missed cues and any camera movement that changes a dodge decision. No hands-on results yet.

## Sources and recovery

The two backgrounds are original ImageGen studies based on the project's wide Pump Gallery concept, [gallery painting](../../Art/Rescue/Gallery.png), [Spillway](../night/Crossfire.jpg) and [lift](../night/Lift.png). The brief kept the gear left, a visible pipe to a brass plate, a high walk and stairs right, and houses below the deck. A second pass cooled the bearing, traced the pipe and exposed the steps. The shared view uses the project's rigged cast, practice poses, hybrid HUD and illustrative counters. Ground warnings use Spillway's 0.588 vertical scale. The paintings approximate the projection. The two rig comparisons use measured angles.

Git holds the finished comparisons beside this guide. Restore this directory and `docs/night/Lift.png` to review offline. Local evidence under `DCC/gameplay-lookdev/gallery-view-FLO-5296` includes the original backgrounds, full-resolution PNGs, prompts and a switchable comparison. These stills provide no evidence of frame rate, controller latency or animation quality.
