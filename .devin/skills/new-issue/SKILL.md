---
name: new-issue
description: "Write one issue, in Linear or GitHub, in the shape start-work expects: goal, acceptance criteria, Needs PC, and Risk: high when it applies. Use before editing code or files for any unissued feature, fix, or refactor in a workflow-enabled repo unless the user explicitly opts out (e.g. 'no issue', 'skip issue', or scratch exploration), or when asked to create, write, file, or plan an issue or ticket, or to split a plan into issues."
---

# New issue

1. Read AGENTS.md: "This repo" names the tracker (Linear by default), team,
   project and risky paths.
   If `.agent/issue-profile.json` exists, validate it with an available Python 3
   interpreter and the installed sibling
   `workstation-sync/scripts/repo_profile.py show --repo <checkout>` before
   planning; stop if it is invalid.
2. If an open issue has the same outcome, update it instead and say so.
3. Read enough code to name each file and unit the issue changes and to make each
   criterion checkable. Record decisions under Notes; only undecided product
   behaviour goes to the owner, as `--question`.
   By default, plan one independently tested PR of about 400 hand-written
   changed lines per issue. Split off risky work.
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
   Out of scope: <what this issue leaves alone; optional>

   Notes:
   - Files: `<path>` (`<unit>`, `<unit>`), `<path>` (new tests only)
   - <decisions, links, constraints>
   ```

   - Needs PC: `yes` only for the PC's private data or tools; `manual` when the
     owner checks.
   - Risk: high means secrets, payments, live client data, production deploy
     config, destructive migrations, or a risky path AGENTS.md names. Anything
     else is normal risk: omit the line. High: "rotates the payments secret",
     "destructive migration drops a column". Normal: "saves a note", "lists
     items".
   - Proof: `tests` for behaviour and bug fixes, end-to-end for an app with a
     screen; `refactor` when the existing suite proves it; `none` for docs, skill
     text, config and runbooks.
   - Size: over 1,000 lines, excluding deleted files, that cannot be split
     or need integrated verification in a planned pre-release bundle.
   - Files: a path without [units](../start-work/references/before-starting.md#file-overlap)
     means the whole file. `Files: none` when no repo changes.
   - A bug's Notes name the PR that introduced it,
     `Introduced by: <PR link>`, or `Introduced by: not found`.
   - No real names, case numbers, account IDs, emails, credentials or
     client data. Use role labels and counts.

5. From the repo root, with `<tracker>` as `--team <KEY> --project "<name>"` or
   `--github <owner/name>`:

   ```bash
   python3 <path>/scripts/issue.py check <file>
   python3 <path>/scripts/issue.py overlaps <file> <tracker>
   python3 <path>/scripts/issue.py create <file> <tracker> [--blocked-by <KEY>] [--related <KEY>] [--question "<text>"]
   ```

   - If an issue `overlaps` lists has the same outcome, update that one instead.
     Compare any it could not. Add the Notes lines it prints and pass its
     flags to `create`, plus `--blocked-by` for anything else this waits on.
   - When `create` exits 3 the issue exists: leave it open and report what it names.
   - Without a Linear key, save the project's Todo and In Progress issues through
     the connector for `overlaps --issues <json>`, then create, link and read back
     what `create --dry-run` prints.
   - Bundle issues that must land together or belong to an explicit
     [pre-release batch](../start-work/references/backlog.md#pre-release).
     For that mode, plan larger compatible bundles and declare the size
     exception up front for integrated verification. Keep the same proof
     type in a bundle. Never group risky work with unrelated changes.
     Create them, add `Bundle: <KEY>, <KEY>` with every key to each before
     any starts, then `check` one file that holds them all.
6. Report the issue link. Don't start the work unless asked; then
   use `start-work`.
