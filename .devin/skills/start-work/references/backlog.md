# Ship a backlog

Use this for an execution request covering multiple issues. A planning or
status question starts nothing. Keep to the named list, project or milestone.
For an open-ended backlog, snapshot its open issues at the start. Resolve
ambiguous scope before claiming work. Do not start an unrelated sweep.

## Pre-release

Use `start-work pre-release <project or issue list>` only on explicit request,
including a request to finish the whole set before verifying and releasing it.
Issue count alone never selects this mode. For active projects the default
remains independently shippable PRs. A request to plan or estimate runs neither.

In this mode the release is the unit of verification. Apply the ownership,
dependency, risk and capacity rules below. Replace the per-issue split, test
and landing cadence with the following steps.

1. **Freeze the release.** Snapshot the requested issues. Record keys, ordered
   dependencies, acceptance criteria, proof, PC needs, holds and assigned
   units. Check the repo's full suite command and critical user paths now.
   Preserve existing claims and PRs. Coordinate their integration with their
   builders. Never add later arrivals or land a partial release to clear a hold.
2. **Plan the branch before starting.** Group compatible issues under one
   planned `Bundle:` using [new-issue](../../new-issue/SKILL.md). Validate
   each issue, then check the combined file. List every bundle key on each
   member. Use one proof type, the highest risk and every required PC check.
   Give criteria unique references across the combined brief. For a large
   release declare `Size: exception (pre-release integration of <scope>)`
   before round one, including room for fixes. Keep the fix cap. Do not
   combine unrelated work with high risk. If scope needs separate PRs
   (incompatible proof, risk or host limits), keep independent release
   groups in draft and verify their combined candidate before any lands.
   If a split would put a broken intermediate state on main, hold that
   release for a compatible plan.
3. **Integrate continuously off main.** Use a dedicated branch such as
   `<first-key>-pre-release` from the verified default branch. One writer
   integrates commits in dependency order. Parallel builders use their own
   worktrees and return commits and proof to that writer. Track each key's
   SHA, checks and remaining gaps in the draft or tracker handoff. On resume
   reconcile with the pushed branch, open claims and current scope. Keep
   issues open until merge. A temporary broken flow is allowed only here.
4. **Test where it helps.** Write required regression proof as you build.
   Run focused tests for changed contracts, failures and safety boundaries.
   Record dependent checks deferred until integration. Fix unexpected
   failures promptly. Skip repeated broad runs and per-issue councils.
   Run the mandatory fast check on the assembled change before pushing
   the first draft. Keep all drafts out of sweep and auto-merge.
5. **Verify before ready.** Run normal council and proof for each complete
   PR. After fixes, run the full suite once on the final integrated tree,
   including the current target base. For multiple drafts, integrate their
   exact heads in landing order on a clean temporary branch. Exercise the
   agreed end-to-end paths and deferred checks. In each draft record the
   commands, outcomes, base and candidate SHAs, tree ID from
   `git rev-parse 'HEAD^{tree}'` and coverage gaps. Reuse matching results.
   A post-merge job cannot satisfy this pre-release requirement. Use its
   local equivalent where available. If the suite is missing, cannot run
   before merge or fails, keep drafts blocked and report the exact gap.
6. **Release only verified work.** A blocked issue, incomplete criterion,
   unverified integration or missing required PC pass keeps the release in
   draft. Continue independent work. After changes, renew affected reviews,
   proof and PC evidence and rerun final verification for a changed candidate
   tree. Check the target again before readiness and landing. For separate
   PRs, land only independently usable groups in order, checking that the
   remaining combined candidate still matches the verified tree. Keep all
   but the next PR in draft. Return stale PRs to draft before further work.
   Use the normal pinned gate, verify merges, then close the corresponding
   issues and clean up. Report what shipped and what remains blocked.

## Choose work

Use one coordinator for the scoped queue across sessions. Check for an
existing coordinator first. Send it new priorities and dependencies. On
handoff, confirm who owns each open PR, claim, watch and pending decision
before retiring duplicate monitoring. Leave active builders in place.

1. Read the tracker, open PRs, claims, handoffs and active worktrees. Track
   each scoped issue, its dependencies, current builder, PR and next action.
   Finish eligible existing PRs first, then unblock dependencies, then take
   independent work in priority order. Among equally urgent choices prefer
   the one that unlocks the most ready work. Keep planned bundles together.
   By default, use new-issue to split oversized work into small,
   independently testable and shippable issues. Keep changes that must
   land together in the same release.
2. Immediately before each assignment, recheck [before starting](before-starting.md)
   including takeover, owner holds, blocking links and unit overlap. Include
   assignments already made in this run. Serialize claims and verify them
   before launching a builder. Respect live claims across sessions. Recheck
   after any change of ownership. Skip a lost claim.
3. The coordinator handles tracker writes, including moving work to In Progress
   only when starting it. Give each independent builder a separate worktree,
   issue text, owned units and the normal start-work steps through verified
   merge and cleanup. Use the builder selection and placement rules. Delegate
   in parallel within host and user limits. If delegation is unavailable,
   work serially. Builders report status to the coordinator and do not
   dispatch another backlog.

Prefer independent areas when assigning builders. Identify shared contracts,
registries and cleanup paths before assigning work. For competing edits,
finish the current PR first and sequence the dependent landings. Shared
files with independent units can proceed under the usual overlap rules.

Check approved designs and decisions while builders work. Where mockups
need approval, prepare remaining options together for one owner review.
Send ready decisions promptly if waiting for others would stall work.
Keep affected screens on hold until approved.

## Keep work moving

Start up to four independent builders, keeping capacity for reviews and
respecting lower host or user limits. At each refill, add one up to six
only if independent work remains, checks start without waiting, merge
attempts are proceeding and the machine has headroom. If slots queue,
landings contend or the host is under pressure, lower the limit by one
(minimum one when capacity exists). Let active work finish. Withhold new
assignments until below the new limit. Recover one slot at a time after
pressure clears. Use actual check wait output, not total test duration.

On each completion, hold or dependency change, refresh the queue, recheck
eligibility and fill free slots immediately. Do not wait for the batch.
Maintain ownership through review and landing. Preserve all proof, council,
PC, rebase, merge and cleanup requirements.

At 15 minutes from start without a draft, or 15 minutes open without merge,
identify the slow stage and take the next safe action. At 30 minutes from
start report the bottleneck. These are investigation prompts, never reasons
to interrupt a check, bypass review or declare a council stuck.

When the stuck rule or a product decision requires the owner, follow the
normal hold and notification steps immediately. Include the decision needed,
recommended answer and tradeoff. Park that issue, release its builder slot
and continue unrelated work. Resume only after the hold clears and ownership
and overlaps are checked again.

Report progress about every 30 minutes while active, including merges,
active and remaining counts, delays and decisions. Before stopping, recheck
every remaining issue. Finish when all scoped work has verified merges and
closeout or each remaining item has a concrete blocker. Report each blocker,
who can resolve it and the next action. Respect cancellation and host limits.

## Verify the integrated result

For [pre-release](#pre-release), verify before readiness as above. Otherwise
use the [check rules](../SKILL.md#when-tests-run) for every PR. Keep
mandatory checks in place and rerun only affected tests after each fix.
At closeout, identify the integrated revision containing the final merges.
Reuse full verification covering that revision. Where a shared main job
owns it, report its result or pending status and leave execution to that
job. Otherwise run the repo's full check once on that revision if defined
and still outstanding. Report failures and remaining coverage gaps.
Never count a pending or blocked check as a pass.

## Stage times

For one issue the builder records events. For a backlog the coordinator
records them on one machine as builders report transitions. Run
`python3 <path>/shipping.py` once to generate a local run token. Keep it
for the run including resumptions. Use a separate token for each repository.
Never send it to a PR or tracker. Use this command at each transition,
once per issue in a bundle, with a tracker key or numeric GitHub issue:

```text
python3 <path>/shipping.py <run> <issue> <event>
```

- Record `start` when work starts and `draft` on draft creation.
- Record `council` before each round and `pass` after each successful council pass.
- Record `ask` when blocked on the owner and `reply` when that hold clears.
- Record `gate` before each land attempt and `merged` only after verifying merge.

Record only observed transitions. Leave earlier stages missing on takeover.
Keep normal work moving if timing fails. Do not retry a workflow action to
recover a measurement. Data stays in `~/.local/state/agent-work/shipping/`
as run tokens, issue keys, stage names and timestamps. No free text.

At progress updates and closeout run `python3 <path>/shipping.py <run>`.
Report sample counts and minutes. Compare median build (start to draft),
open (draft to merge) and total (start to merge) with targets under 10,
5 and 15 minutes respectively. Aim for nearest-rank P90 total under 60
minutes and over 90% of timed completions within an hour. Report pending
work separately. Null means unavailable. Do not add overlapping spans:
review covers first round through final pass including fixes, owner sums
paired waits, and landing covers the final gate attempt through merge.
These times include reporting delay. Targets never override checks.
