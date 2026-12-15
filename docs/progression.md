# First level in the Underworks

Continue from **Passage cleared** to earn experience for the first fight. Jack cleared the pump floor and Duchess drew the creatures away. Both start at level 1. Each reaches level 2 at 100 XP and level 3 at 200 XP.

While walking on the landing or in the gallery, press **I** or **B** to pause and inspect both records. Each row shows the contestant’s level, total XP, next threshold and what earned each award. Press the same button to close, or continue with **E** or **A**. Moving or advancing immediately dismisses the brief award notice. The record stays available.

| Story checkpoint | Jack | Duchess |
| --- | --- | --- |
| First arrival on the landing | 60 XP | 40 XP |
| Gallery via the chain | +20 for pulling the chain, 80 total | +60 for finding the ring, **100 total · level 2** |
| Gallery via the winch | +40 for releasing the brake, **100 total · level 2** | 40 total |

Both [passage solutions](underworks.md#service-passage) work after either lift. You can recall Duchess or switch to the winch even after she finds the ring. Only the crossing into the gallery settles the award. Levels leave combat and equipment unchanged.

## Achievement

**Unpaid Overtime** unlocks when Jack and Duchess reach the gallery together. Public Service credits Duchess for finding the release or Jack for freeing the brake, then deletes their invoice. Press **E** or **A** to dismiss the notice immediately. It also clears when you move, open progress or wait six seconds. Press **I** or **B** in the gallery to see the earned name again.

The checkpoint records the passage as soon as the pair cross. Earlier gallery saves already qualify. Resume and Retry leave the announcement off. Choosing New game starts a separate history.

The game reconstructs each contestant’s private reactions offline from three saved facts. Helping at the crossing draws sympathy for Jack and concern for Duchess. Leaving draws disapproval for Jack and relief for Duchess. Powering the lift earns Jack admiration independently of that choice. The chain amuses Jack’s audience and delights Duchess’s. The brake earns admiration for Jack alone. Each action has one place in each history, so repeats cannot add reactions. These records stay out of the interface and leave the [Custodian reveal](game-design.md) unchanged.

## Saves and verification

The [version 2 checkpoint](saves.md#where-you-return) already identifies the fight by `place=landing` and the committed solution by `landing.passage=scouted` or `landing.passage=bypassed`. [Progression.h](../Source/Undercast/Progression.h) assigns each event its XP and defines the level interval. Reading these facts gives earlier saves the same totals. Retry and Resume skip the notice. The Sump has its own run and earns no story XP.

Run `scripts/check` for interrupted attempts, both solutions and repeated restores. In `scripts/mac --test`, compare `NightLanding`, `NightGallery` and `NightProgress` with `NightProgressResume` from a fresh process. The script compares the logged totals, levels, next thresholds and saved bytes for both routes in isolated slots.

## Packaged comparison

The local `DCC/progression/FLO-5271/comparison.html` pairs the [opening freight lift](art-direction.md#opening-visual-benchmark) with both routes at 1920 × 1080 per frame. The notices leave the figures and walking path clear, and the paused rows keep each award beside its owner. The display meets the opening benchmark for this interaction. The small type and Duchess’s portrait look softer than the painted metal. The captures use simulated controls.

For **Unpaid Overtime**, see the local `DCC/achievement/FLO-5273/comparison.html`. Compare the packaged lift and gallery at 1920 × 1080, then switch to the restart and progress pairs. The notice fits the opening benchmark on both routes. It sits below the contestants and keeps the path clear. The small lettering looks softer than the bronze edges. After restart, only the progress panel carries the achievement name. The gallery, progress panel and save prompts show no audience figures.
