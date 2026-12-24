# Sweep (explicit request only)

A fix round picked up by the sweep follows the main path: fix, a council on
the new head, auto-merge and cleanup. Carry the existing round count;
after round 3 run `council round --since <last-reviewed-head> --ledger <file>`
again. Add needs-greg and notify only when `council` says to follow the stuck
rule, or a fix needs a scope or product decision. The round count comes from
the council's record on the PR: a swept PR is a takeover, so its council
continues from that record.


Run only when the user requests `start-work sweep`; this installs no schedule.
The sibling `workstation-sync/scripts/pr_sweep.py` links a PR to a GitHub issue
by `Closes #<number>` (also fixes/resolves) in its body, else to Linear issues
by the keys that start its title (`KEY-1: summary`, `KEY-1, KEY-2: summary`).

1. Resolve this project's explicit origin `owner/name`, then run:

   ```text
   python <bundle>/pr_sweep.py list --repo <owner/name>
   ```

   Rows with `"tracker": "linear"` list their `keys` and sit in
   `needs-handoff` until their handoffs are given. Read each key's issue with
   linear-tools, run this skill's `handoff.py show --payload` on it, write
   the outputs to one JSON file keyed by issue key, and run `list` again with
   `--handoffs <file>`.

2. Read all buckets and the `selected` list: at most three oldest eligible,
   distinct issues. Draft, unlinked, recently active, stuck/PC-held, claimed
   and `needs-handoff` rows remain listed but unselected. A Linear issue is
   eligible only when its handoff is `ready` for an `agent`; `in-progress` is
   a claim. Any ineligible peer PR also blocks that whole linked issue from
   selection, and a PR with several keys needs every key eligible. Never
   take over a foreign/stale claim without explicit owner approval. Stop
   immediately if credits are exhausted; retain remaining rows, release any
   claim held by this run as `retryable` and write any handoff this run set
   `in-progress` back to `ready`.
3. For each selected row, reread the issue/PR and take it. A GitHub issue is
   taken by acquiring its own claim as in the placement reference linked from
   the main path. A Linear issue is taken by writing its handoff as
   `in-progress` with linear-tools and reading it back. A changed row, a lost
   claim or a handoff that reads back otherwise is skipped.
   Continue one issue through the normal tests, council, PC gate and auto-merge/PC
   handoff. Record its outcome before continuing; a failed check is work to fix,
   not evidence of an idle reviewer. A parent sweep holds no continuation claim.
4. Before considering a branch update, run:

   ```text
   python <bundle>/pr_sweep.py update-needed --repo <owner/name> --pr <n>
   ```

   The helper rereads unknown mergeability. If still unknown, defer and report
   it. Rebase only for confirmed conflicts;
   default-branch movement alone is insufficient. Then run
   `council round --rebased`: an unchanged patch keeps its pass and needs no
   new test run. Any other head change needs its tests, a fresh council pass
   and any required PC evidence.

5. Report selected PRs, outcomes, skipped buckets and next actions. Open PRs and
   stuck/PC handoffs remain pending; installation is not merge or verification.
