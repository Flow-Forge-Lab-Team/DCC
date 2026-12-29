# Council review

A council reviews one change before its PR is marked ready. Each seat is an
independent reviewer that reads the change fresh, read-only.
The session that built the change convenes the council with one blocking
command and reads the findings from that command's output.

`python3 <path>/council --help` has the commands, the ledger format and the
exit codes. `council-brief.md` beside the script is what every seat is told:
what to look for, the severity definitions and the reply format. Grade
findings against it.

## Before building

For complex work, check the assumptions that could change the design before
writing code. Use the issue, existing decisions, callers, tests and the
actual API contract. For example, if approval depends on a version, verify
the write can enforce that version even when another writer intervenes.

Use only the examples relevant to the change. Reuse known answers.

- Across components, trace one real value through encoding, storage and
  final use. Can the writer omit a field the reader requires?
- Can a stale, failed or partial read look like verified absence?
- Trace an interrupted save, restore or retry. Does a newer edit or
  cancellation win? Can recovery repeat an external action?
  Can an unrelated lookup invalidate a draft?
- Who authorized each read, change or effect? On cleanup or lost access,
  trace each persisted state through every route. Can a saved copy or
  scheduled job survive a reset?
- In EarlyFlock language handling, contrast a request with similar words
  quoted or negated. Would both trigger the same action?

Use the most vulnerable criterion or safety boundary to guide the existing
proof and self-check. If the evidence leaves a material scope or product
choice open, pause the affected behavior before building it.
Ask the owner with the options, recommendation and tradeoff,
set the owner handoff and continue independent work. No extra review round,
document or test run is required by this check.

## 1. Freeze

Commit the work (`scripts/check` green, `git status --short` clean). Save the
issue text to a file outside the worktree: `council` validates top-level
`Proof:` (`--intent <text>` with `--proof <type>` if no issue file), `Bundle:`
for multi-issue PRs (N6), and the 1,000 hand-written line cap (lifted only by
`Size: exception (<why>)` present at round 1, before any size refusal).

When refused for size and the work cannot be split: add `needs-greg`, comment
the count and why, notify with [notifications](notifications.md), and stop.

## 2. Convene

`council round --base origin/<default-branch> --issue <file>` seats available
reviewers of the builder's row in `council-table.json` in parallel and
automatically runs the judge when a blocker or should is raised; run it in the
background and wait for the entire command (including fallbacks and sequential
judge attempts) to complete rather than cutting it off on a per-seat timeout.
Set the builder via `--builder <model>`, `COUNCIL_BUILDER`, or the PR body's
`Model:` line (`<lead> + <sidekick>` for Fusion).

- Exit 4 (a seat gave no verdict): rerun once with `--seats <name>` (add
  `--timeout 1500` in the background if it timed out); if no seat still returns
  a verdict after the rerun and any fallback, set Current handoff for a machine
  that has the row's reviewers and stop. Never seat a reviewer by hand.
- Exit 3 (no row reviewer can sit on this machine): set Current handoff for a
  machine that has them and stop.
- One-family review on a `Risk: high` PR waits rather than passing (no
  `needs-greg`). Where a reviewer outside the builder's families can sit,
  `council round --base origin/<default-branch>` joins the first one into the
  latest round without consuming a round, then run `council pass`.

## 3. Answer

`council round` automatically runs the judge from `council-table.json` on every
raised blocker or should and prints an action (`fix`, `skip`, `ask`, or
`no judge`), who hits it, the harm, and a plain sentence. Run `council judge`
manually only if a round was left unjudged.

- `fix`: fix it, or dispute it with evidence.
- `skip`: the judge called it false, or both rare and small with no acceptance
  criterion broken or untested. Nothing else is skipped: a rare but serious
  finding counts, and so does a small one people hit every day.
  `council` auto-declines it with the judge's plain sentence by default.
  Leave it out of `--ledger` and run `council pass` if no actionable findings
  remain. Only pass `--override-skip <id>` on `council round --since` for
  private data or a secret in the diff.
- `ask`, `no opinion`, or `no judge`: decide by the rules below and keep going;
  do not stop for the owner.

A reviewer may hand over a script that shows a failure. Before the judge, the
council runs it confined on the change, then on the base. When it exits 86 on
the change and not on the base, the failure is confirmed. A confirmed blocker is
`fix`, skips the judge, and its fix is exempt from the fix cap. Fix it, or
dispute it with evidence when the script tests the wrong thing: `council`
refuses to decline it, except as `owner accepted:` under the stuck rule. A
confirmed should goes to the judge, which is told that a script proved it, and
is answered like any other finding. Any other result, or a machine that cannot confine it (only a Mac can), leaves the finding to the
judge as if it had no script. A record too long for one PR comment is published
with its scripts compressed (zlib, base64), and as SHA-256 alone if that is
still too long; `state.json` keeps the text.

Check each kept finding against the code (`council` drops findings without a
valid citation or severity before judging). Put every actionable (`fix`, `ask`,
`no opinion`, or `no judge`) blocker and should in a ledger file (one per line:
`<id> fixed <sha>`, `<id> disputed: <evidence>`, or `<id> declined: <reason>`);
`skip`ped findings auto-decline:

- Under `Proof: tests`, write a test that fails without the fix; under
  `refactor` or `none`, add no new test.
- List each skipped or asked finding in the PR body under `Known limits` (plain
  sentence and action taken).

**Scope is fixed.** Do not let repeated reviews cause scope creep: the change
does what the issue asks and no more.

- Prefer deleting or narrowing code over adding guards, options, or helpers.
- Decline any finding that adds a new capability into a follow-up issue
  (`<id> declined: follow-up <issue>`).
- Decline failures requiring two unusual conditions together (unless the judge
  graded the harm `serious`), wider compatibility, or tests for paths outside
  the acceptance criteria.
- One fix commit per round, plus a separate commit for exempt fixes (`harm=serious`,
  a confirmed blocker, or citing an AC where the judge did not answer `criterion=no`), staying under
  the round fix cap (larger of 60 lines or 15% of round 1 hand-written lines).
  If over cap, cut the fix or decline into a follow-up issue before reconvening.

## 4. Reconvene

On entering round 2, check whether the first findings share a mistaken
assumption. Compare disputed behavior with the acceptance criteria, prior
decisions and actual API or caller guarantees. Address the common cause
in the same fix where possible. Give evidence for disputes and route real
product choices through the stuck rule. Preserve the ledger, fix cap and
review mode, including confirm-only review where applicable.

In normal-risk rounds 2 and 3 answering fixes or disputes, confirm only
open findings against the previous reviewed head, even for a dispute
without a new commit. If a seat missed a verdict, include every fix since
its last verdict. Use the earliest of the answering seats’ last reviewed
heads as `--since`. New findings must be
cited blockers on changed lines. A seat retry uses the same scope.
High-risk fixes keep broader review and the required reviewer families.
After two rounds focus on resolving findings and actual blockers, including
regressions, security, privacy, data integrity and missing required proof.
Route optional work to a separate issue. Preserve the checks for a new
change after a pass, a rebase or a required full restart.

For `fixed` or `disputed` findings, push and run
`council round --since <previous round's head> --ledger <file>`. A council has
three rounds. After round 3 the same command picks what comes next:

- **Confirmation:** once per council, when every open finding was first raised
  in round 3 and is marked `fixed <sha>`.
- **New council on the whole change:** when any other finding is still open and
  all of them, apart from judge skips, are marked `fixed <sha>` in commits made
  since the last review. It needs no owner and happens once: a second stuck
  council goes to the owner. Run it before any rebase.
- **Stuck:** anything else, such as a disputed or declined finding.

Mark a finding `fixed` only when you agree with it and the fix stays inside the
issue. When it needs a scope or product decision, follow the stuck rule instead.

## 5. Pass

When every blocker and should is resolved, skipped, or declined: push, run
`council pass` (with `--ledger <file>` if actionable findings were declined
after the last round; omitted `skip`s auto-decline), and paste the printed
`Council:`, `Proof:`, `Bundle:`, and any `Known limits:` / one-family lines
into the PR body. A Claude Code cloud session that cannot
write to GitHub (exit 5) hands the pushed head to a Mac session. Any commit pushed
after a pass needs `council round --since <passed head>` and a new pass.

The stuck rule applies only when `council` says so, or when a fix needs a scope
or product decision: add `needs-greg`,
comment both sides in two or three lines each, notify with
[notifications](notifications.md), and stop. From there only the owner restarts
the council (`--restart-stuck "<decision>"`, with `--ledger <file>` declining
each finding the owner accepted: `<id> declined: owner accepted: <reason>`).

## 6. After a rebase

Resolve conflicts per [sharing a file](before-starting.md#sharing-a-file), never
editing generated skill copies by hand. When no blocker or should is open, push
and run `council round --base origin/<default-branch> --issue <file> --rebased`
(adding `--ledger <file>` for declined findings) to open a fresh three-round
council on the rebased head.

The same command after a pass compares the hand-written patch before and after
the rebase:

- Same patch, and the new base changed none of its files: the pass carries, no
  seat runs. Push and run `council pass`.
- Same patch, but the base changed a file it also touches: the seats that
  passed it read only where the two meet, and may raise only blockers.
- Anything else, or a one-family pass on a `Risk: high` change: a new council on
  the whole change.

A carried pass does not look at the change again: defects the first council
missed, or a clash through a file only the base changed, are left to the fast
check on the merged tree. `land` repeats the comparison itself.

The default branch's `.generated-files.json` names files to leave out of the
comparison: `{"files": ["docs/build.json", "gen/"], "command": "<regenerates them>"}`.
The command runs as the fast check does (own clone, no `setup`), from the base's
copy of those files, and must reproduce the committed ones exactly.

A new council on the branch, after a rebase or a restart, starts with what the
earlier ones settled: each finding judge-skipped or declined, with its reason.
A finding that repeats one is dropped as already settled unless a line it cites
changed since that finding was closed. The seat marks a repeat `Repeats: S1`;
the same words at the same place count without the mark. Fixed and resolved findings are not
settled. `council pass` lists the carried ones once under `Known limits`.

## Taking over

A builder in another checkout or on another machine continues the same
council: read the PR's council record and the issue's Current handoff, check
out the PR's pushed head (`gh pr checkout <n>`), and run the next council
command. `council round`, `judge` and `pass` first read the record
on the branch's open PR; `brief` and `seats` never do.

- The rounds, findings, ledger, the three-round cap and how the council ended
  come with it. A fix round goes to the seats that raised the findings. On a
  machine with no CLI for one of them it is refused, and the message names
  the reviewer and the CLIs that provide it: hand over to a machine that has
  one.
- A record on the PR that is ahead of the local copy replaces it. Local
  rounds the PR lacks are published. When the two parted, so neither
  continues the other, the command refuses, names both and changes nothing:
  keep one by hand.
- Only a record by an account with write access to the repo (its
  permission, not its author association, decides), or by an App installed
  on it, is read. With no open PR, or no `gh`, the local copy
  stands; when `gh` cannot answer, or a record cannot be read, the command
  refuses.
- A fix round whose head is not in the branch as pushed to origin, a fix
  that was never pushed, still counts toward the three rounds. Its follow-ups
  and new findings are set aside, the findings it answered are open again,
  and the command names the head: make that fix again and review it in a fix
  round. A checkout that does not hold the pushed head is told to pull first.

## The record on the PR

After every `council round`, `judge` and `pass`, each council of
the branch is on its open PR: one comment per council, edited in place, and
nothing is posted when it is unchanged. With no open PR, or when `gh` cannot
write, the command ends as before and says `record not published`; the next
council command publishes it. On a head the latest council already passed,
`council pass` puts back a missing record or status and changes nothing else:
run it once on a PR that passed before records were published.

Briefs, replies, diffs and logs stay local, and `state.json` stays the
working copy. A finding about private data names the file and line, never the
value.

Other tools read the comment without this script (FLO-5020's report), so its
form is a contract: change it only together with them.

- Line 1: `<!-- council-record branch=<branch> council=<n> -->`, the branch
  percent-encoded and `n` counting the branch's councils from 1.
- Then a summary for people: how the council ended, the builder's and the
  reviewers' families and whether the PR waits, each round with its head
  and builder, each seat with its family, model, verdict, seconds and why it
  sat, each seat that did not sit and why, the missing family when one family
  reviewed the round, and each finding with its outcome.
- Then, in a `json` code block, one line starting `{"council_record":1,`:
  JSON with `branch`, `council` (`n`), and `record` (`<`, `>`, `&`, backticks,
  and `@` escaped with `\u`).
- The `council` status links the comment as its `target_url`, and its
  description ends ` record sha256:<16 hex digits>`: the start of the
  SHA-256 of that line's UTF-8 bytes, without the line break.
