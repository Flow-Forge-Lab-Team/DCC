# Counterweights playtest

## Set up

Start with one newcomer and one experienced player who have not seen this room.
Let the newcomer choose a character. Open the development menu from the title
and start a fresh, unsaved preview.

| Device | Jump to room three | Start all five rooms | Dodge | Strike |
| --- | --- | --- | --- | --- |
| Keyboard | Tab, then 3 | Tab, then G | Space | F |
| Xbox | Menu, then LB | Menu, then RB | B | X |
| PlayStation | Options, then L1 | Options, then R1 | ○ | □ |

With two controllers, press Menu or Options on the second to join. With one,
press J so the keyboard controls Jack and the controller controls Duchess.
Either player can use the exit. The shortcut starts with six guard, the first
three weapons and no previous awards. Returning to the title leaves the
story alone.

## Give the pair one instruction

“Get both of you through this room. Talk to each other as you play.”

Explain the buttons if needed. Keep the rest of this page out of view.

## Observer only

Start timing at first movement. Keep quiet until both characters cross or
the players ask to stop. Note any help separately. Count an ordinary combat
win as a clear, even if the pair never discover the trick.

* For each seal, record the target just before the lane turns orange, any
  deliberate handoff, misses, and how the players cleared it. Note who first
  recognized that the direction was fixed.
* Watch how they get past the two heavy hunters. On the last seal, record
  whether they follow it or anticipate where it will stop.
* Note the time of the final clear and when someone actually uses the exit.
  Separate time spent finding the stairs from time spent fighting.

After the run, ask each player “What made the creature choose?” and “Which
decision changed the fight?” Then swap characters. Can the other player
deliberately draw a charge while their partner makes space?

The trick reads if the pair can predict who will draw a charge, hit a seal
on purpose and explain when it was safe to move. A clear alone cannot
establish that. Record a prompted success separately from a discovery.

## Scripted check

The packaged Mac development build accepts `-unattended -SaveTest
-CounterweightsTest` in an isolated test directory. This uses two simulated
controllers, misses once, trades the lead, checks all three catches, and
exits through the next room. Add `-Keyboard` to enter with 3, `-ScalesHidden`
to hide the HUD, or `-GalleryFilm` to capture every second simulation frame.
This checks the route and the input bindings. It cannot measure discovery,
physical controller latency or how long a new pair needs.
