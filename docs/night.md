# The Last Quiet Night

The default offline Mac game now runs from the apartment to the lift. Take a minute to explore the quiet room. The weather report, stalled clock and red toolbox are optional. The gold glint marks the next lead. Small white lights mark other interactions. Stay still for a few seconds if you need a more specific hint.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Wake, interact, advance dialogue, coax and catch | E | Bottom face button |
| Explore | WASD | Left stick |
| Descend one flight | Hold S | Hold stick down |
| Reach directly, skip the collapse, choose the second reply | F | Left face button |
| Retry area, replay chapter at ending | R | Top face button |
| Quit | Escape | |

Approaching quickly can startle Duchess. Give her time or coax her closer. Watch her paws after the collapse. If she hides, stop by the bench and let her settle. The retry key preserves items and decisions in this session. During the collapse it returns to the rescue. After quitting, [resume or start a new game](saves.md) from the opening screen. Use F5 or the left shoulder to save when prompted.

## Routes

The woman by the fire needs help. Follow the pipe back to the missing apartment and copy the rhythm with high and low taps. A visual pattern accompanies the sound. Report back to receive a pass. You can also decline, speak to the driver and restore the lift using the old winch marks. Turn a dial with E and move to the next with F. The pocket tester shows the target beside each value. After matching **2 · 1 · 3**, finish the dialogue and walk up and left from the box. Follow the gold arrows to the freight lift. With the staff pass you can walk straight to those doors. Press E, A or ✕ at the entrance. Both paths continue to the same [reception](registration.md).

## Packaged Mac captures

[Watch the descent, camera cut and catch](night/Rescue.mp4). The silent 15.25-second excerpt uses 366 consecutive packaged frames at 1280 × 720 and 24 fps. The images below are untouched 1920 × 1080 screenshots from the packaged game.

| [Apartment](night/Home.png) | [Courtyard](night/Tree.png) |
| --- | --- |
| ![Jack on the rug](night/Home.png) | ![Jack approaching the snowy branch](night/Tree.png) |
| [Bus stop](night/Street.png) | [Freight lift](night/Lift.png) |
| ![The tracks and two survivors](night/Street.png) | ![Open floor and winch](night/Lift.png) |

All five packaged checks passed on 2026-12-13. At 24 steps per second the scripted routes took about three minutes with the errand and two minutes with the collapse skipped and a solo repair. They advance dialogue quickly and leave most optional objects alone. Five to eight minutes is a first-play target awaiting human playtesting. Physical controller input remains untested. The skyline now falls in stages. The railway gives way after the towers, then a pressure wave obscures the view. There are brief flashes and camera shake. Use the skip control above to go straight to the ruins. The survivors have little motion. Shadows receive on a flat plane, the shoulder view changes in discrete steps, and doors and obstacles use approximate screen-space boundaries. The character art and story beats are open for review.

## Camera review

The closer view holds for waking, the window jump, the stair walk and the skyline. Playable floors use separate high three-quarter paintings. The standing and walking body is projected in Blender at 50 degrees above horizontal, up from about 26 degrees. At this angle one unit of ground travel toward the top of the screen spans 0.766 of the equivalent lateral distance. The renderer uses the same projection for the right shoulder and foot contacts. The figure is smaller so there is more room ahead of the player. The head and cat still use painted turnarounds. This is a fixed view per room. The camera does not orbit.

Compare `NightTree` with `NightAsh` at the same scale. The pipe corner takes the place of the apartment corner. The lamp base, planter and bench stay anchored. The opening in the wall to the left of the bench leads to the street. Check the bench reunion in `NightBench` and `NightFound`. On the helping route the return trip passes behind the trunk in `NightFork` and under the left limb in `NightBough`.

The post-collapse floor uses [Aftermath.png](../Art/Rescue/Aftermath.png) and an aligned [coverage map](../Art/Rescue/Canopy.png). Both are 1672 × 941. The game draws the painting first, then the actors and their shadows, then the same painted pixels through the mask. White marks solid branches, black lets the actors show through, and gray makes the broad upper fork partly transparent. Keep the lower bough opaque across the legs. Recheck `QuietNight::Clear`, `Spots` and the paw position when the layout changes.

## Sources and recovery

The paintings are original ImageGen work for this study. The visual brief uses hand-painted graphic novel shapes, violet snow shadows, amber windows and a cold cyan path underground. Use the existing courtyard, portrait and cat studies as continuity references. The warm couch close-up places Jack asleep under the cat at the snowy window. The wide room puts the television on the left, the window and exit on the right, and leaves the rug clear. The second plate removes the coat and clogs. The intact courtyard keeps the branch close to the sash. The ruined courtyard replaces the building with an exposed foundation, leaving the bench, scarf and fallen lamp. The street leads past a stranded bus and burning barrel to a rail arch. The lift has a coiled winch, brass doors and a separate control cabinet. These five playable sets use a steep, downward three-quarter composition without a horizon. The skyline pair keeps the same framing across the railway's disappearance. The transparent survivor sheet puts the woman and driver above their corresponding portraits.

Restore the exact files from Git. Re-generating paintings can move interaction points. Run `shasum -a 256 -c docs/night/sources.sha256` at the repository root. The manifest covers the current chapter paintings, the canopy mask and both generator scripts. Use the [Mac prerequisites](../M0.md#run-locally) and run `scripts/check` then `scripts/mac --test`. The [original bake](rescue.md#sources-and-recovery) now also projects two 16 by 8 sheets for the elevated view, with and without the coat. The editor imports seven mono cues made from tones, noise and envelopes, including separately timed impacts for the skyline, rail line and courtyard. The packaged game needs no network or creation tools.

The portable tests exercise both routes at three timesteps and check gates, failure and retry. The packaged `-NightTest` feeds movement and actions through the chapter simulation and captures key frames on the helping route. It advances the simulation by 80 ms per rendered frame for a fast smoke test. Add `-RealTime` for normal speed or `-DumpMovie -UseFixedTimeStep -FPS=24` for frame output. The standalone `-SnowTest` drives the earlier rescue through the player controller. The original 3D courtyard and both apartment tests remain in the Mac suite.
