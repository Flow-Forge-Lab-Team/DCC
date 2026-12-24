# Current handoff

Every issue description carries one `Current handoff` section: the recorded
next step, who takes it and where it must run. The dashboard reads it. The
contract is `contracts/handoff-v1.schema.json` in
flowforgelab/pc-project-tracker. A handoff records an instruction only; it
never authorizes a merge, starts a session or proves a process is running.
Review, PC and gate evidence still decide everything they decided before.

## Fields

| Key | Values |
|---|---|
| `step` | `planning`, `implementation`, `review`, `pc-check`, `merge`, `other` |
| `next` | the next action, one line of plain words |
| `actor` | `agent`, `owner`, `external` |
| `execution` | `any`, `local-pc`, `named` (plus `target`), `none` |
| `state` | `ready`, `in-progress`, `waiting`, `blocked` (both need `reason`) |
| `pr`, `head` | required for `review`, `pc-check`, `merge`: PR URL and full current head SHA |
| `updated` | set by the helper |

- `ready`: the actor can act now. A known remedy is `ready` with that remedy
  as `next`, even while the issue's own status says Blocked.
- `in-progress`: this session is doing it now. Replace it before you stop.
- `waiting`: an expected external event is pending.
- `blocked`: a known obstacle prevents `next` and nobody can remove it now.
- The issue's native status (Todo, In Progress) is a separate field; set it as
  before.

## Write it

The bundled `handoff.py` writes only the handoff block and keeps the rest of
the description byte for byte. Pass every field each time.

```bash
gh issue view <n> --json body > issue.json
python3 <path>/handoff.py set issue.json --payload step=implementation \
  "next=Build AC1-AC3 with tests." actor=agent execution=any state=in-progress > body.md
gh issue edit <n> --body-file body.md
```

For Linear, read the issue's `description` with linear-tools, pass the JSON
response the same way, write the output back as `description`, and read it
back. On the read-back body, `handoff.py show` must print `"status": "valid"`.

An otherwise identical handoff leaves the body unchanged. Exit 2 means the
helper refused to edit: leave the description alone and report its message.
Only a single malformed handoff block may be replaced, with
`--replace-invalid`; quote the replaced block it prints in your report.

## When

Write it at issue creation, on start, when the next step, its actor or its
execution location changes, and before you stop or hand back. A command that
leaves the next step as it was needs no update.

| Moment | step | actor | execution | state |
|---|---|---|---|---|
| New issue, ready to build | `implementation` | `agent` | `any` | `ready` |
| New issue needs an owner decision | `planning` | `owner` | `any` | `ready` |
| Session starts building | `implementation` | `agent` | `any` | `in-progress` |
| An In Progress issue names the same unit | `implementation` | `agent` | `any` | `waiting` |
| A blocking issue is not Done or closed | `implementation` | `agent` | `any` | `waiting` |
| Findings or failed checks to fix | `review` | `agent` | `any` | `ready` |
| PC handoff posted for this head | `pc-check` | `agent` | `local-pc` | `ready` |
| `Needs PC: manual` check on this head | `pc-check` | `owner` | `local-pc` | `ready` |
| PC fail: back to the fix loop | `review` | `agent` | `any` | `ready` |
| Clean and ready; daily-sweep runs `land` | `merge` | `external` | `none` | `waiting` |
| Round 3 left findings to fix: run `council round --since <last-reviewed-head> --ledger <file>` | `review` | `agent` | `any` | `ready` |
| `needs-greg`: `council` said to follow the stuck rule, or a fix needs a scope or product decision | `review` | `owner` | `any` | `ready` |
| Blocked on access the owner can grant | the blocked step | `owner` | `any` | `ready` |

- `Needs PC: yes` on an issue is a future check. Write `pc-check` only once a
  PR head waits for that check.
- `pr` and `head` name the current head. Every push changes the head, so
  rewrite the handoff with the new head after the push.
- Use `named` with a `target` only when the step must run on one named
  machine or environment other than the PC.
- After a verified merge, leave the Current handoff as it was: the stop rule
  does not apply and nothing rewrites it, since readers already treat a closed
  issue's handoff as possibly out of date.
