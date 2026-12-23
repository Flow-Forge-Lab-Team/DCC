# The Sump

Choose **Sump survival** with **Tab → E** or **Menu → A**. Survive six waves with AI Duchess, then claim the chest. Selecting this extra starts a fresh run. Tab or Menu alone resumes a paused run. The story waits where you left it, including during the collapse. To go back, press **Tab** then **F**. The room has no effect on registration, inventory or the lift ending.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Open or dismiss the development menu | Tab | Menu |
| Enter or restart from the menu, operate pump, open chest | E | Bottom face (A) |
| Return to story from the menu | F | Left face (X) |
| Move | WASD | Left stick |
| Sprint | Hold Shift | Click left stick to toggle |
| Quick strike | Tap or hold F | X / □ |
| Power strike | G | RT / R2 |
| Dodge in the direction of travel or facing | Space | Right face (B) |
| Drink a tonic | Q | Left shoulder (LB) |
| Retry immediately, including after victory or defeat | R | Top face (Y) |
| Quit | Escape | |

With a controller, the small gold arrow at Jack’s feet shows your direction of travel. Release the stick and dodge to continue along that heading. Movement and dodging work between the eight painted views.

Watch the floor. A **Cindermaw** charges along the orange arrows. Step aside or put a pump between you and the creature. A **puffball** fixes its spores on a patch of floor. Leave before the white ring meets the violet edge. Dodge gives a short window of protection. After a hit you have just over a second to recover. A tonic restores up to 45 health.

Duchess picks a nearby pursuer and draws it away. The blue marks show which creature has taken the bait. In a quiet room she investigates dropped loot. Walk over the brass rings and glowing crosses for scrap and tonics. When the valves light up, approach **one** and press E to start the next wave.

| Pump | Effect |
| --- | --- |
| West | Shorter delay between strikes for the next wave |
| South | Duchess can distract again after five seconds instead of nine for the next wave |
| East | One extra tonic to use during this run |

After the sixth wave, open the north chest for ten more scrap. A clean sweep is 35. Try another starting formation with R. The room resets every run.

## Reading a fight

Quick strikes land after 0.10 seconds. A power strike takes 0.25 seconds to connect, deals two damage and throws sparks and dust. They light Jack, the creature and the floor for just over a second. A power strike that reaches nobody lights the room more dimly. A held trigger fires once. In the **wind-up** Jack draws his fist back by his head and a gold glint gathers at the hand. On **contact** he lunges with the arm level. A full orange arc and a spark appear only when the blow removes health. The creature then flashes, is shoved back along the blow and squashes briefly. Its health bar and Duchess's blue mark stay in place. A swing that reaches nobody leaves a thin grey trace and no reaction. In **recovery** Jack gathers back to guard while the arc fades.

A dodge is protected for its whole length. Jack springs into a forward roll and plants his feet over 0.44 seconds. The cyan streaks shorten as he lands. If the dodge carries Jack through a charge or a spore burst that would have hurt him, a cyan ring opens around his body. A hit pushes Jack away from its source and leaves the health just lost as a pale segment on his gauge. Another threat cannot hurt him again until the red wash fades. These effects are drawn at body height, so charge lanes and spore rings on the floor stay visible. Sprites with the same footing always draw in the same order: machinery, chest, Jack, Duchess, then creatures.

### Motion review

[Watch the updated combat motion clip](sump/Motion.mp4). The silent 28-second clip uses 672 consecutive 1280 × 720 frames at 24 fps from the updated `-PumpTest -DumpMovie` route, covering Wave 2 (gamepad) through the pump choice into Wave 3 (keyboard) so strike wind-up, confirmed contact, recoil, recovery, dodge/evade timing and Royal distraction can be reviewed in motion against active Cindermaw and puffball hazards.

These untouched 1920 × 1080 frames come from `scripts/mac --test` (`-PumpTest`, alternating gamepad and keyboard waves) after rebuilding `Fight.png` and `Fight.bin` in Blender. All six packaged checks (`Snow`, `Rescue`, `Apartment`, `Portrait`, `Night` and `Pump`) passed with the same portable route step counts and timings as before.

| [Strike wind-up](sump/Windup.png) | [Confirmed contact](sump/Attack.png) |
| --- | --- |
| ![Jack cocks his fist back with a glint beside a charge lane](sump/Windup.png) | ![Jack lands a strike with an impact arc and spark over active floor hazards](sump/Attack.png) |
| [Successful evade](sump/Evade.png) | [Crowd hit & damage gauge](sump/Hit.png) |
| ![Cyan evade ring and braced landing streaks clearing overlapping hazards](sump/Evade.png) | ![Four simultaneous threats with clear depth order and pale recent-loss bar](sump/Hit.png) |

[Royal distraction in a crowd](sump/Cat.png) · `-PumpTest` now fires each combat screenshot independently on its first occurrence (`PumpWindup`, `PumpEvade`, `PumpAttack` on confirmed contact, `PumpCat`, `PumpHit`, `PumpDodge`) so later cues never suppress earlier ones.

## Packaged Mac playtest

[Watch a fight in the packaged game](sump/Sump.mp4). The silent 22-second clip uses 528 consecutive 1280 × 720 frames at 24 fps. Watch the end of wave two, the south pump choice and the start of wave three. The recording predates a controller-only label change from Menu to Pause. It shows keyboard prompts throughout. These are separate, unedited 1920 × 1080 game captures.

| [Two threats](sump/First.png) | [Close combat](sump/Attack.png) |
| --- | --- |
| ![Jack and Duchess on the pump floor](sump/First.png) | ![Jack strikes in the third wave](sump/Attack.png) |
| [Pump choice](sump/Choice.png) | [Chest](sump/Reward.png) |
| ![Choose the next bonus](sump/Choice.png) | ![Claim the north chest](sump/Reward.png) |

[Development menu](sump/Menu.png) · [Defeat](sump/Loss.png) · [Victory](sump/Win.png)

The Mac check uses a development build on Apple M5 Max with 36 GB of memory. Run `scripts/check` for the portable rules and `scripts/mac --test` for the packaged room and five earlier routes. The `-PumpTest` exercise opens the menu, lets Jack fall, retries, plays six waves, takes the chest, returns to the same chapter time and wakes Jack. It sends keyboard and gamepad events through the player controller on alternating waves and checks the resulting movement and actions each tick. The recorded run used the earlier analog simulation driver. The smoke test advances the room by 80 ms per frame. Add `-RealTime` for regular timing or `-DumpMovie -UseFixedTimeStep -FPS=24` for frame output.

The app also completed the route with sound enabled. CoreAudio warned while querying the sample rate and then initialized the mixer. Listening quality remains unverified. One extra standalone rescue launch crashed before gameplay. The stack in Unreal memory tracking and LaunchServices matches two earlier startup reports on this Mac. The cause remains unresolved.

The smoke test took 133 seconds of simulated play to win with analog movement and 146 seconds with alternating devices. Five minutes including learning, exploring and replay is a target awaiting hands-on review. The physical controller, character performance and pacing still need player feedback. The room uses a flat painted floor, circular collisions, projected contact shadows and depth-sorted sprites. Enemies use a single illustration each and the cat bounds between poses. Bodies can still overlap in a crowd. The chest reward is a one-time score and end card, with no lid animation or carryover.

## Sources and recovery

The two new original ImageGen studies are [Sump.png](../Art/Rescue/Sump.png) and [Works.png](../Art/Rescue/Works.png). The first is a steep downward view of a flooded brass pump station with an open slate floor, center drain, fan gate, culverts, lanterns, copper pipes and luminous fungi. The transparent sheet puts the orange armored scavenger and violet rooted mushroom above the red valve and locked chest. Restore the Git originals to preserve the cutout boundaries. The painting maps to 2400 × 1500 floor coordinates. Pump collision radii, attack ranges and strides use the same 0.766 depth factor as the 50-degree Blender view.

The [existing cast](rescue.md#sources-and-recovery) supplies the portraits, head views and cat poses. The [Blender script](../scripts/rescue-poses.py) generates Fight.png with 24 directions, eight run poses and eight strike poses per direction. The two Tumble sheets store 20 roll poses per direction for the jacket and thermal shirt. Each cell has 51 ground samples in Fight.bin. Rebuild them together. The [audio recipe](../scripts/apartment-materials.py) adds a piston loop, rush, clank, impact and two attack cues from original tones and noise. The game runs offline without Blender or the editor.

From a clean checkout, verify `shasum -a 256 -c docs/sump/sources.sha256`, then follow the [Mac prerequisites](../M0.md#run-locally) and run the checks above. A fresh export on 2026-12-13 matched all nine sources.
