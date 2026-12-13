#!/usr/bin/env python3
"""Publish the shared gate decision; execute only from trusted workflow checkout."""
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import subprocess
import sys
import tarfile
import tempfile


def gh(*args):
    res = subprocess.run(['gh', *args], capture_output=True, text=True)
    if res.returncode != 0:
        raise subprocess.CalledProcessError(res.returncode, ['gh', *args], res.stdout, res.stderr)
    return res.stdout.strip()


def publisher(repo, sha):
    """Append only what changed; periodic refresh must not exhaust statuses.

    A status is posted when its state changes. A pending review-gate status
    is also posted when its description, the gate's reason, changes."""
    # /statuses lists every status newest first and names its creator. The
    # combined /status payload has no creator, so in Actions it matched nothing
    # and every refresh reposted pending and then its result.
    pages = json.loads(gh('api', '--paginate', '--slurp',
                          f'repos/{repo}/commits/{sha}/statuses?per_page=100'))
    latest, seen = {}, set()
    actions = os.environ.get('GITHUB_ACTIONS') == 'true'
    for page in pages:
        for item in page:
            if item['context'] in seen:
                continue
            seen.add(item['context'])
            # A Mac proof cannot satisfy an Actions-bound required context. In
            # Actions a context is known only when its newest status is our own,
            # so another publisher's status never suppresses ours.
            if actions and (item.get('creator') or {}).get('login') != 'github-actions[bot]':
                continue
            latest[item['context']] = (item['state'], item.get('description') or '')

    def publish(context, state, description, initialize=False):
        description = description[:140]
        if context in latest:
            shown_state, shown = latest[context]
            waiting = (context, state) == ('review-gate', 'pending') and shown != description
            if initialize or (shown_state == state and not waiting):
                return
        gh('api', '-X', 'POST', f'repos/{repo}/statuses/{sha}', '-f', f'context={context}',
           '-f', f'state={state}', '-f', f'description={description}')
        latest[context] = (state, description)
    return publish


def skill_copies(root, required=False):
    manifest = root / '.agent/skill-sync.json'
    if not manifest.exists():
        if required:
            raise ValueError('removed skill sync manifest')
        return []  # Canonical library has no installed copies.
    data = json.loads(manifest.read_text())
    if not isinstance(data, dict) or data.get('version') != 1 or not isinstance(data.get('files'), dict):
        raise ValueError('invalid skill sync manifest')
    errors = []
    for rel, digest in data['files'].items():
        path = root / rel
        if Path(rel).is_absolute() or '..' in Path(rel).parts or not path.resolve().is_relative_to(root.resolve()):
            raise ValueError('unsafe manifest path')
        if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            errors.append(rel)
    return errors


def norm_path(path):
    """Normalize a repo-relative POSIX path without stripping leading dots on dotfiles."""
    text = PurePosixPath(path).as_posix()
    while text.startswith('./'):
        text = text[2:]
    return text


def manifest_at(repo, ref=None):
    """Return (state, data) for .agent/skill-sync.json on GitHub: ok, missing, invalid, or error."""
    args = ['api', '-X', 'GET', '-H', 'Accept: application/vnd.github.raw',
            f'repos/{repo}/contents/.agent/skill-sync.json']
    if ref:
        args += ['-f', f'ref={ref}']
    try:
        text = gh(*args)
    except subprocess.CalledProcessError as exc:
        return ('missing', None) if '(HTTP 404)' in (exc.stderr or '') else ('error', None)
    try:
        data = json.loads(text)
    except ValueError:
        return 'invalid', None
    if not isinstance(data, dict) or data.get('version') != 1 or not isinstance(data.get('files'), dict):
        return 'invalid', None
    root = Path('.').resolve()
    for rel in data['files']:
        if Path(rel).is_absolute() or '..' in Path(rel).parts or not (root / rel).resolve().is_relative_to(root):
            return 'invalid', None
    return 'ok', data


def skip_skill_tarball(repo, number, pr):
    """Return (skip, required) verifying manifests against GitHub default branch and merge base."""
    default_state, default_data = manifest_at(repo)
    required = default_state != 'missing' or Path('.agent/skill-sync.json').exists()
    if default_state in ('error', 'invalid'):
        return False, True
    try:
        base_sha = (pr.get('base') or {}).get('sha')
        if not base_sha:
            return False, required
        cmp_data = json.loads(gh('api', f'repos/{repo}/compare/{base_sha}...{pr["head"]["sha"]}'))
        merge_base = cmp_data['merge_base_commit']['sha']
        base_state, base_data = manifest_at(repo, ref=merge_base)
        if base_state in ('error', 'invalid'):
            return False, required
        changed = pr.get('changed_files')
        if not isinstance(changed, int) or changed < 0 or changed > 300:
            return False, required
        if changed == 0 and default_state == 'missing' and base_state == 'missing':
            latest = json.loads(gh('api', f'repos/{repo}/pulls/{number}'))
            return latest.get('head', {}).get('sha') == pr['head']['sha'], False
        pages = json.loads(gh('api', '--paginate', '--slurp', f'repos/{repo}/pulls/{number}/files?per_page=100'))
        files = [item for page in pages for item in page]
        if len(files) != changed:
            return False, required
        watched = {'.agent/skill-sync.json'}
        for data in (d for d in (default_data, base_data) if d):
            watched.update(norm_path(rel) for rel in data['files'])
        only_manifest = default_state == 'missing' and base_state == 'missing'
        for item in files:
            for key in ('filename', 'previous_filename'):
                path = item.get(key)
                if not path:
                    continue
                norm = norm_path(path)
                if only_manifest:
                    if norm == '.agent/skill-sync.json':
                        return False, True
                elif norm in watched or norm.startswith(('.agents/skills/', '.claude/skills/', '.devin/skills/')):
                    return False, required
        latest = json.loads(gh('api', f'repos/{repo}/pulls/{number}'))
        return latest.get('head', {}).get('sha') == pr['head']['sha'], required
    except (subprocess.CalledProcessError, ValueError, KeyError, TypeError, OSError):
        return False, required


def refresh(repo, number):
    """Refresh one PR; leave no success behind when evidence cannot be read."""
    pr = json.loads(gh('api', f'repos/{repo}/pulls/{number}'))
    if pr['state'] != 'open':
        return True
    sha = pr['head']['sha']
    status = publisher(repo, sha)
    status('review-gate', 'pending', 'Evaluating current head', initialize=True)
    status('skill-copies', 'pending', 'Checking current head copies', initialize=True)
    skip, required = skip_skill_tarball(repo, number, pr)
    if skip:
        status('skill-copies', 'success', '0 mismatched skill copies')
    else:
        try:
            # Download files as data only. Never execute PR code with this token.
            with tempfile.TemporaryDirectory() as tmp:
                archive = Path(tmp) / 'head.tar'
                with archive.open('wb') as out:
                    subprocess.run(['gh', 'api', f'repos/{repo}/tarball/{sha}'], stdout=out, check=True)
                tree = Path(tmp) / 'tree'
                tree.mkdir()
                with tarfile.open(archive) as tar:
                    tar.extractall(tree, filter='data')
                try:
                    # Trusted default branch determines whether deleting the manifest is allowed.
                    errors = skill_copies(next(tree.iterdir()), required=required)
                    status('skill-copies', 'failure' if errors else 'success',
                           f'{len(errors)} mismatched skill copies')
                except (ValueError, OSError, StopIteration):
                    status('skill-copies', 'failure', 'Invalid skill sync manifest')
        except tarfile.TarError:
            status('skill-copies', 'failure', 'Unsafe or invalid PR archive')
            status('review-gate', 'failure', 'Unsafe or invalid PR archive')
            return False
        except (subprocess.CalledProcessError, OSError):
            status('skill-copies', 'pending', 'Unable to read PR files')
            status('review-gate', 'pending', 'Unable to read PR files')
            return False
    try:
        result = subprocess.check_output(['bash', str(Path(__file__).with_name('review-gate.sh')),
                                          '--repo', repo, str(number), 'status'], text=True).strip()
        state, evaluated, reason = result.split('|')
        if not evaluated:
            status('review-gate', 'pending', 'Unable to read complete gate evidence')
            return False
        if evaluated != sha:
            return True  # Concurrent push: a later event evaluates that head.
        status('review-gate', state, reason)
        return reason != 'gh-error'
    except (subprocess.CalledProcessError, ValueError, OSError):
        status('review-gate', 'pending', 'Unable to read complete gate evidence')
        return False


def main():
    repo = os.environ['GITHUB_REPOSITORY']
    event = json.loads(Path(os.environ['GITHUB_EVENT_PATH']).read_text())
    number = (event.get('pull_request', {}).get('number') or event.get('number') or
              event.get('issue', {}).get('number'))
    if 'issue' in event and 'pull_request' not in event['issue']:
        return 0
    requested = str((event.get('inputs') or {}).get('pr') or '').strip()
    if requested:
        # workflow_dispatch input from `review-gate.sh resolve`: one PR only.
        if not requested.isdigit() or int(requested) < 1:
            print(f'Invalid pr input: {requested[:40]!r}', file=sys.stderr)
            return 1
        number = number or int(requested)
    if number:
        numbers = [number]
    else:
        sha = event.get('check_suite', {}).get('head_sha') or event.get('workflow_run', {}).get('head_sha')
        prs = json.loads(gh('api', '--paginate', '--slurp', f'repos/{repo}/pulls?state=open&per_page=100'))
        numbers = [p['number'] for page in prs for p in page if sha is None or p['head']['sha'] == sha]
    failed = False
    for number in numbers:
        try:
            ok = refresh(repo, number)
        except (subprocess.CalledProcessError, ValueError, OSError, tarfile.TarError, KeyError, TypeError):
            # A PR/API failure must not starve the rest of a scheduled batch.
            ok = False
        if not ok:
            print(f'Unable to complete refresh for PR {number}', file=sys.stderr)
            failed = True
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
