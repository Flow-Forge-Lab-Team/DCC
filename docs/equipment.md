# Jack’s winter jacket

Finish [registration](registration.md) by either lift route. Once Duchess has her own record, the clerk tells Jack that his jacket is in inventory. Skipping the exchange brings you to the same prompt.

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Open or close inventory | I | Right face button (B) |
| Equip or remove the jacket | E | Bottom face button (A) |
| Replay from the desk with inventory closed | R | Top face button (Y) |

Open inventory and compare **Now** with **After equip**. Jack starts at 12 Constitution. Equip the jacket to see him put it on and reach 14. The comparison now shows 12 after removal. Take it off and put it back on. The bonus stays at two points. Duchess keeps her own record.

The clerk, scan ring and chapter clock pause while the panel is open. Walking, replay and the Sump shortcut are unavailable. Close the panel to return to the same spot with the current outfit and Constitution. Reopen to make another change. Replay clears the choice.

## Packaged Mac check

| Keyboard · before equipping | Gamepad · after equipping |
| --- | --- |
| ![Jack in his thermal shirt comparing 12 with 14](equipment/Inventory.png) | ![Jack wearing his jacket comparing 14 with 12](equipment/Equipped.png) |

Run `scripts/mac --test` for the keyboard route. For the gamepad route, set `app` to the staged app path printed by that command and run

```sh
"$app/Contents/MacOS/Undercast" -LLM -NightTest -NightPad -unattended -windowed \
  -ForceRes -ResX=1920 -ResY=1080 -NoSplash -NoSound -stdout
```

Both routes send inventory and equipment presses through Unreal’s player controller. Movement is scripted. The exercise checks that time and position stay fixed through the changes and that time advances after closing. After `NightRegistered`, look for `NightInventory`, `NightEquipped`, `NightRemoved`, `NightReequipped` and `NightResumed` in order. This checks the gamepad bindings without a physical controller.

## Tuning

[Equipment.h](../Source/Undercast/Equipment.h) defines Jack’s outerwear slot, `BaseConstitution`, `JacketBonus` and `OilskinBonus`. The game derives Constitution from the coat in that slot.

## Jack’s field kit

The keeper lends Jack a sword on the way into the Intake. Clearing each of the first three rooms adds one weapon, even if you fight through every seal. None of the gear wears out. In the Underworks, **I / RB / R1** pauses the room for both players. Use **Q / LB / L1** to compare speed, reach and stun time, then **E / A / ✕** to equip. Close the kit with the button that opened it. Outside the kit, the cycle button swaps weapons after the current move finishes. The Spillway lends all four from the start.

| Weapon | Available after | With the echo crystal |
| --- | --- | --- |
| Sword | Meeting the keeper | A longer, wider cut with a short recovery |
| Mace | Intake | Power hits all around Jack and shoves ordinary hunters away |
| Greatsword | Mushroom Beds | The longest cut, with a wider arc |
| Warhammer | Counterweights | The same radial power hit with a longer stun |

Find the crystal upstairs in the Pump Gallery. With a loose crystal, **G / RT / R2** in the kit fits it to the weapon on the right and equips it. For a coat instead, close the kit, step away from the machinery and interact. Roll to leave a double that can draw a charge or weigh down a plate. Jack puts on his jacket if he has no coat on.

Switching equipment leaves the crystal where you fitted it. Return to the workshop and interact as Jack to recover it intact. The story saves the host and the equipped weapon separately. Dungeon preview has its own inventory.

## Earned equipment in the pump gallery

Open the [service passage](underworks.md#service-passage) with Duchess or the handwheel. In the gallery, press **I** or **B** for progress, then **F** or **X** to see the pump keeper’s offer. Jack can take an **Uncommon** oilskin with a green rain cape and brass trim.

| While viewing the offer | Keyboard | Gamepad |
| --- | --- | --- |
| Accept and store the oilskin | E | A |
| Decline for this playthrough | F | X |
| Decide later | I | B |

Accepting leaves Jack in his current outfit. Press **E** or **A** again to equip the coat shown, or remove it if already worn. **F** or **X** switches the comparison between the two coats. Close with **I** or **B** to see Jack in the gallery. If you decline, only the jacket remains available.

| Jack’s outfit | Constitution |
| --- | --- |
| Thermal shirt | 12 |
| Winter jacket | 14 |
| Keeper’s oilskin | 16 |

One coat replaces the other. [Levels](progression.md) and practice scrap have no effect on this slot. The [checkpoint](saves.md) records a decision in `landing.oilskin` as `declined`, `stored` or `worn`. Earlier gallery saves and postponed offers omit the field. Resume to find the same offer under progress.

### Packaged evidence

Run `scripts/mac --test` to compare the simulated gamepad scout route (accept and equip) with the keyboard winch route (decline). Both use isolated save slots. Look for `NightOffer` on both routes, then `NightStored` and `NightEquippedOilskin` or `NightDeclined`. Compare `NightOutfit` with `NightGalleryResume` after restarting. The test checks the selected coat, Constitution and both XP records across processes.

The local `DCC/equipment/FLO-5272/comparison.html` pairs the [opening freight lift](art-direction.md#opening-visual-benchmark) with the gallery at 1920 × 1080 per frame. The teal cape and gold hem stay distinct against the wet stone, with Duchess visible on Jack’s shoulder. The silhouette and foot shadows match the opening well enough for this interaction. The cape has flatter shading than the painted surroundings, and the trim looks softer in the enlarged inventory view.
