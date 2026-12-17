# Save and resume on Mac

The game keeps one local checkpoint for this Mac user. Quit with Escape. The next time you open the game, the painting at 02:17 offers these controls.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Resume, or wake up on the first run | E | A (bottom) |
| New game | F | X (left) |
| Confirm replacement | F again | X again |
| Cancel replacement | E | A |
| Save when the prompt is visible | F5 | Left shoulder |

**New game** keeps the previous record until the first successful checkpoint in the apartment. Play again on the lift or registration card returns to the opening menu.

## Where you return

Autosave runs when a stable chapter fact changes. Home, the ruins, the street, the lift station, reception and the Underworks landing have fixed return points. Explore freely and use the save prompt to write the current checkpoint again. During a conversation, rescue, puzzle or timed scan, finish the action first. A return starts at the area's entry point, with your decisions and collected items intact.

Once both contestants register, resume goes straight to the completed desk. Changing the jacket saves even with inventory open. Returning closes inventory and applies the outfit once. The Underworks fight, its retries and the practice room leave the checkpoint alone. If you quit in combat or on **Passage cleared**, resume at the desk and enter a fresh encounter.

Continue from victory with **E** or **A** to autosave on the landing. You can also save there with **F5** or the left shoulder. Resume places both contestants beside the waterwheel, with the same outfit and lift choice, even if you walked to the bridge before quitting. The fight stays behind you. Finish or skip a conversation to save its clue. On return the objective points to the missing clue or, with both, the service grate. Version 2 records with `place=landing` can now include `landing.clues` with a value of `keeper`, `wheel` or `both`. Earlier saves without this field load with neither clue.

During a [service passage](underworks.md#service-passage) attempt, the saved checkpoint stays on the quay with both clues. Once the pair reach the pump gallery, the same version 2 record gains `landing.passage=scouted` or `landing.passage=bypassed`. Only records with both clues can have a passage result. Resume places both contestants in the gallery without replaying the opening or the keeper’s response.

### The Underworks run

Enter from the gallery checkpoint. Each completed approach room advances `gallery.rooms` (1–4). The next visit starts in the next room even if you left before walking to the arch. The five low bits of `gallery.badges` belong to the Intake, Mushroom Beds, Counterweights, Confluence and Pump Gallery in order. A set bit awards one Tideglass and one extra point of maximum team guard. Zero values are omitted. The reader rejects awards ahead of your last clear and final-room facts in unfinished approaches.

Room clears determine the available weapons. The optional `gallery.weapon` defaults to the sword. The reader rejects a selected or socketed weapon the player has yet to earn. Only the final room can add `gallery.pump` (primed or running), `gallery.echo` (loose, jacket, oilskin or a weapon name) and `gallery.discovery=pressure`. The optional `gallery.outcome` requires running pumps. It records `diverted` for three opened vents or `broken` for a damaged drive. With no outcome the Custodian still awaits. A completed report can be reopened at the brass plate.

Earlier version 2 records with a pump or crystal and no room record resume in the final room. Older unprimed visits with no crystal begin at the Intake. XP comes from the saved pump state once. Boss phases, enemy positions, guard damage, partial seals, charge direction, temporary doubles, player assignments and streaks reset on entry. **Tab → G** uses separate progress and equipment.

## Recover a save

The file is `~/Library/Containers/local.undercast.Undercast/Data/Library/Application Support/Epic/Undercast/Saved/SaveGames/opening.sav`. The game checks a temporary copy in that folder before replacing the file. If saving fails, check free space and folder permissions, then retry with F5 or the left shoulder. If another copy of the game changed the file, quit and reopen to read its progress.

If a save is unreadable, damaged or from an unsupported version, the game leaves it in place and offers play without saving. Quit before moving files. Keep a copy of the original, then restore a known good backup, open it with a compatible build, or move it outside the folder to let a new run save. There is no cloud backup.

## Verification

`scripts/check` uses temporary directories to exercise both lifts, registration, equipment changes, failed writes, bad data and replacement. `scripts/mac --test` points the packaged chapter at a separate `Saved/SaveExercise` folder in a unique temporary directory inside the app sandbox. The script moves the results to its SamsungDev session after the checks. One run quits during combat with a desk save. Two more runs save on the landing and quit, one after the keeper and one after the wheel. For each slot the script launches separate processes for Resume and New game with keyboard and simulated gamepad input. Each relaunch checks the original file byte for byte before any new checkpoint. Each landing run then resumes to find the remaining clue, opens the passage and restarts inside the gallery. The script checks the saved approach, compares the file before and after a preview, and plays all five rooms on both approaches. A second process checks the running pump, all four approach clears and five earned shards. Ordinary development exercises and unattended launches do not open the player slot.
