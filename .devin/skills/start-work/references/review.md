# Review evidence and unavailable tools

Use the bundled `review-gate.sh` with Bash 3.2+, gh and jq (Git Bash on Windows).
Nothing runs on GitHub Actions: the gate runs on your machine. The default
branch requires the `review-gate` status under its effective protection rules
(PRs only, squash, no up-to-date requirement), and only `land` posts it.
`bash <path>/review-gate.sh <n> land <head-sha>`, run from a checkout of the
repo, verifies every gate input on that head locally, publishes `skill-copies`
and `review-gate` success on it and squash-merges it pinned. It runs once and
waits only for a fast-check slot. A changed head needs a fresh council pass
and PC evidence.

## Commands and results

- `bash <path>/review-gate.sh <n> check`: 0 `clean <sha>`; 2 a failed check, a
  PC failure or CHANGES_REQUESTED; 3 held, closed or merged; 1 waiting
  (`council-missing`, `council-record-missing`, `one-family`, pending checks,
  draft) or an error.
- `land <head-sha>` (`merge` is the same): 0 `merged <sha>`; otherwise
  `head-moved <sha>`, the `check` result that stopped it, or `merge failed`.
  It also requires a PC pass when the PR needs one, matching skill copies
  against the PR tree, and `test-proof.py` passing on the head merged into
  `origin/<default>` when the default branch has `.test-proof.json`.
- `shared-units` (exit 3): `origin/<default>` has changed a unit the PR changes
  too since the PR branched off; each file and unit is listed. Rebase as
  [sharing a file](before-starting.md#sharing-a-file) says. Generated copies,
  lock files and proven syncs never count.
- `comments-failed`: on that merged tree, the PR adds a comment, docstring or
  lint suppression; each file, line and fix is listed. Synced agent files and
  files the default branch's `.gitattributes` marks `linguist-generated` or
  `linguist-vendored` are skipped. The PR's own marks count
  once merged. Needs Git 2.40+.
- `carry-failed`: the council's pass was carried across a rebase and the gate's
  own comparison does not hold, or a file `.generated-files.json` names is not
  what its command produces. Hold a new council: `council round --base`.
- `fast-check-failed`: the default branch's `.fast-check.json`
  (`{"setup": "<optional>", "command": "<fast check>"}`) did not pass on that
  merged tree within 20 minutes. It runs in its own clone with an empty home
  and no tokens, so `setup` installs dependencies. On a Mac a sandbox also
  blocks outside files, logins and local sockets (Docker included).
  A passing `--base` run records a local pass receipt under `~/.fast-check/passed/`
  keyed by the exact tree, base, branch and `.fast-check.json` config; a later
  `fast-check.py --base` or `land` on the same tree, base and config reuses that
  pass without waiting for a slot or repeating the check (`--require-confined`
  reuses only a confined pass).
  Otherwise it first takes one of this machine's slots, shared by every repo: two, or
  the number in `~/.fast-check/slots`. A merge check (`--base`) goes ahead of
  ordinary checks that have waited less than five minutes when it joins.
  Each group keeps arrival order. Running checks keep their slots. The wait
  log shows how many are ahead. The 20-minute limit starts with the slot.
  A slot frees when its run ends or is killed.
- `python3 <path>/fast-check.py --slot -- <command>` runs any command in one of
  those slots, in place, prints the seconds it took and exits with its code. Use
  it for a repo's own fast check or longer suite. After 30 minutes in the slot,
  or `--limit <minutes>` given before `--`, it stops the command with everything
  it started and exits 124: that is a failure, never a pass. Find what hangs
  before you raise the limit.
- `fast-check-unconfined`: a Dependabot PR on a machine without that sandbox.
  Nothing ran; land it from the Mac.
- `record` prints, as one line of JSON, the council record the head's
  `council` status vouches for, the one the gate counts; with none it prints
  `none` and exits 1.
- `threads` lists unresolved thread IDs. Resolving is housekeeping, not a
  merge requirement: `resolve PRRT_...` resolves the IDs.
- `--repo owner/name` before `<n>` makes every mode act on that repo's PR;
  without it, the repo is the folder's `origin`; `land` still needs a
  checkout of that repo as the working folder.
- `pc` reads current-head pass/fail/none; `pc-sync` also maintains needs-pc.
- `status` prints the gate state that github-status.py publishes from your
  machine; that refresh leaves a clean head's `review-gate` pending, as only
  `land` posts success. PC yes/manual must have needs-pc before readiness; pc-sync
  owns that label.

A head with no `pull_request` workflow run has no CI to wait for. Where a
repo still has one, a run on the head that has not completed is
`checks-pending` and one that failed or was cancelled fails; reported checks
still fail or hold the head.

Read the failed logs or the review on exit 2. On 1, inspect the reason: mark a
draft ready only after the council passes; report API errors as blockers.
Do not leave a polling shell running when handing back.

## When main is broken

Where `repos.yaml` in agent-skills gives a repo a `main_check`, a job tests main
in full after merges and posts the result as the commit status `main-check`. A
failure is tried twice and gets one issue; when both tries fail in identifiable
test file(s), the status names them. From then on `land` exits 3 with
`main-broken` and names that issue for any PR whose changed files are covered
by a failing test (or for every PR when no specific failing test could be
identified), except the PR that fixes it: its title starts with the issue's key,
or its body closes the GitHub issue. Unrelated PRs whose changed files are not
covered by the failing test keep merging.

Read the issue. If nobody is on it, build it now, before anything else in the
repo. Otherwise leave a held PR ready and run `land` again once main passes: a
hold needs no new council, rebase or test run. A repo without a `main-check`
status is never held, nor is a proven sync.

## Current-head evidence

A `council` commit status in state success on the PR head is the review.
`council pass` posts it once every blocker and should is resolved or declined.
On a ready PR whose body already holds the line or cannot be read, the pass
also refreshes the gate's statuses from your machine. The status belongs to
that commit: a later push needs `council round --since <the passed head>` and a new pass. Holds,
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

A PR is `Risk: high` when its issue or body says so, or when it changes a path
the default branch's `.risk-paths.json` lists (a JSON list of files, `folder/`
or globs) or that file itself. An unreadable list holds the PR as `gh-error`.
On those PRs, `record-check.py` checks cross-family coverage from the
record against the default branch's `council-table.json`. When no reviewer with
a verdict is from outside the builder's families, the gate waits with:

- `one-family: builder <families>, reviewers <families>[, changes <path>]`:
  join a reviewer from another family as the [council](council.md) reference
  says, then run `council pass`.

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
council on the new head and renew the PC handoff. Hand readiness and the
`land` merge to the coordinator with gh, who holds the council again on
the pushed head when the status was not posted; never claim a gate verdict
you could not verify.
