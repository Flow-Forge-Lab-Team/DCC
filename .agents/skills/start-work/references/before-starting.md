# Before starting

First: an issue whose Current handoff is `planning` for the `owner` waits for
the owner's answer. Do not start it or change its handoff; report it.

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

## On an overlap or a blocker

On an overlap do not start, nor while a blocker is not Done, closed, cancelled
or a duplicate: set the Current handoff to `waiting`, the other issue as the
reason, and report it.

## Sharing a file

Two issues that share a file but no unit both go ahead; whichever merges
second rebases onto `origin/main` if it conflicts. A conflict where both issues only added new
units side by side is resolved by keeping both. A conflict inside a unit the
other issue's Notes name means the Notes were wrong: stop, set the Current
handoff to `waiting` with the other issue as the reason, and resume from
`origin/main` after that issue merges. Never resolve another issue's unit by
guesswork. Never merge the generated skill copies by hand: on a conflict in
them, regenerate them from the resolved sources (here with
`scripts/sync-devin-skills.sh`) and stage them before the rebase continues,
and regenerate them again after every rebase, committing what changes.

## Choosing the builder

A session that chooses the builder for an issue, whether a coordinator, a
thread launcher or a bot, runs `python3 <path>/council builder --lines <n>`
from this bundle, with `<n>` the issue's estimated changed lines, and starts
what it prints. It prints the first line of the seat table's order that can
build on this machine and why each line before it cannot. With no line left it
exits 3: set the Current handoff to `waiting` with its output as the reason.
