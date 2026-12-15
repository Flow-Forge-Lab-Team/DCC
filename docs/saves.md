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

Continue from victory with **E** or **A** to autosave on the landing. You can also save there with **F5** or the left shoulder. Resume places both contestants beside the waterwheel, with the same outfit and lift choice, even if you walked to the bridge before quitting. The fight stays behind you. The landing uses the existing version 2 record with `place=landing`.

## Recover a save

The file is `~/Library/Containers/local.undercast.Undercast/Data/Library/Application Support/Epic/Undercast/Saved/SaveGames/opening.sav`. The game checks a temporary copy in that folder before replacing the file. If saving fails, check free space and folder permissions, then retry with F5 or the left shoulder. If another copy of the game changed the file, quit and reopen to read its progress.

If a save is unreadable, damaged or from an unsupported version, the game leaves it in place and offers play without saving. Quit before moving files. Keep a copy of the original, then restore a known good backup, open it with a compatible build, or move it outside the folder to let a new run save. There is no cloud backup.

## Verification

`scripts/check` uses temporary directories to exercise both lifts, registration, equipment changes, failed writes, bad data and replacement. `scripts/mac --test` points the packaged chapter at a separate `Saved/SaveExercise` folder in a unique temporary directory inside the app sandbox. The script moves the results to its SamsungDev session after the checks. One run quits during combat with a desk save. A second run continues from victory, saves on the landing and quits. For each slot the script launches separate processes for Resume and New game with keyboard and simulated gamepad input. Each relaunch checks the original file byte for byte before any new checkpoint. Ordinary development exercises and unattended launches do not open the player slot.
