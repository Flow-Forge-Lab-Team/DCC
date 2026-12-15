# Undercast

*The whole universe is watching.*

A man leaves his apartment to retrieve his cat. The city vanishes, the two of them enter an underground survival show, and the cat draws a much bigger audience.

Undercast is a personal, noncommercial, single-player action RPG for macOS first and Windows later. **DCC** is the repository and Linear project name. Our first release target is a polished 30–60 minute offline adventure from the last quiet night on Earth through the first boss encounter.

## Production guide

| To answer this question | Read |
| --- | --- |
| What can the player do, and whose story is this? | [Game design](docs/game-design.md) |
| How should it look, sound and feel? | [Art direction and review](docs/art-direction.md) |
| Which system owns each behavior? | [Technical architecture](docs/architecture.md) |
| Where did an asset come from, and can we recover it? | [Asset catalog](docs/assets.md) |
| What belongs in the next build? | [Production roadmap](docs/roadmap.md) |
| Which earlier ideas changed? | [Decision index](docs/decisions.md) |

These documents describe the approved design. The [DCC project](https://linear.app/flowforgelab/project/dcc-cecd0a2264ff) tracks delivery. See [AGENTS.md](AGENTS.md) for the current check and launch instructions.

## Current build

Run `scripts/try main` after merge. [The Last Quiet Night](docs/night.md) opens at 2:17 a.m. Press E to [resume](docs/saves.md) or wake Jack on the first run. Investigate the open window, collect his jacket and clogs and follow Duchess. Hold S to come down the stairs. Explore with WASD, interact with E, use F for the alternate action and R to retry the current area. Escape quits. On a controller use the left stick and the bottom, left and top face buttons respectively.

After registering both contestants, use **I** to choose Jack’s outfit and **E** to enter [the first Underworks encounter](docs/underworks.md). Press E again when ready. Hold F to strike, press Space to dodge and Q to heal.

Press **Tab** then **E** during the chapter to try [The Sump](docs/sump.md), a standalone Underworks room. Use E at a pump between waves. Press R to retry or Tab then F to resume the story. On a controller use Menu then the bottom face button to enter.

### The Spillway

Press **Tab → I** or **Menu → B** from the opening or during the chapter in the Mac development build. The chapter pauses. One Cindermaw charges down the orange arrows. Six other creatures pulse when their inner rings reach the rim. Interrupt a warning with a hit. A miss or getting caught breaks your own streak.

**Pair controllers on the Mac.** Put each supported gamepad in pairing mode and open [System Settings → Bluetooth](https://support.apple.com/en-us/111099). Connect each pad and return to the game. Open the practice menu with Tab or the first pad’s Menu button. The cyan line shows which extended gamepads the game sees. Button names below use the Xbox layout. On PlayStation use Options for Menu, Square for X, Circle for B, Triangle for Y and L1/R1 for LB/RB.

| Action | Jack on keyboard | Jack on controller | Duchess on controller 2 |
| --- | --- | --- | --- |
| Move and face | WASD | Left stick | Left stick |
| Strike or pounce | F | X | X |
| Dodge | Space | B | B |
| Previous or next loadout | Q or E | LB or RB | — |
| Hide or restore the HUD | H | D-pad down | — |
| Reset with current gear | R | Y | — |
| Return to the chapter | Tab → F | Menu → X | — |
| Take over or release Duchess | — | — | Menu |

**Try the trick.** From reset, move Jack down-right toward the lower Bellcap. When the arrows appear, dodge right and keep moving clear of the purple ring. The charge follows the locked path. If the pulse catches the moving Cindermaw, stars appear over it until it gets back up. This earns a separate crossfire count. Neither companion actions nor the trick itself spend Jack’s streak.

**Compare the four loadouts.** Try the sword, mace, greatsword and warhammer against the same target, then hide the HUD and compare the motion, trail and sound. The room keeps running. Gear changes wait until the current action ends.

**Play together.** The first pad controls Jack. Press Menu on the second pad inside the Spillway to play Duchess. For her turn at the trick, move Jack left and Duchess down-left from reset. Dodge right as Duchess when the arrows appear. Both players can also hit the same creature while it is flashing to interrupt the entire room. Press Menu again on pad two or disconnect it to hand Duchess back to the AI. Practice scores and gear stay in the room.

### Other launch options

Use `-Rescue` for the [standalone illustrated courtyard](docs/rescue.md) with its original framing. Use `-Apartment` for the [sleep study](docs/m1/sleep.md) and its development cameras. Press F for free flight, Space for the inspection views and R for the wide. The [original courtyard](M0.md) is available with `-Courtyard`. See the [original concepts](docs/m1/README.md) and the [apartment](docs/m1/environment.md) for earlier visual studies.
