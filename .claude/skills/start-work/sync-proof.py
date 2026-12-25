#!/usr/bin/env python3
"""Prove an entire PR tree is exactly a generated sync from canonical main.

Runs only trusted default-branch code. Never imports or runs target PR code.
Exit 1 means ordinary review is required (including unavailable proof).
"""
import importlib.machinery
import importlib.util
import json
import subprocess
import sys
import tempfile
from pathlib import Path

SOURCE = 'Flow-Forge-Lab-Team/agent-skills'
INITIAL_DEPTH = 2
DEEPEN_STEPS = (8, 32, 128, 512)


def run(*args, cwd=None):
    return subprocess.check_output(args, cwd=cwd, text=True, stderr=subprocess.PIPE).strip()


def configure_git_auth(root):
    # gh clone authenticates its own fetch, but later git operations (including
    # lazy blob downloads) need a helper on clean Actions runners. Keep both
    # the helper and its inherited-helper reset inside this disposable clone.
    run('git', 'config', '--local', '--replace-all', 'credential.helper', '', cwd=root)
    run('git', 'config', '--local', '--add', 'credential.helper', '!gh auth git-credential', cwd=root)


def load_sync(lib):
    loader = importlib.machinery.SourceFileLoader('canonical_sync', str(lib / 'scripts/sync-repos'))
    spec = importlib.util.spec_from_loader(loader.name, loader)
    module = importlib.util.module_from_spec(spec)
    loader.exec_module(module)
    return module


def exact_merge_base(root, base_sha, head_sha, shallow):
    try:
        bases = run('git', 'merge-base', '--all', base_sha, head_sha, cwd=root).splitlines()
    except subprocess.CalledProcessError:
        return None
    if not bases:
        return None
    shallow_commits = set(shallow.read_text().split()) if shallow.is_file() else set()
    if shallow_commits:
        if len(bases) > 1:
            return None
        above = set(run('git', 'rev-list', base_sha, head_sha, '--not', bases[0], cwd=root).splitlines())
        if not shallow_commits.isdisjoint(above):
            return None
    return run('git', 'merge-base', base_sha, head_sha, cwd=root)


def fetch_target(remote, root, base_sha, head_sha):
    root = Path(root)
    run('git', 'init', '-q', str(root))
    run('git', 'remote', 'add', 'origin', str(remote), cwd=root)
    configure_git_auth(root)
    refs = list(dict.fromkeys((base_sha, head_sha)))
    run('git', 'fetch', '--no-tags', f'--depth={INITIAL_DEPTH}', 'origin', *refs, cwd=root)
    shallow = root / '.git/shallow'
    base = exact_merge_base(root, base_sha, head_sha, shallow)
    if base is not None:
        return base
    for step in DEEPEN_STEPS:
        before = shallow.read_bytes() if shallow.is_file() else b''
        if not before:
            break
        run('git', 'fetch', '--no-tags', f'--deepen={step}', 'origin', *refs, cwd=root)
        base = exact_merge_base(root, base_sha, head_sha, shallow)
        if base is not None:
            return base
        after = shallow.read_bytes() if shallow.is_file() else b''
        if after == before:
            break
    else:
        if shallow.is_file() and shallow.read_bytes():
            run('git', 'fetch', '--no-tags', '--unshallow', 'origin', *refs, cwd=root)
            base = exact_merge_base(root, base_sha, head_sha, shallow)
            if base is not None:
                return base
    run('git', 'merge-base', base_sha, head_sha, cwd=root)
    raise ValueError('shallow history hides possible merge base')


def prove(root, lib, entry, base, head):
    """Rebuild from the PR's merge base; compare bytes, paths and git modes."""
    sync = load_sync(lib)
    run('git', 'checkout', '--detach', '--force', base, cwd=root)
    writes, notes = sync.plan_repo(root, entry, lib)
    if notes or not writes:
        return False
    sync.apply_writes(root, writes)
    sync.stage_plan(root, writes)
    return run('git', 'write-tree', cwd=root) == run('git', 'rev-parse', head + '^{tree}', cwd=root)


def main():
    repo, pr, expected_head = sys.argv[1:]
    view = json.loads(run('gh', 'api', 'repos/' + repo + '/pulls/' + pr))
    if (view['head']['sha'] != expected_head or view['head']['ref'] != 'agent-skills-sync'
            or view['head']['repo']['full_name'].lower() != repo.lower()):
        return 1
    with tempfile.TemporaryDirectory(prefix='sync-proof-') as tmp:
        lib, root = Path(tmp) / 'source', Path(tmp) / 'target'
        run('gh', 'repo', 'clone', SOURCE, str(lib), '--', '--branch', 'main', '--depth', '1')
        sync = load_sync(lib)
        entries = sync.parse_manifest((lib / 'repos.yaml').read_text())
        entry = next((e for e in entries if e['repo'].lower() == repo.lower()), None)
        if repo.lower() == SOURCE.lower():
            entry = {'repo': SOURCE}
        if entry is None:
            return 1
        base = fetch_target('https://github.com/' + repo + '.git', root, view['base']['sha'], expected_head)
        return 0 if prove(root, lib, entry, base, expected_head) else 1


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError):
        sys.exit(1)
