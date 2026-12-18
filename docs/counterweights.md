# Counterweights playtest

## Set up

You can do this alone. Open the development menu from the title and start a
fresh preview. Play as Jack and leave Duchess on the computer. Try to get
through the room. Stop reading at the table until you finish or get stuck.
The preview starts with six guard, three weapons and no previous awards.
Returning to the title leaves your story save alone.

| Device | Jump to room three | Start all five rooms | Dodge | Strike | Interact |
| --- | --- | --- | --- | --- | --- |
| Keyboard | Tab, then 3 | Tab, then G | Space | F | E |
| Xbox | Menu, then LB | Menu, then RB | B | X | A |
| PlayStation | Options, then L1 | Options, then R1 | ○ | □ | ✕ |

## After playing solo

What told you it was safe to move? What changed in the room after a win?
When did you know you could leave? Note the first moment you got confused.
If you already know the trick, try turning off the HUD with H or D-pad Down.
Can you follow the action from the couch?

## Optional co-op test

With two people, check whether each can predict who will draw the next attack
and whether either player can make a play without being coached. For a blind
run, choose two people who haven't seen the solution. Let the newcomer choose
a character.

With two controllers, press Menu or Options on the second to join. With one,
press J so the keyboard controls Jack and the controller controls Duchess.
Either player can use the exit. Give the pair just one instruction.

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
controllers, misses once, trades the lead, checks all three catches and exits
into the next room. Add `-ScalesSolo` to leave Duchess on the computer and use
Jack for all three catches. Add `-Keyboard` to enter with 3, `-ScalesHidden` to
hide the HUD or `-GalleryFilm` to capture every second simulation frame. This
checks the route and the input bindings. It cannot measure discovery,
physical controller latency or how long a new player needs.
