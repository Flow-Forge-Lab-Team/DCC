# Play on Windows

Double-click `Play-Undercast.cmd` in the root of your clone. It fetches the latest `main`, builds it and opens the game. The build starts from scratch each time, so expect a wait. If a step fails, the window stays open with the error and the path to its log. From a terminal, `Play-Undercast.cmd -Test` runs the smoke tests instead.

## Setup

Install Git, Unreal Engine 5.8, Blender 5.2 LTS and Visual Studio with Game development with C++ and the Windows SDK. Clone the repository with access to its origin. If your scratch path contains spaces, set `DCC_SCRATCH` to a writable folder without them:

```bat
setx DCC_SCRATCH C:\dcc
```

Open a new window after `setx`. `UE_ROOT` and `BLENDER` override the tools the script finds.

## Two players

Connect the pads before or during play. The game looks for new ones about once a second. Both seats work in the Dungeon preview, Spillway training and the Underworks rooms of the story.

| Setup | Jack | Duchess | Start |
| --- | --- | --- | --- |
| Two pads | First pad | Second pad | Enter the room, then press Menu on the second pad |
| Keyboard and one pad | Keyboard | The pad | Press J in the room or the mode menu |
| One pad or keyboard only | Either | AI | Nothing to do |

Menu on Duchess’s pad, or J with a single pad, hands her back to the AI. Unplugging her pad does the same. The room carries on in each case. If Jack’s pad disconnects, he moves to the keyboard and Duchess keeps hers. The next pad to connect takes Jack’s seat. A third pad waits until a seat is free.

The left stick moves, X strikes and B rolls or dodges. Clicking the left stick toggles sprint. The right trigger gives Jack a power strike. D-pad down hides the HUD. In the rest of the story and the Sump, the first pad moves Jack and the face buttons on either pad work for him.

## Limits

The game reads XInput, which covers Xbox pads and others in XInput mode. Windows does not present a PlayStation pad as XInput by itself. One running through a translation layer shows Xbox button names.

`scripts/check` covers the button map, stick bearings, trigger and stick clicks, seats, handoffs and disconnects with simulated slots. It runs without Windows or a controller. The Windows build with this adapter has not been packaged or played on a PC yet. Physical pads, wireless dropouts and latency also need a playtest. No controller model is certified.
