# Registration

## Reception

Both lift routes end at the same reception hall. After the threshold card, press E to step out of the lift. The clerk greets you by route. The public gate puts the bus stop survivors in the queue, while the repaired maintenance lift earns a note about your labor. Walk to the desk. When you are close enough, a prompt for the current device appears. Press it to begin the scan.

The clerk keeps stamping forms while explaining rule one: stay inside the circle until the light closes. The ring fills as the scan holds. If you step out early, the scan starts again and the clerk repeats the rule. When it closes, the clerk records Jack, declines to give audience figures and calls for the unregistered companion. This increment stops there, before the companion scan. The terminal by the merchandise shelf is optional.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Leave the lift, begin the scan, advance dialogue, read the terminal | E | Bottom face button |
| Walk | WASD | Left stick |
| Retry reception, keeping the route | R | Top face button |
| Replay the chapter at the stop | R | Top face button |

Retry in reception returns you to the lift doors with the route intact and the scan reset. At the stop, the same button replays the chapter. Nothing here changes inventory or progression.

## Packaged Mac captures

These are untouched 1920 × 1080 frames from the packaged `-NightTest` on the helping route.

| [Entry](registration/Entry.png) | [Desk prompt](registration/Desk.png) |
| --- | --- |
| ![Jack and Duchess leave the lift](registration/Entry.png) | ![Jack near the desk with the scan prompt](registration/Desk.png) |
| [Rule one](registration/Rule.png) | [Stop](registration/Stop.png) |
| ![The clerk explains rule one](registration/Rule.png) | ![The scan is complete and the companion is next](registration/Stop.png) |

`-NightTest` now continues past the threshold. It captures `NightReception`, `NightDesk`, `NightClerk`, `NightScan` and `NightRegistered`, then passes at the stop. The portable tests drive both routes into reception at three timesteps and check the shared arrival, the retained route, the explicit scan action, the circle rule, retry and the stop. The spatial proof walks the reception floor and checks that you can reach the desk and the terminal.

## Sources and recovery

The hall and clerk are original Grok Imagine (`grok-4.7`) studies for staging, not final art. The hall prompt asked for an empty, spotless reception in the steep three-quarter view of `Art/Rescue/Lift.png`. It specified white stone, chrome and teal inlay, a curved counter, a scan ring, an underground view, open brass lift doors and a terminal with merchandise. It excluded people, audience figures, numbers and text. The clerk prompt asked for a 2 × 2 sheet in the style of `Art/Rescue/Neighbors.png`. It shows an original four-armed clerk in a white and teal uniform with a stamp, pen, clipboard and coffee: two full-body stamping frames above a smiling and a bored portrait. The 1280 × 720 hall was resampled to 1672 × 941. The open black background, including pockets between the arms, became transparent while ink lines stayed. Then the figures were scaled to fit their cells.

Restore the exact files from Git. Re-generating moves the counter, ring and walkable floor that `QuietNight::Clear` and the clerk staging in `SnowScene.cpp` were measured against. Run `shasum -a 256 -c docs/registration/sources.sha256` at the repository root.
