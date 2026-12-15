---
name: new-issue
description: "Write one issue, in Linear or GitHub, in the shape start-work expects: goal, acceptance criteria, Needs PC, and Risk: high when it applies. Use before editing code or files for any unissued feature, fix, or refactor in a workflow-enabled repo unless the user explicitly opts out (e.g. 'no issue', 'skip issue', or scratch exploration), or when asked to create, write, file, or plan an issue or ticket, or to split a plan into issues."
---

# New issue

## Inputs

Input: what the work is, in any form (a request, notes, a bug, a plan).

1. Read the repo's AGENTS.md. Linear is the default tracker unless it says
   GitHub Issues. Its "This repo" section names the team/project and risky paths. The
   "Agent workflow" block has the rules; don't repeat them in the issue.
   If `.agent/issue-profile.json` exists, validate it with an available Python 3
   interpreter and the installed sibling
   `workstation-sync/scripts/repo_profile.py show --repo <checkout>` before
   planning. Read that companion's `references/repo-inputs.md` and any declared
   repository-specific contract. Invalid inputs or a missing helper stop with
   an incomplete-input/install report. The current issue format and repository
   instructions govern; the historical default contract is not a fallback.
2. Check for a duplicate: search open issues in that tracker for the same
   outcome. If one exists, update it instead and say so.
   - Linear: linear-tools, open issues in the team or project from AGENTS.md.
   - GitHub: `gh issue list --state open --search "<words>"`.

   Then check for a unit overlap, which outcome wording misses: read enough
   code to name the files this issue will touch and the units it changes in
   each, then list the target project's open Todo and In Progress issues and
   compare the files or areas their Notes name with them. When an issue's
   Notes name no files, read them from its goal and criteria. In a GitHub
   Issues repo, compare with the repo's open issues. Units, and what counts
   as the whole file, are as start-work's
   [before-starting](../start-work/references/before-starting.md) defines
   them. A shared file with no shared unit is no overlap: give the new issue
   a `related` link to the other one (in GitHub, the Notes line alone) and
   the Notes line "Edits `<file>` alongside <issue key>; no wait.", and no
   blocking link. On an overlap update the existing one when the outcome
   is the same. With a different outcome, file the new issue only with a
   blocking link to the overlapping issue, which it waits on (step 6), and
   name that issue in the report; without that link do not file a second
   issue: stop and report the overlapping issue, so the owner or the session
   working it decides.
3. Read enough code to name the files or areas involved and to make each
   criterion checkable. Stop for the owner only when a behaviour rule is
   undecided: what the product should do in a case nobody has decided. Then
   file the issue with the owner handoff (`planning`, `owner`, `any`,
   `ready`) and the question as its `next`. Decide everything else and write the decision under Notes.
4. Write the issue in this shape:

   ```text
   Title: <outcome in a few words>

   Goal: <what changes and why it matters, 1-3 sentences>

   Acceptance criteria:
   - AC1: <a result someone can check, ideally by a test>
   - AC2: ...

   Needs PC: no | yes (<PC command> -> <pass>) | manual (<step> -> <pass>)
   Risk: high (<why>)     <- only for high risk; omit otherwise
   Proof: tests | refactor | none
   Size: exception (<why>)     <- only when planning allows it; omit otherwise
   Bundle: <KEY>, <KEY>     <- only for issues that must land in one PR; omit otherwise
   Out of scope: <what this issue leaves alone; optional>

   Notes: <files or areas it changes, links, constraints; see below>
   ```

   - Each criterion is one checkable result, not a task list. Three to
     seven is usual.
   - Notes must name the files or areas the issue will change, for any issue
     that changes the repo, since both overlap checks read them; otherwise
     Notes is optional. Name the units changed in each file, as in
     "`skills/start-work/council` (`machine_seats`, `cmd_round`)", or say
     the file only gets new units ("new tests only"). A file named alone
     counts as the whole file. A bug's Notes name the PR that introduced it,
     `Introduced by: <PR link>`, or `Introduced by: not found` after looking.
   - `Needs PC: yes` only when a check needs the PC's private data or tools.
     Name the exact command or step and what passing looks like; it becomes
     the PC handoff prompt on the PR.
   - Use `Needs PC: manual (...)` when the owner must perform the check. Both
     yes and manual require a pass on the exact PR head before auto-merge;
     manual sends a notification, not an owner merge request.
   - Add `Risk: high (<why>)` for secrets, payments, live client data,
     production deploy config, a migration that drops or rewrites data, or
     any risky path named in AGENTS.md. Its PR needs a reviewer from a
     family other than the builder's and waits until it has one; any other
     PR may pass with the one-family warning. `needs-greg` means stuck: three
     fix rounds and, for a round-3 finding the builder fixed, one
     confirmation that did not come out clean.
   - `Proof:` is required: one type, on a line of its own, not a Notes
     bullet. Reviewers judge the change's tests by it.
     - `tests`: a behaviour change or bug fix. Its new tests fail on the
       base commit, on their assertions or on a name the change itself adds,
       and pass on the head. For an app with a screen that is an end-to-end
       test; there is no separate run-the-app step. Tests cover runtime
       behaviour, bug regressions and security or privacy boundaries: not
       heavily mocked CLI, deploy or CI scripts, doc wording, static config
       strings, or a permutation per criterion that one behavioural test
       already covers.
     - `refactor`: a move or refactor. The existing suite stays green and no
       test is added.
     - `none`: skill text, docs, config or an ops runbook. No test, and no
       test that asserts wording.
   - The council refuses a change above 1,000 hand-written changed lines;
     `Size: exception (<why>)` is the one way past it, for example for
     vendoring. Write it only at planning time, on a line of its own; never
     add it later.
   - `Out of scope:` names what a reader might expect that this issue
     leaves alone. Reviewers get it with the goal and the criteria.
   - One issue is one PR, small enough to pass review in one round. Issues
     share one PR only when each declares the bundle: for issues that must
     land in one change, write `Bundle: <KEY>, <KEY>` on each of them at
     planning time, on a line of its own, listing every issue of the bundle,
     its own key included. When the keys exist only once the issues do, add
     the line to each right after creating them, before any is started;
     never add it later. The council refuses an issue file that holds more
     than one issue without it, and a bundle that changes after its council
     opened. A Risk: high issue is never bundled with unrelated work.
     Estimate the change and aim for about 400 hand-written changed lines.
     Above that, or with more than seven acceptance criteria, split it into
     issues that each ship and pass their tests alone. Also split to pull a
     risky part into its own issue. Give each split issue the tracker's
     blocking link to the issue it waits on.
   - No real names, case numbers, account IDs, emails, credentials or
     client data. Use role labels and counts.
   - End the body with a Current handoff: run start-work's `handoff.py set`
     on the draft file, as its [handoff](../start-work/references/handoff.md)
     reference describes.

5. Check the draft: save the body to a file and run start-work's council
   script, `python3 <path>/council brief --base HEAD~1 --issue <file>`
   (`--base` only has to name a commit that differs from HEAD). The brief
   it prints must show the goal, every criterion and the out-of-scope
   line. For a bundle, once each issue has its `Bundle:` line, check one
   file that holds every issue of the bundle. Exit 2 means it found no
   Goal, no AC lines or not one valid `Proof:` line, or issues that do not
   each declare the bundle: fix the draft.
6. Create it, link it to any issue it waits on, then read the body back:
   `handoff.py show` must print `"status": "valid"`.
   - Linear: use linear-tools (GraphQL), in the team and project
     from AGENTS.md, status Todo (or Backlog when it isn't ready). Blocking
     link: `issueRelationCreate` with `type: blocks`, `issueId` the issue
     it waits on and `relatedIssueId` the new issue; a `related` link is
     the same call with `type: related`. Read back
     `description` for `handoff.py show --payload`.
     Read the link back: the new issue's
     `inverseRelations { nodes { type issue { identifier state { type } } } }`
     must hold a `blocks` node whose `identifier` is the issue it waits on.
   - GitHub: `gh issue create --title "..." --body-file <file>`. Blocking
     link: `gh api repos/{owner}/{repo}/issues/<n>/dependencies/blocked_by
     -F issue_id=<id>`, where `<id>` is the `id`, not the number, of the
     issue it waits on (`gh api repos/{owner}/{repo}/issues/<m> --jq .id`).
     Read back: `gh issue view <n> --json body | python3 <path>/handoff.py
     show - --payload`.
     Read the link back: `gh api repos/{owner}/{repo}/issues/<n>/dependencies/blocked_by
     --jq '.[] | [.html_url, .state] | @tsv'` must list the issue it waits on.
   - A blocking link that does not read back is not saved: write it once
     more and read it back again. If it is still missing, the issue already
     exists: never delete or close it. Set its Current handoff to `planning`,
     `owner`, `any`, `ready`, with a `next` that names the issue it must wait
     on, and report both issues and that the link is missing.
7. Report the issue key or link. Don't start the work unless asked; then
   use `start-work`.
