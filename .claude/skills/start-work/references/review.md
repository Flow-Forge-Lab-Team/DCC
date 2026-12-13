# Review evidence and unavailable tools

Use the bundled `review-gate.sh` with Bash 3.2+, gh and jq (Git Bash on Windows).
The installed review-gate workflow publishes the required GitHub status using
the default-branch implementation. Check repository protection before enabling
auto-merge: the default branch must require review-gate under its effective
protection rules, with PRs only, squash, and no up-to-date requirement. A
workflow or published status alone does not enforce the gate. If protection
cannot be verified, lacks the required gate, or auto-merge is unavailable, keep
auto-merge off and report the gap. Use `check` followed by `merge <clean-sha>`
only after `check` prints `clean <clean-sha>`; the merge command rechecks the
same head's evidence. A changed head needs a fresh council pass and PC evidence.

## Commands and results

- `bash <path>/review-gate.sh <n> check`: 0 `clean <sha>`; 2 a failed check, a
  PC failure or CHANGES_REQUESTED; 3 held, closed or merged; 1 waiting
  (`council-missing`, `council-record-missing`, `one-family`, pending checks,
  draft) or an error.
- `record` prints, as one line of JSON, the council record the head's
  `council` status vouches for, the one the gate counts; with none it prints
  `none` and exits 1.
- `threads` lists unresolved thread IDs. Resolving is housekeeping, not a
  merge requirement: `resolve PRRT_...` resolves the IDs, then
  dispatches one review-gate run. Prefer it to the GitHub UI: a UI resolve
  fires no event.
- `--repo owner/name` before `<n>` makes every mode act on that repo's PR;
  without it, the repo is the folder's `origin`.
- `pc` reads current-head pass/fail/none; `pc-sync` also maintains needs-pc.
- `status` publishes gate evidence through github-status.py in GitHub Actions.
  PC yes/manual must have needs-pc before readiness; pc-sync owns that label.

Green checks include CI that has not reported yet. A `pull_request` workflow
run on the head that has not completed is `checks-pending` even before its
jobs show checks; one that failed or was cancelled fails. `status` can perform a
one-time startup wait when expected `pull_request` CI or ready-for-review
workflows have not yet appeared. A run's completion re-evaluates the gate
through `workflow_run`, so a PR workflow's name must match its globs.

Read the failed logs or the review on exit 2. On 1, inspect the reason: mark a
draft ready only after the council passes; report API errors as blockers.
While checks run, wait with one blocking command. Do not leave a polling
shell running when handing back.

## Current-head evidence

A `council` commit status in state success on the PR head is the review.
`council pass` posts it once every blocker and should is resolved or declined.
Pasting its line into the PR body runs the gate; the pass asks for a run itself
only on a ready PR whose body already holds the line or cannot be read. The status belongs to that commit: a later
push needs `council round --since <the passed head>` and a new pass. Holds,
checks and PC evidence apply as always, and a person's CHANGES_REQUESTED
holds the PR until that person clears it.

Nothing on GitHub reviews for the gate, so there is no review to wait for or
to request. Codex's automatic review may still comment when a PR opens or
turns ready. Its comments and threads are advice and never block a
council-passed PR: read them once and fix what is real.

Without a `council` success status on the head the gate waits and reports
`council-missing`, whatever reviews the PR has on GitHub: hold a council.

The status counts only with the council's record on the PR. `council pass`
publishes the record as a PR comment, then posts the status ending
`record sha256:<digest>`. The gate looks for a comment whose record line has
that digest and whose council passed on this head; the comment's author does
not matter, as only an account that can push can post the status. Without
one, or when the record was edited after the pass or made for another head,
the gate waits and reports `council-record-missing`. A PR whose council passed
before councils published records reads the same. To clear it, run
`council pass` again in the builder's checkout on the passed head: it
publishes the record and reposts the status. When that checkout is gone, hold
a new council on the head.

On `Risk: high` PRs, `record-check.py` checks cross-family coverage from the
record against the default branch's `council-table.json`. When no reviewer with
a verdict is from outside the builder's families, the gate waits with:

- `one-family: builder <families>, reviewers <families>`: join a reviewer from
  another family as the [council](council.md) reference says, then run
  `council pass`.

Two kinds of PR have no building session and need no council. An exact
generated sync passes on its `sync-proof.py` proof, and a Dependabot PR
passes on green checks alone. Every hold, check and PC requirement applies
to both.

## Limited/cloud sessions

A cloud session holds its council as the [council](council.md) reference
describes, with the seats of the builder's row its machine has. Without
push or gh, complete the implementation, tests and council, and supply the PR
body including Model family, Risk, Needs PC, the council line with any
warning `council pass` printed, and validation for the host-created PR.
`council pass` cannot post its status without gh, or where a proxy refuses gh
writes as a Claude Code cloud session's does (exit 5): report that with the
reviewed head. If able to fix later findings, push the fixes, hold the
council on the new head and renew the PC handoff. Hand readiness, auto-merge
and gate checks to the coordinator with gh, who holds the council again on
the pushed head when the status was not posted; never claim a gate verdict
you could not verify.
