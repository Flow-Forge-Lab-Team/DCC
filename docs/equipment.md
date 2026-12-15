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

[Equipment.h](../Source/Undercast/Equipment.h) defines the one jacket (`opening.jacket`), its fixed owner, `BaseConstitution` and `JacketBonus`. The game derives Constitution from the equipped flag. Changing the flag never creates another item. The choice lasts for this chapter run only.
