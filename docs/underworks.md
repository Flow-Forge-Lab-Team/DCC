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

Press **E** or **A** on the victory card to reach the landing. Both routes arrive beside the waterwheel with Duchess on Jack’s shoulder. Walk right along the canal toward the two amber lamps. The settlement is visible across the bridge. The walk ends at the foot of the bridge. **R** or **Y** here returns you to the start of the landing.

## Separate practice room

In a development build, **Tab** then **E** opens [The Sump](sump.md). **Tab** then **F** resumes the story. The six waves, pump choices, scrap and chest belong to that run alone. On the story floor the pumps provide cover and the fight ends as soon as both creatures fall.

## Route checks

Run `scripts/check` to drive both lifts through the desk, lose and retry with the two outfits, and play through the first fight, the landing and the six-wave practice run. Run `scripts/mac --test` for the packaged routes.

* `-NightTest` takes the public gate, equips, removes and re-equips the jacket, then continues through arrival, defeat, retry and victory. It leaves the victory card, walks to the bridge and captures `NightLanding` and `NightBridge`. Add `-NightPad` to use gamepad events for the desk, encounter and exit. The Mac suite also checks a separate `-CombatQuit` run and [both restarts](saves.md#verification).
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
