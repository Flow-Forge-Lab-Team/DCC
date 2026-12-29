# DCC

Undercast is a Mac-first Unreal Engine game. See README.md and M0.md.

<!-- agent-workflow:begin (synced from Flow-Forge-Lab-Team/agent-skills template/AGENTS.md; edit it there) -->
## Agent workflow

`new-issue` writes issues; `start-work` executes them through a local merge.

- When asked to ship multiple issues or clear a backlog, use start-work's
  backlog procedure. Delegate independent work in parallel within capacity,
  refill slots as they free up and keep going until the requested scope is
  shipped or blocked. A stop for an owner decision applies only to affected work.
- **Issue first (default):** before editing files for a feature, fix or
  refactor that names no issue or PR, file one in this repo's tracker
  (`Tracker:` below) with `new-issue` and execute it via `start-work`. Skip
  only when the user opts out ("no issue", "skip issue", scratch exploration).
- Issues declare Goal, ACs, `Proof: tests | refactor | none`, `Needs PC:`, and
  `Risk: high (<why>)` when applicable. Move Linear work to In Progress; use
  branch `<key>-<slug>` and PR title `<key>: <summary>` (every key for a
  planned `Bundle:`; never bundle `Risk: high` with unrelated work). One
  issue or planned bundle per branch and PR, in the harness's worktree or
  `<dev-root>/.worktrees/<repo>/<branch>`.
- Nothing runs on GitHub Actions: verify locally. Prove per `Proof:` (under
  `tests`: runtime behaviour, regressions, security or privacy boundaries,
  not mocked ops scripts, wording or static config), run the fast check and
  self-check every AC and caller of changed code before pushing. After a fix
  for a council finding, rerun only the tests that cover the fix. Never run a
  check again on code that passed, nor after a rebase that left the patch
  unchanged. By default run `Full check:` once before readiness for high
  risk only, skipping it where the shared `main-check` tests main after merge.
  In explicit `start-work pre-release` mode keep incomplete work on the
  batch branch. At every risk level, even with `main-check`, require a full
  suite pass on the final integrated candidate before marking any PR ready.
  Keep drafts blocked if verification is missing, stale or failed.
- Push Commit 1, open a draft PR (issue link, `Model:`, `Proof:`,
  `Needs PC:`, `Risk: high` when it applies), then hold a council
  with start-work's `council round`. The council is the review; never wait
  for or request a GitHub review, and treat Codex comments as advice.
- Fix real findings in one commit per round. Paste `council pass` output
  into the PR body, run `gh pr ready <n>`, then
  `bash <path>/review-gate.sh <n> land <head-sha>`: it verifies the gate
  locally and squash-merges that exact head. After a push to a passed PR,
  run `council round --since <passed-head>` and pass again. After
  round 3 run `council round --since <last-reviewed-head> --ledger <file>`
  again; only if `council` says to follow the stuck rule, or a fix needs a
  scope or product decision, add `needs-greg`, explain what's stuck, notify
  and stop.
- High risk means secrets, payments, live client data, production deploy
  config or destructive migrations: declare it. The gate adds it for paths in
  `.risk-paths.json`; without that file, declare the risky paths named here.
- For PC yes or manual, run `review-gate.sh <n> pc-sync` before readiness and
  after each push; `needs-pc` holds until a person-posted current-head pass.
- Rebase only for real conflicts, then `council round --rebased` (an unchanged
  patch keeps its pass) and any PC check.
  Deploy promptly. After verified merge, run `worktree-cleanup --worktree
  <path>` then `--apply` from outside it; end the builder's final report
  with the repo's exact try command (`scripts/try <main|PR|branch>`).
- Never put real names, case numbers, account IDs, emails, credentials or
  client data in issues, PRs, comments, logs or commits.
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
