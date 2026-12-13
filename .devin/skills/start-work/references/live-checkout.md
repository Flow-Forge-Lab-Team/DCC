# Advance a carried live checkout

If the PR carried uncommitted work out of a live checkout (the issue or
   PR body says so, e.g. "uncommitted in the operational checkout"), the
   run is not done at merge: the checkout still sits on the old commit
   holding uncommitted copies of now-merged code. The repo's AGENTS.md is
   expected to carry a `Live checkout:` line in "This repo" — `none`, or
   the checkout to advance; when the line is missing, ask the operator
   instead of guessing. When the
   checkout is on this machine, advance it before reporting done:
   - Confirm nothing is running from the checkout, then `git fetch`.
   - Classify every dirty or untracked path overlapping the PR by
     `git diff` against `origin/<default>` and the carried commit —
     `git add -N` the untracked ones first so the diff sees their
     content — and never byte-compare (CRLF). A path matching neither
     holds real drift: stop and ask the operator before continuing.
   - `git reset -q -- <untracked paths>` drops the intent-to-add
     entries (`stash push` refuses them), then
     `git stash push -u -- <overlapping paths>` without unrelated untracked files,
     `git merge --ff-only`, verify the merged files equal the stash,
     `git stash drop` — never `stash pop` over identical content; it
     only conflicts.

   When the checkout is on another machine, the report names the advance
   as a follow-up for the machine that has it.
