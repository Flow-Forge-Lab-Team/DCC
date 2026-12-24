# Before starting

First: an issue whose Current handoff has `actor` `owner`, or whose PR has
`needs-greg`, waits for the owner. Until the owner answers, do not start it,
continue it or change its handoff; report it.

## File overlap

Before starting, list the same project's other In Progress issues and compare
the files their Notes name with this issue's; when an issue's Notes name no
files, read them from its goal and criteria. A shared file is not yet an
overlap: compare the units the two issues' Notes name for it. They overlap
when both change one unit, both add a unit of the same name, or either one
changes the whole file. In a GitHub Issues repo, compare with the other open
issues that have an open PR or an open claim. Claims are issue comments; this
prints an issue's holder and open claims, from the bundle
[placement](placement.md) names:
`python <bundle>/issue_claim.py status --repo <owner/name> --issue <n>`

An issue that waits for the owner, as above, holds no units, so leave it out.

A unit is the smallest part of a file that Notes can name:

- in code, a function, a class, a method (such as `Work.target`) or the
  module docstring;
- in Markdown, a heading section;
- in a test file, one test function or one helper; shared helpers and
  `setUp` are units too.

A unit overlaps the units inside it: a class its methods, a section its
subsections.

These count as the whole file, which overlaps every other issue on that file:
a change to a data or table file, to a hold file such as `sync-hold`, to a
top-level constant or to the imports, and any change Notes do not name by
unit. A Notes entry that names only a file, or a part no unit matches (such
as "the record"), means the whole file. "New tests only" or "new units only"
means the issue adds units and changes none.

Generated copies (`.agents/skills/` and the other copies
`scripts/sync-devin-skills.sh` writes) and the step that regenerates them
never count as an overlap.

## Blocking links

Read this issue's blocking links too.

- In Linear, read the issue's
  `inverseRelations { nodes { type issue { identifier state { type } } } }`;
  one of `type` `blocks` holds unless its state type is `completed`, `canceled`
  or `duplicate`.
- In a GitHub Issues repo an `open` issue from this list holds:
  `gh api repos/{owner}/{repo}/issues/<n>/dependencies/blocked_by --jq '.[] | [.html_url, .state] | @tsv'`

A link holds only when this issue needs the other one's result, or the answer it
waits for; that need holds without a link too. `new-issue` also links issues
that only overlap: for those, the overlap check above decides.

## On an overlap or a blocker

On an overlap do not start, nor while a blocker holds: set the Current handoff
to `waiting`, the other issue as the reason, and report it.

## Sharing a file

Two issues that share a file but no unit both go ahead, and so do two that share
a unit when one started while the other waited for the owner. Whichever merges
second rebases onto `origin/main` if it conflicts. A unit both changed is a
conflict even when Git merges it cleanly. Compare your units with what merged
since your branch started before `gh pr ready` and before `needs-greg` comes
off, since `daily-sweep` can land the PR from then on. `land` compares them too,
again right before it merges, and holds such a PR with `shared-units`, naming
each file and unit: rebase as below, then hold `council round --rebased`, run
`council pass` and `land` the new head. No label or flag skips the hold. A
conflict where both issues only added new units side by side is resolved by keeping both. In a unit both
changed, never guess: take `origin/main`'s version and make this issue's change
on it again. If the two cannot both hold, that is a product decision: follow the
[stuck rule](council.md#5-pass). Never merge the generated skill copies by hand:
on a conflict in them, regenerate them from the resolved sources (here with
`scripts/sync-devin-skills.sh`) and stage them before the rebase continues,
and regenerate them again after every rebase, committing what changes.

## Choosing the builder

A session that chooses the builder for an issue, whether a coordinator, a
thread launcher or a bot, runs `python3 <path>/council builder --lines <n>`
from this bundle, with `<n>` the issue's estimated changed lines, and starts
what it prints. It prints the first line of the seat table's order that can
build on this machine and why each line before it cannot. With no line left it
exits 3: set the Current handoff to `waiting` with its output as the reason.
