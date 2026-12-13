# Placement, profiles and GitHub claims

Read active repo and workstation placement rules before local discovery or
creation. Resolve the repo from the verified GitHub origin, never the folder
basename or inherited GH_REPO. Preserve existing checkout and operational-data locations;
if ownership, role or placement conflicts, preserve and stop before moving it.

Reuse a harness-provided worktree and create the issue branch there. Otherwise
fetch origin and use `git worktree add <dev-root>/.worktrees/<repo>/<branch> -b
<key>-<slug> origin/<default>` (one shell command). The Mac dev root is
`~/dev`; the PC dev root is `%USERPROFILE%\dev`. Retained outputs use
`<dev-root>/.artifacts/<repo>/<task>/<run-id>`. Disposable scratch is task-specific
OS temp subject to active workstation storage rules. Keep large disposable
Mac output under the mounted SamsungDev scratch root specified by AGENTS.md.
Reuse an owned, compatible worktree on continuation; retain unrelated or dirty
paths and closed, unmerged PR work. Cleanup goes through worktree-cleanup.

Locate the installed sibling `workstation-sync/scripts/` bundle. With an
available Python 3 interpreter, validate `.agent/issue-profile.json` when
present: `python <bundle>/repo_profile.py show --repo <checkout>`. Read its
validation/host settings and `workstation-sync/references/repo-inputs.md`.
Invalid profiles or missing required helpers stop work; absent profiles keep
repo defaults. The historical issue contract is reference only.

## GitHub Issues only

Derive explicit owner/name from origin. Detect host with
`python <bundle>/repo_profile.py host --repo <checkout>`; unknown is
off-workstation until real marker evidence proves otherwise. Acquire:

```text
python <bundle>/issue_claim.py claim --repo <owner/name> --issue <n> --host <host> --session "<harness> <model>"
```

Save the run id and proceed only on exit 0. Exit 3 is held elsewhere: stop;
override requires explicit authorization, even for stale claims. Linear has
no claim adapter and never invokes this helper.

On every terminal exit release only this run:

```text
python <bundle>/issue_claim.py release --repo <owner/name> --issue <n> --run <run-id> --reason "<reason>"
```

Use merged after verified merge, review waiting for pending reviews, retryable
for transient errors, and paused for stuck/PC actions with the appropriate
label visible. Report failed release with the run id. Continuation claims anew.
