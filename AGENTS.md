# DCC

Undercast is a Mac-first Unreal Engine game. See README.md and M0.md.

<!-- agent-workflow:begin (synced from Flow-Forge-Lab-Team/agent-skills template/AGENTS.md; edit it there) -->
## Agent workflow

`new-issue` writes issues; `start-work` executes them through auto-merge.

- **Issue first (default):** Before editing files for a feature, fix, or
  refactor that does not already name an issue or PR, file one in this repo's
  tracker (`Tracker:` below — Linear by default, or GitHub Issues) with
  `new-issue` and execute it via `start-work`. Skip only when the user
  explicitly opts out (e.g. "no issue", "skip issue", or scratch exploration).
- Linear is the default tracker unless this repo says GitHub Issues. Issues
  declare Goal, ACs, `Proof: tests | refactor | none`, `Needs PC:`, and
  `Risk: high (<why>)` when applicable. Move Linear work to In Progress; use
  branch `<key>-<slug>` and PR title `<key>: <summary>` (or every key for a
  planned `Bundle:`; never bundle `Risk: high` with unrelated work).
- Reuse the harness's worktree, or `<dev-root>/.worktrees/<repo>/<branch>`.
  One issue, one branch, one PR.
- Build locally and prove per `Proof:`: under `tests`, cover runtime
  behaviour, regressions and security or privacy boundaries — not heavily
  mocked ops/CI scripts, wording, static config or redundant per-AC
  permutations. Run the fast check and self-check every AC and caller of
  changed code before pushing.
- Push Commit 1 and open a draft PR (issue link, `Model:`, `Proof:`,
  `Needs PC:`, and `Risk: high` when touching risky paths) BEFORE running
  `council round 1` so CI overlaps review. Push at most once per council
  round; heavy suites run in CI.
- CI runs only when it can change a decision: a `changes` job skips synced
  agent-file-only PRs (`references/agent-files.txt`) and skips heavy jobs on
  docs/unit-only changes; `main` skips jobs its PR already passed on the same
  tree. Use the cheapest runner for tiny jobs, set `timeout-minutes` to ~2x
  normal runtime, read `references/ci-runner.md` before changing heavy-job
  runners, avoid duplicate push/PR triggers, and set PR `concurrency` with
  `cancel-in-progress: true`.
- Hold a council with start-work's `council` (`council round` auto-runs the
  judge on blocking findings; normal-risk Round 2 is confirm-only). The
  council is the review; never wait for or request a GitHub review, and treat
  Codex automatic comments as advice.
- Paste `council pass` output into the PR body, run `gh pr ready <n>`, verify
  effective branch protection requires `review-gate`, and immediately run
  `gh pr merge <n> --auto --squash` without pre-merge `watch` polling.
  Otherwise keep auto-merge off, report the gap, and use
  `bash <path>/review-gate.sh <n> check` then `merge <clean-sha>`.
- Fix real findings with the smallest change; after a push to a passed PR,
  review only what changed with `council round --since <passed-head>`, then
  pass again. If three rounds plus a round-3 confirmation aren't clean, add
  `needs-greg`, explain what's stuck, notify and stop.
- High risk means secrets, payments, live client data, production deploy
  config, destructive migrations, or risky paths named here; it needs no
  owner approval.
- For PC yes or manual, run `bash <path>/review-gate.sh <n> pc-sync` before
  readiness and after each push; `needs-pc` holds until a person-posted PC
  pass on the current head.
- Rebase only for real conflicts (hold a new council afterward, plus PC check
  if required). Deploy promptly through the repo's deploy procedure.
- End a builder's final report with the repo's exact try command
  (`scripts/try <main|PR|branch>`). After verified merge, run
  `worktree-cleanup --worktree <path>` then `--apply` from outside it.
- Never put real names, case numbers, account IDs, emails, credentials or
  client data in issues, PRs, comments, logs or commits.

## Review guidelines

For Codex and Claude when reviewing pull requests:

- Report real problems only: bugs, security issues, data loss, private data
  in the diff, or tests that break the rule for the issue's `Proof:` type
  (new-issue defines each; no `Proof:` line means `tests`). Never ask for
  tests of heavily mocked ops/CI scripts, doc wording, static config strings
  or per-AC permutations an existing behavioural test covers, and follow the
  repo's `Testing policy` under `## This repo` when present. Report each as
  a blocker or should with a citation: a criterion id, a repo file and the
  rule's words, or a command.
- Any real name, case number, account ID, email address, credential or
  client data in the diff is a blocking (P0) finding.
- Check the change against the linked issue's acceptance criteria.
<!-- agent-workflow:end -->

## This repo

- Live checkout: none
- Tracker: Linear team FLO, project "DCC"
- Visual work: Use the [illustrated opening](docs/art-direction.md#opening-visual-benchmark) as the quality benchmark. Compare new art side by side at gameplay scale before recommending integration.
- For asset work, follow [when to use Colab](docs/prop-pipeline.md#when-to-use-colab). Consider it for constrained motion and GPU simulations. Keep gameplay, final bakes and verification local. Confirm the approved credit limit before a paid run.
- Fast check: `scripts/check` with a C++20 compiler. Run `scripts/mac --test` for the packaged Mac smoke test when gameplay changes.
- Risky paths: `.github/`
- PC: none. Issues say `Needs PC: no`.
- Try: `scripts/today` lists merged and open work. `scripts/try <main|PR|branch>` checks out and builds that revision on SamsungDev, then opens the offline game.
