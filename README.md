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

**Which mode am I in?** Open the playtest menu with Tab, Menu or Options. Press the same button again to resume the current room. The three extras start fresh when selected. Their gear and rewards stay in that mode.

| Choose | Keyboard | Xbox | PlayStation | What to expect |
| --- | --- | --- | --- | --- |
| Continue story | F | X | □ | Return to Jack and Duchess’s chapter. Only the story saves progress. |
| Dungeon preview | G | RB | R1 | Try five rooms solo or together on a separate run. |
| [Sump survival](docs/sump.md) | E | A | ✕ | Survive six waves with AI Duchess, then open the chest. |
| Spillway training | I | B | ○ | Borrow four weapons and practice solo or together. Creatures return after a knockout. |

**After the lift puzzle**, walk up and left from the control box to the marked doors. Press E, A or ✕ there. The staff pass also works at the doors. **At the waterwheel landing**, hear the keeper’s request and inspect the wheel, then follow the gold trail to the grate. [Both ways through](docs/underworks.md#service-passage) are available.

Jack, Duchess and the announcers speak at selected moments. The other conversations are text only. All clips play locally. Press the interact button for the next line.

### The Pump Gallery

**Try the five-room run.** In a Mac development build press **Tab → G** at the title (controller **Menu → RB**). This preview starts in the Intake with the scout route and its own equipment. Move to wake the pack. Use a lit valve with at least two hunters inside the dotted lane or defeat the whole pack. Break three seals and interact at the lit arch. **R** or **Y** returns without changing the chapter.

**Continue the story.** After crossing the service passage, dismiss the award and press **E** or **A** at the gallery checkpoint. You resume at the next uncleared room. Your route determines how to prime the final pump. After losing all guard, use **E** or **A** to retry this room. Use **Q** or a shoulder button for gear, **E** or **A** to interact, **F** or **X** to strike and **Space** or **B** to dodge. Press **J** with one controller connected to hand Duchess to player two, or **Menu** on a second controller. The [gallery guide](docs/underworks.md#pump-gallery) covers the detour and pressure plate.

### The Spillway

Open the practice menu from the title or during the chapter in the Mac development build. The chapter pauses. One Cindermaw charges down the orange arrows. Six other creatures pulse when their inner rings reach the rim. Each hit removes gold health segments. Every third consecutive hit does extra damage. At zero the target disappears and returns after 2.8 seconds. A miss or getting caught breaks your own streak.

**Pair controllers on the Mac.** Put each supported gamepad in pairing mode and open [System Settings → Bluetooth](https://support.apple.com/en-us/111099). Connect each pad and return to the game. Press Tab, Menu or Options. The cyan line shows how many extended gamepads the game sees.

| Setup | How to enter the Spillway |
| --- | --- |
| Solo with AI Duchess | Tab → I, Xbox Menu → B or PlayStation Options → ○ |
| Keyboard and one controller | **Tab → J** starts co-op. Jack uses the keyboard and Duchess gets the controller. Inside the room press J to switch between solo and co-op without restarting. |
| Two controllers | Enter solo with the first pad. On the second, press Menu or Options to join as Duchess. |

The game shows each player's own button symbols. DualShock 4 and DualSense use PlayStation symbols, and other extended pads use Xbox labels.

| Action | Jack on keyboard | Xbox | PlayStation |
| --- | --- | --- | --- |
| Move and face | WASD | Left stick | Left stick |
| Strike or pounce | F | X | □ |
| Dodge | Space | B | ○ |
| Jack changes gear | Q or E | LB or RB | L1 or R1 |
| Jack hides or restores the HUD | H | D-pad down | D-pad down |
| Jack resets with current gear | R | Y | △ |
| Jack returns to the chapter | Tab → F | Menu → X | Options → □ |
| Hand Duchess back to the AI | J with one pad | Menu on Duchess’s pad | Options on Duchess’s pad |

**Try the trick.** From reset, move Jack down-right toward the lower Bellcap. When the arrows appear, dodge right and keep moving clear of the purple ring. The charge follows the locked path. If the pulse catches the moving Cindermaw, stars appear over it until it gets back up. This earns a separate crossfire count. Neither companion actions nor the trick itself spend Jack’s streak.

**Compare the four loadouts.** Try the sword, mace, greatsword and warhammer against the same target, then hide the HUD and compare the motion, trail and sound. The room keeps running. Gear changes wait until the current action ends.

**Play together.** For Duchess's turn at the trick, move Jack left and Duchess down-left from reset. Dodge right as Duchess when the arrows appear. Both players can also hit the same creature while it is flashing to interrupt the entire room. If Duchess's controller disconnects, the AI takes over. For a single reconnected pad, press J to give it back to her. Practice scores and gear stay in the room.

The packaged Mac exercise uses writable controller snapshots and simulated Xbox and PlayStation product categories. Physical pairing and input latency still need a couch test.

### Other launch options

Use `-Rescue` for the [standalone illustrated courtyard](docs/rescue.md) with its original framing. Use `-Apartment` for the [sleep study](docs/m1/sleep.md) and its development cameras. Press F for free flight, Space for the inspection views and R for the wide. The [original courtyard](M0.md) is available with `-Courtyard`. See the [original concepts](docs/m1/README.md) and the [apartment](docs/m1/environment.md) for earlier visual studies.
