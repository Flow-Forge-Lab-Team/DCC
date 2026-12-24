---
name: start-work
description: "Take an issue through a draft PR, current-head review, fixes, a local gate merge and guarded cleanup. Use when asked to start, continue or finish an issue or PR, run pc-check, or sweep stalled PRs."
---

# Start work

## Inputs

Input: issue key/number, a PR to continue, `pc-check [<n>]`, or explicit `sweep`.
For pc-check read [PC checks](references/pc-check.md); for sweep read
[sweep](references/sweep.md). Otherwise follow the main path below.

## Coordinating builders

Read in parallel, write in series: subagents may search, read, run tests and
review in any number; one writer per worktree. Two builders run at once only
on different issues whose units do not overlap. One builder per unit holds
across sessions, via new-issue's overlap check and step 1's; an issue that
waits for the owner holds none.

A question for the owner stops only the work that needs its answer. Before you
report that everything left is waiting, check each issue left in your list
against [before starting](references/before-starting.md) again, and start every
one it lets through.

## 1. Read

Read AGENTS.md and the issue (Goal, ACs, Proof, Risk, Needs PC).
[Check](references/before-starting.md) for unit overlaps and unfinished
blockers before starting. Move Linear work to In Progress via linear-tools;
GitHub-issue repos use the claim helper in [placement](references/placement.md).
Validate `.agent/issue-profile.json` via workstation-sync when present. On an
existing PR, read its body, reviews, threads and checks first. Take over
another session's issue only once stopped
([council](references/council.md#taking-over)).

## 2. Branch

Reuse the harness's worktree or create `<dev-root>/.worktrees/<repo>/<branch>`
per [placement](references/placement.md). Branch `<key>-<slug>`, PR title
`<key>: <summary>` (or every key for a planned `Bundle:`).

## 3. Build

Nothing runs on GitHub Actions: all verification is local. Build, prove the
change per `Proof:`, and run the repo's fast check. Before pushing Commit 1,
run a pre-push self-check against every AC and every caller of changed code,
and `python3 <path>/check-comments --base origin/<default>`, which `land` runs.
Run every `python3 <path>/...` here and in the references with the working
interpreter: `python3`, or `python` on Windows.
Push Commit 1 and open a draft PR (issue link, `Model:`, `Proof:`,
`Needs PC:`, and `Risk: high` when applicable; `Closes #<n>` for GitHub
issues), then hold the council. Never put private data in any log, issue,
PR, commit or finding.

## 4. Ready

Run `council round --base origin/<default> --issue <file>`
([council](references/council.md)); blocking findings trigger the zero-tool
judge automatically inside `council round`. Fix real findings in one commit
(normal-risk Round 2 runs confirm-only), push, run `council pass`, and paste
what it prints into the PR body. Never wait for or request a GitHub review
([review evidence](references/review.md)). For Needs PC `yes` or `manual`,
follow [PC checks](references/pc-check.md) and run `pc-sync` before readiness.
Run `gh pr ready <n>` and land it as step 6 says.

## 5. Fix

For anything arriving after a council pass (a failed local check, PC fail,
human review, or real Codex advice):

1. Make the smallest fix (scope stays fixed); reply with the reason if wrong.
2. Run the fast check and make one fix commit.
3. Review the fix with `council round --since <passed-head>`, push, run
   `council pass`, and update the PR body.
4. For PC-required work, run `review-gate.sh <n> pc-sync` and renew the
   PC handoff. Reply `Fixed in <sha>` on a person's thread.

After round 3 keep running `council round --since <last-reviewed-head> --ledger
<file>`: it confirms the fix or opens a new council. Only when `council` says to
follow the stuck rule, or a fix needs a scope or product decision, add
`needs-greg`, comment what's stuck, notify
([notifications](references/notifications.md)), and stop.

## 6. Merge

From the builder's checkout, run `bash <path>/review-gate.sh <n> land <head-sha>`
([review evidence](references/review.md)). It runs once and never waits: it
verifies the gate locally (council, record, PC, holds, skill copies,
`check-comments`, `test-proof.py`, `.fast-check.json`), publishes
`review-gate` success on that head and squash-merges it pinned. A held PR
(needs-pc, needs-greg) lands once the hold clears; daily-sweep also
lands clean ready PRs. On a moved head return to step 5. Verify state is MERGED
before closeout. Rebase only on a real conflict, which
[a unit both changed](references/before-starting.md#sharing-a-file) always is
(`council round --rebased`; an unchanged patch keeps its pass; renew any PC
check). Deploy promptly per repo procedure. If the PR carried uncommitted
live-checkout work, advance it per
[live-checkout recovery](references/live-checkout.md).

## 7. Clean up

After verified merge, run `worktree-cleanup --worktree <path>` then `--apply`
from outside the worktree; keep any path it declines and report why. Report
merged state, tracker closeout, cleanup and remaining actions, ending with the
repo's exact try command (e.g. `scripts/try <n>` or `scripts/try main`).
