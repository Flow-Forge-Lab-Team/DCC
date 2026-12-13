# Repository inputs

Use this reference when the repository has `.agent/issue-profile.json` or the
work needs workstation-only inputs. The active issue format and execution rules
come from the repository's instructions and the canonical `new-issue` and
`start-work` skills. This companion does not install the historical writer or
runner.

Resolve bundled helpers from the installed `workstation-sync/scripts/`
directory. Keep the bundle together when copying it. Do not substitute a helper
from another checkout during a run.

## Profile and host

Run `repo_profile.py show --repo <checkout>` with the available Python 3
interpreter. A missing optional profile returns `{}`. Malformed JSON, non-UTF-8,
unknown keys, invalid values and escaping marker paths fail with exit 2; stop
and report that error rather than treating it as an empty profile.

In a bootstrap command, use `{main}` as a standalone argument (bare,
single-quoted or double-quoted). The helper supplies host-shell quoting.
Embedded forms such as `"prefix{main}"` fail as invalid profiles; pass a separate
argument instead. On Windows, main paths containing `%`, `!` or quotes are
refused to prevent cmd expansion. Commands without the placeholder are unchanged.

Supported optional keys:

| Key                   | Use                                                                                |
| --------------------- | ---------------------------------------------------------------------------------- |
| `contract`            | Repository-specific issue contract path; read it with the repository instructions. |
| `workstation_markers` | Nonempty list of relative paths present only in the workstation's main checkout.   |
| `bootstrap`           | Repository-provided setup command; `{main}` refers to its main checkout.           |
| `identifier_gate`     | Repository-provided check required before commits where those instructions apply.  |

Run `repo_profile.py host --repo <checkout>` before a workstation-only action.
The helper inspects the main checkout even when called from a linked worktree:
all markers present means `workstation`, a missing marker means
`off-workstation`, and no marker declaration means `unknown`. Unknown does not
authorize private-input or live workstation operations. Ordinary portable work
continues under its existing repository rules; obtain missing machine evidence
when it is needed, rather than guessing that this is the workstation.

Do not create marker files merely to pass host detection. Markers are
machine-local inputs, not deployment output or evidence of a successful check.

## Planning and execution

Read the repository's `AGENTS.md`, `README.md`, optional profile/custom contract
and `.agent/ci.yaml` where present (legacy `.agent/flow.yaml` only before
CI-input migration). Respect its tracker, risky paths, setup and
check commands. A custom contract is an input to the selected planner; absence
does not switch planning to the archived flow-v1 default.

Run setup only in the dedicated issue/check worktree when that command and host
are authorized by the repository. Do not execute an identifier gate against
missing private data and then record a synthetic substitute as the real check.
Use synthetic examples for portable implementation; report the actual machine
check as pending where its inputs are unavailable.

Required PC checks retain the canonical pre-merge gate: record pass/fail on the
current PR head using `start-work pc-check`. Historical personal post-merge
verification rows remain visible debt; this input guide does not authorize
creating new post-merge deferrals.

## Local validation input

Installing this explicit-only companion does not register a checkout, create
workstation markers or activate advancement. Before opting in, obtain the
repository's approved local validation command. Set `ci.full_local` in
`.agent/ci.yaml` to a single-line shell command:

```yaml
ci:
  full_local: scripts/check
```

Repo sync migrates only `ci.full_local` and `ci.full_checks` from the legacy
executor profile into this file while archiving/removing `.agent/flow.yaml` in
the same PR. Other CI policies, risk and model settings are not carried forward.
Conflicting existing CI inputs stop migration for explicit reconciliation;
sync never overwrites an approved command silently.

The helper reads `.agent/ci.yaml` first. Only when that file is absent does it
read `.agent/flow.yaml` for unmigrated repositories. An empty or unsupported new
source stays blocked; it never falls back to a stale legacy command. A scalar
`ci.full_checks` command remains a fallback within the chosen source; a YAML
list of GitHub check names is metadata and cannot substitute for local
validation. Block scalars (`|`, `>`, and their variants), multiline values and
collections are unsupported and fail closed. Quoted command text supports
JSON-style double-quote escapes and YAML single quotes. Missing local
validation stays blocked until the repository supplies its approved command.

## Provenance

Ported profile semantics and regression fixtures come from personal main
`adceccdebf3d3a6a52ae4b2036c91937454a6938`, specifically
`scripts/repo_profile.py` and `skills/issue-write/repo-inputs.md`.
The former default contract is retained at
`archive/personal-agent-skills/issue-contract.md` in the canonical repository
as historical source, not a fallback issue template.

See `archive/docs/agent-skills-workstation-capabilities.md` in the canonical repository
for the approved destinations and rollout boundaries. Actual machine cutover
and verification remain separate from source publication.
