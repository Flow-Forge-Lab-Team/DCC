# First level in the Underworks

Continue from **Passage cleared** to earn experience for the first fight. Jack cleared the pump floor and Duchess drew the creatures away. Both start at level 1. Each reaches level 2 at 100 XP and level 3 at 200 XP.

While walking on the landing or in the gallery, press **I** or **B** to pause and inspect both records. Each row shows the contestant’s level, total XP, next threshold and what earned each award. Press the same button to close, or continue with **E** or **A**. Moving or advancing immediately dismisses the brief award notice. The record stays available.

| Story checkpoint | Jack | Duchess |
| --- | --- | --- |
| First arrival on the landing | 60 XP | 40 XP |
| Gallery via the chain | +20 for pulling the chain, 80 total | +60 for finding the ring, **100 total · level 2** |
| Gallery via the winch | +40 for releasing the brake, **100 total · level 2** | 40 total |

Both [passage solutions](underworks.md#service-passage) work after either lift. You can recall Duchess or switch to the winch even after she finds the ring. Only the crossing into the gallery settles the award. Levels leave combat and equipment unchanged.

## Saves and verification

The [version 2 checkpoint](saves.md#where-you-return) already identifies the fight by `place=landing` and the committed solution by `landing.passage=scouted` or `landing.passage=bypassed`. [Progression.h](../Source/Undercast/Progression.h) assigns each event its XP and defines the level interval. Reading these facts gives earlier saves the same totals. Retry and Resume skip the notice. The Sump has its own run and earns no story XP.

Run `scripts/check` for interrupted attempts, both solutions and repeated restores. In `scripts/mac --test`, compare `NightLanding`, `NightGallery` and `NightProgress` with `NightProgressResume` from a fresh process. The script compares the logged totals, levels, next thresholds and saved bytes for both routes in isolated slots.

## Packaged comparison

The local `DCC/progression/FLO-5271/comparison.html` pairs the [opening freight lift](art-direction.md#opening-visual-benchmark) with both routes at 1920 × 1080 per frame. The notices leave the figures and walking path clear, and the paused rows keep each award beside its owner. The display meets the opening benchmark for this interaction. The small type and Duchess’s portrait look softer than the painted metal. The captures use simulated controls.
