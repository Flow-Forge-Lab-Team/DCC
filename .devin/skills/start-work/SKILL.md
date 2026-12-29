---
name: start-work
description: "Ship a scoped backlog or multiple issues continuously, or take one issue through a draft PR, current-head review, fixes, a local gate merge and guarded cleanup. Use when asked to start, continue or finish an issue or PR, run pc-check, sweep stalled PRs, or run a pre-release batch with final verification before main."
---

# Start work

## Inputs

Use [backlog](references/backlog.md) for multiple issues, including explicit
[pre-release](references/backlog.md#pre-release) requests. For `pc-check`
see [PC checks](references/pc-check.md). For [sweep](references/sweep.md),
require an explicit request. Otherwise follow the single-issue path below.

## Coordinating builders

Use one coordinator across sessions for each backlog.
For each execution record [stage times](references/backlog.md#stage-times).
Read in parallel, write in series: subagents may search, read and review in
any number; one writer per worktree, and [one test run](#when-tests-run) per
question. Two builders run at once only on different issues whose units do not
overlap. One builder per unit holds across sessions, via new-issue's overlap
check and step 1's; an issue that waits for the owner holds none.

A question for the owner stops only the work that needs its answer. Before you
report that everything left is waiting, check each issue left in your list
against [before starting](references/before-starting.md) again, and start every
one it lets through.

## When tests run

Test once per question. Pre-release requires final checks before readiness.

- **Building:** the repo's fast check, or the part of it that AGENTS.md gives
  for the files you changed. In a repo with `.fast-check.json`, running
  `python3 <path>/fast-check.py --base origin/<default>` on your committed head
  records a pass for that tree, base and config so `land` reuses it.
- **After a fix for a council finding:** commit the fix first, then rerun only
  the tests that cover the fix (passing the previous verified commit to a
  changed-files runner, or running only the test file covering the fix), not
  the whole suite again. If the fix touches shared code with no narrower test
  target, run the fast check.
- **Default mode, once before ready for high risk** (declared or by path)
  **in a repo without a post-merge `main-check` job**: the `Full check:` in
  AGENTS.md, where the repo has one, on the head that passed the council. Where
  the shared job tests main after merges (`main_check` in `repos.yaml`), do not
  run the full check before `gh pr ready`. A ready PR can be landed by the
  sweep. A failure is step 5.
- **Not again** on code that passed: not after a rebase that left the patch
  unchanged, and not because main moved. With `.fast-check.json`, `land` runs
  that check on the merged tree only when no pass is already recorded for the
  same merged tree, base and config.
- **Main:** never run or wait for its full check. Where a repo has one, a job
  runs it after merges; while it fails, `land` holds with `main-broken` only
  PRs whose changed files are covered by the failing test (or all non-fix PRs
  when no specific failing test could be identified)
  ([when main is broken](references/review.md#when-main-is-broken)).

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

Before complex work, [check assumptions](references/council.md#before-building).
Build, prove per `Proof:` and [test locally](#when-tests-run) (no Actions).
Before pushing Commit 1, check every AC and caller of changed code. For a
regression, name a broken implementation that could still pass. Close that
gap in the existing proof. Drive the real entry point with an independent
trigger and expected result. Never supply the behavior under test yourself.
Run `python3 <path>/check-comments --base origin/<default>` as `land` does.
Use `python` for `python3` on Windows throughout this skill and references.
Push Commit 1 and open a draft PR (issue link, `Model:`, `Proof:`,
`Needs PC:`, and `Risk: high` when applicable; `Closes #<n>` for GitHub
issues), then hold the council. Never put private data in any log, issue,
PR, commit or finding.

## 4. Ready

Run `council round --base origin/<default> --issue <file>`
([council](references/council.md)). The zero-tool judge runs automatically.
Where binding, leave dismissed nits and scope alone. Wait on missing rulings.
[Reconvene](references/council.md#4-reconvene) only for actionable findings.
Fix in one commit and retest per [When tests run](#when-tests-run)
(normal-risk rounds 2–3 confirm fixes), push, run `council pass`, and paste
what it prints into the PR body. Never wait for or request a GitHub review
([review evidence](references/review.md)). For Needs PC `yes` or `manual`,
follow [PC checks](references/pc-check.md) and run `pc-sync` before readiness.
For `Risk: high`, first run the [full check](#when-tests-run) if it applies.
Run `gh pr ready <n>` and land it as step 6 says.

## 5. Fix

For anything arriving after a council pass (a failed local check, PC fail,
human review, or real Codex advice):

1. Put a ready `Risk: high` PR back to draft (`gh pr ready <n> --undo`): the new
   head needs step 4 again (including the full check where
   [When tests run](#when-tests-run) asks for one). Make the smallest fix (scope
   stays fixed); reply with the reason if wrong.
2. Make one fix commit, then test the fix ([when](#when-tests-run), passing the
   last verified commit to a changed-files runner).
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

After verified merge, run `worktree-cleanup --worktree <path>` from outside the
worktree; run `--apply` only when it reports `remove`. Keep any path it
declines and report why: a harness-owned worktree kept only for `in use (self:`
is clean and defers to `daily-sweep`; fix or report any other reason. Report
merged state, tracker closeout, cleanup and remaining actions, ending with the
repo's exact try command (e.g. `scripts/try <n>` or `scripts/try main`).
