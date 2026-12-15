# First floor of the Underworks

Take the public gate after helping at the bus stop or restore power to the maintenance lift. Finish [registration](registration.md) with Jack and Duchess. At the desk, **I** opens [inventory](equipment.md). Leave the jacket stowed for 12 Constitution or put it on for 14. Both outfits keep the clogs. Close inventory and press **E** to enter the Underworks.

The arrival card waits for a second **E**. Check Jack’s outfit and read Duchess’s advice before starting. Her blue mark shows which creature she has drawn away. Use that opening to close the distance. Step sideways across the orange arrows or put a pump in the way of a charge. Leave the violet ring before the white circle reaches its edge.

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Enter the floor, then begin | E | A |
| Move | WASD | Left stick |
| Strike nearby creatures | Hold F | Hold X |
| Dodge | Space | B |
| Drink a tonic | Q | LB |
| Retry the encounter | R | Y |
| Continue from victory | E | A |
| Save on the landing | F5 | LB |

**Passage cleared** ends the encounter when both creatures fall. Retry from defeat, victory or mid-fight to return to the arrival card with the same lift choice, two contestant records and outfit. Health, tonics and enemy positions reset. Until you continue, the [checkpoint](saves.md) stays at registration.

Press **E** or **A** on the victory card to reach the landing. Both routes arrive beside the waterwheel with Duchess on Jack’s shoulder. Press **I** or **B** to see [how each contestant earned XP](progression.md). **R** or **Y** here returns you to the start of the landing and keeps your discoveries.

## Settlement investigation

Follow the smoke to the waterwheel on the left or cross the quay to the pump keeper beneath the bridge lamps. Press **E** or **A** to investigate and advance each line. **F** or **X** skips the rest of the exchange. Either order works.

* The keeper needs the drain pump running again. Residents spend every night passing buckets up the stairs to keep the lower houses dry. If you took the public gate, the keeper heard about you from the woman at the bus stop.
* Water pours over the wheel, but the axle stands still. Duchess spots the stall. Jack identifies the seized bearing and follows the drive to the service grate. On the maintenance route he recognizes the same scorch marks he saw on the lift winch.

After each exchange the game saves what you learned. Return for a short reminder or follow the new objective. With both clues, check the barred outlet in the middle of the canal wall. The winch sits beside the narrow pipe that crosses the water.

## Service passage

Approach the grate and press **E** or **A** to hear Jack’s assessment. Both choices work from either lift.

* **Ask Duchess to scout** with **E** or **A**. Watch her cross the pipe to the grate. When she spots the brass ring, advance her line and wait for her to jump back. Press **E** or **A** to pull the release chain.
* **Read the winch** with **F** or **X**. After Jack explains what’s holding the gate, wind the red wheel with **E** or **A**, then trip the brake with **F** or **X**.

Call Duchess back with **F** or **X** during her outward trip. You can still use the winch after she finds the ring. Walk away to leave the controls and return to try again. **R** or **Y** resets an unfinished attempt with both clues intact.

The grate rises and the footbridge extends. The keeper calls out how you did it. Advance or skip that line and the pair cross together. Reaching the pump gallery saves the route. Retry and Resume now start inside, with Duchess on Jack’s shoulder. The pump still needs work.

## Pump Gallery study

[Compare five moments from the same shared camera](pump-gallery/README.md). These offline studies explore both service routes, a pressure plate, an optional coat upgrade and the restart. The playable chapter currently stops at the gallery checkpoint. Local co-op is available in [Spillway practice](../README.md).

## Separate practice room

In a development build, **Tab** then **E** opens [The Sump](sump.md). **Tab** then **F** resumes the story. The six waves, pump choices, scrap and chest belong to that run alone. On the story floor the pumps provide cover and the fight ends as soon as both creatures fall.

## Route checks

Run `scripts/check` to drive both lifts through the desk, lose and retry with the two outfits, and play through the first fight, the landing and the six-wave practice run. Run `scripts/mac --test` for the packaged routes.

* `-NightTest` takes the public gate, equips, removes and re-equips the jacket, then continues through arrival, defeat, retry and victory. It follows the investigation to the grate and asks Duchess to scout. Add `-Mechanical` to use the winch, `-MaintenanceRoute` to start with the wheel or `-NightPad` for gamepad events. The Mac suite checks a separate `-CombatQuit` run and [restarts](saves.md#verification) after each possible first clue.

  Look in each run’s `Saved/Screenshots/Mac` for `NightBridge`, `NightRequest`, `NightQuestion` and `NightBuckets` at the bridge, and `NightInspect`, `NightStillWheel` and `NightBearing` at the machine. `NightClueResume` shows the remaining objective on restart. `NightGrate` shows where both leads converge.

  `NightChoose` shows the controls. Follow `NightScout`, `NightRing`, `NightReturn` and `NightChain` or `NightWinch`, `NightWind` and `NightBrake`. Compare `NightRising`, `NightOpen` and `NightCross` with `NightGallery` and the separate process’s `NightGalleryResume`.
* `-PumpTest` starts while Jack is asleep, enters practice through the menu, loses, retries, clears all six waves, opens the chest and wakes Jack on return. It checks the final 35 scrap, the paused chapter clock and the untouched registration and story encounter.

These frames show packaged Mac gameplay. The first fight ended with zero scrap. The independent run finished with 35 scrap at 2:26. The tests use scripted input and do not check a physical controller.

| Story arrival | Duchess draws a creature away |
| --- | --- |
| ![Duchess explains the blue mark while Jack wears his winter jacket](underworks/Arrival.png) | ![Duchess and her marked target on the pump floor](underworks/Assist.png) |
| Story victory | Independent practice victory |
| ![Passage cleared after the first pair](underworks/Clear.png) | ![The Sump tallies scrap after opening the chest](underworks/Sump.png) |

## Landing art

The [landing](../Art/Rescue/Landing.png) is an original 1672 × 941 ImageGen illustration. The brief paired the [freight lift](night/Lift.png) framing and painted metal with the [pump floor](../Art/Rescue/Sump.png) palette. It called for an empty slate quay, running water under a bronze wheel and an amber bridge leading to inhabited workshops. The game adds foam, lantern light, projected shadows and the existing cast. The thermal walk uses the chapter stride with clogs.

The local FLO-5268 comparison pairs `NightLift` and `NightLanding` from one packaged Mac run at 1920 × 1080 each. The worn bronze, cool paving and amber path meet the [opening benchmark](art-direction.md#opening-visual-benchmark) for this stop. Both contestants read clearly at the bridge. The quay has less foreground depth than the lift, and the wheel itself stays still.

The [pump keeper](../Art/Rescue/Keeper.png) uses one original transparent ImageGen illustration for the full figure and dialogue portrait. The brief called for a canal worker in a leather apron, with linen around both hands and amber light against a cool sleeve. Smoke rises from the hot bearing while water spills over the stationary wheel.

The local `DCC/underworks-landing/FLO-5269/comparison.html` pairs packaged `NightLift` with the investigation at 1920 × 1080 per frame. The keeper’s outline reads against the bridge lights, the portrait makes the bandages legible and the hot hub stands apart from the water. The scene meets the opening benchmark for this interaction. The keeper holds a single pose and the apron’s fine texture is less distinct at walking distance.

The [pump gallery](../Art/Rescue/Gallery.png) is an original 1672 × 941 ImageGen illustration based on the landing. The brief placed the stalled drive and bronze pipes under amber lamps along the back wall, leaving a broad slate walkway in front. The service grate uses the landing’s masonry and bridge, the existing red handwheel from the pump sheet and Duchess’s leap and crouch poses.

The local `DCC/service-passage/FLO-5270/comparison.html` pairs the packaged freight lift with the scout, winch, crossing and gallery at 1920 × 1080 per frame. The ring stands out against the water, the lit deck shows the path and the gallery’s worn metal and amber reflections meet the opening benchmark. The projecting pipe looks flat from this angle. The handwheel changes light when wound and has no turning animation.
