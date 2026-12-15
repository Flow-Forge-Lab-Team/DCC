# Registration

## Reception

Both lift routes end at the same reception hall. After the threshold card, press E to step out of the lift. The clerk greets you by route. The public gate puts the bus stop survivors in the queue, while the repaired maintenance lift earns a note about your labor. Walk to the desk. When you are close enough, a prompt for the current device appears. Press it to begin the scan.

The clerk keeps stamping forms while explaining rule one. Stay inside the circle until the light closes. The ring fills as the scan holds. If you step out early, the scan starts again and the clerk repeats the rule. When it closes, the clerk records Jack, declines to give audience figures and calls for the unregistered companion. The terminal by the merchandise shelf is optional.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Leave the lift, begin the scan, advance dialogue, read the terminal | E | Bottom face button |
| Skip the companion exchange | F | Left face button |
| Walk | WASD | Left stick |
| Retry reception, keeping the route | R | Top face button |
| Replay the chapter at the stop | R | Top face button |

## Companion scan

The service starts filing Duchess as personal property. She cuts it off to complain about the wait in the tree. Her portrait and name appear with her first words. Read Jack's reply at your own pace. The Next prompt waits 1.2 seconds on her complaint and 1.1 seconds on his reaction. All dialogue works offline.

Retry before Duchess speaks returns you to the lift doors with the route intact and both scans reset. Once she speaks, retry goes straight to the two-contestant card. Skip is available from the property line and ends at the same card. Neither action grants an item or shows audience figures. The clerk introduces [Jack’s inventory](equipment.md) on the card. Replay from the card returns to the [resume and new game menu](saves.md).

## Packaged Mac captures

These are untouched 1920 × 1080 frames from the packaged `-NightTest` on the helping route.

| [Entry](registration/Entry.png) | [Desk prompt](registration/Desk.png) |
| --- | --- |
| ![Jack and Duchess leave the lift](registration/Entry.png) | ![Jack near the desk with the scan prompt](registration/Desk.png) |
| [Rule one](registration/Rule.png) | [First words · keyboard](registration/Duchess.png) |
| ![The clerk explains rule one](registration/Rule.png) | ![Duchess complains about the wait in the tree](registration/Duchess.png) |
| [Jack's reaction · gamepad](registration/Reaction.png) | [Stop](registration/Stop.png) |
| ![Jack realizes Duchess can talk](registration/Reaction.png) | ![Jack and Duchess are registered as two contestants](registration/Stop.png) |

`scripts/mac --test` runs the keyboard route. Run the staged executable again with `-LLM -NightTest -NightPad -unattended -windowed -ForceRes -ResX=1920 -ResY=1080 -NoSplash -NoSound -stdout` for the gamepad route. The exercise sends E or the bottom face button through Unreal's player controller at the desk and throughout the exchange. Movement is scripted. Physical gamepad input remains unverified.

Both runs capture `NightProperty`, `NightDuchess`, `NightReaction`, `NightIndependent` and `NightRegistered` in order. The portable tests drive both routes at three timesteps and check rapid advances, skip, retry and replay. The spatial proof checks that you can reach the desk and the terminal.

## Sources and recovery

The hall and clerk are original Grok Imagine (`grok-4.7`) studies for staging, not final art. The hall prompt asked for an empty, spotless reception in the steep three-quarter view of `Art/Rescue/Lift.png`. It specified white stone, chrome and teal inlay, a curved counter, a scan ring, an underground view, open brass lift doors and a terminal with merchandise. It excluded people, audience figures, numbers and text. The clerk prompt asked for a 2 × 2 sheet in the style of `Art/Rescue/Neighbors.png`. It shows an original four-armed clerk in a white and teal uniform with a stamp, pen, clipboard and coffee: two full-body stamping frames above a smiling and a bored portrait. The 1280 × 720 hall was resampled to 1672 × 941. The open black background, including pockets between the arms, became transparent while ink lines stayed. Then the figures were scaled to fit their cells.

Restore the exact files from Git. Re-generating moves the counter, ring and walkable floor that `QuietNight::Clear` and the clerk staging in `SnowScene.cpp` were measured against. Run `shasum -a 256 -c docs/registration/sources.sha256` at the repository root.
