# PC checks and handoff

## Before enabling auto-merge

For `Needs PC: yes` or `Needs PC: manual`, copy the line to the PR body and
run `bash <path>/review-gate.sh <n> pc-sync` before marking ready. This adds
`needs-pc`; keep it until a person-posted pass names the current full head SHA.
A fail, blocked check, missing result or new push keeps or restores the label.
Run pc-sync after every fix push and post a new handoff for the new head.
An older head's pass never counts. A failure goes back to the fix loop with
the label kept; collect its Failed/Fix/Repro lines.

For `manual (...)`, follow [notifications](notifications.md) to send the
manual-PC alert and wait for the owner to perform the named check.
This is a check, not owner merge approval. A PC session runs eligible checks
itself; other sessions hand off to the PC. Post this comment, then report its
one-line prompt to the coordinator and stop until a current-head pass:

```text
PC handoff
PR: #<n>, head <full head SHA>
Prompt for Devin on the PC, from this repo's folder:
/start-work pc-check <n>
Checks:
1. <exact command or step> -> pass when <result>
Setup: <required tools; private paths as role labels>
```

## Run pc-check

Run when asked for `pc-check`, or for a PR labeled `needs-pc`.

1. With a PR number, take that PR. Otherwise `gh pr list --label needs-pc`
   and take each PR, oldest first.
2. Read the PR's newest `PC handoff` comment and run its checks and setup
   as written. With no handoff, use the issue's `Needs PC:` line. Check the
   current head even when the handoff names an older one.
3. Resolve the issue key from the PR, then use its resolved issue worktree
   path from the placement reference linked in the main path:
   `git worktree add "<resolved-issue-path>" <head SHA>`, plus the repo's PC setup.
   Fetch the requested PR head from origin and verify its SHA before creating
   or moving the worktree. Reuse a clean worktree already on that exact head.
   On a repeat PC check, a clean, owned PC worktree with no running consumers
   may move to the current head with
   `git -C "<resolved-issue-path>" checkout --detach --no-overwrite-ignore <head SHA>`.
   Do not move an implementation or operational checkout. If role, ownership,
   cleanliness or the safe checkout is uncertain, preserve and stop.
4. Run the named checks.
5. Comment on the PR, counts only, no private data. When a check could not
   run or finish (setup, access, a blocked step), post `PC check: blocked`
   with the reason instead; it is not a result, so the label stays.

   ```text
   PC check: pass | fail | blocked
   Head: <full PR head SHA>
   Ran: <commands, private paths as role labels>
   Result: <counts or outcomes>
   ```

   On `fail`, add what the fixing session needs, so it can work without
   the PC:

   ```text
   Failed:
   - <check>: <exit code, failing test names, error type, counts>
   Fix:
   - <what to change or look at; file or function when known>
   Repro: <a command that shows it without private data, or "PC only">
   ```

   Replace names, case numbers, account IDs and record contents with role
   labels and counts. If the failure can't be described without private
   data, say so, add `needs-greg`, and leave it to Greg.

6. Run `bash <path>/review-gate.sh <n> pc-sync`. It removes `needs-pc` only
   for a `pass` on the current full head SHA; after a fail or a blocked run
   the label stays. Posting a result never removes it by hand. The session
   that built the PR reads the result: fail goes to its fix loop with the
   label kept, and pass goes on to its review and merge gates. Do not
   comment `@codex fix`.
7. After merge, run the guarded worktree-cleanup helper from the main path.
   Retain any worktree it declines to remove.
