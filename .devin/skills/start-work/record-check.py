#!/usr/bin/env python3
import hashlib
import json
import os
import re
import shlex
import subprocess
import sys
import tempfile
from importlib.machinery import SourceFileLoader
from importlib.util import module_from_spec, spec_from_loader
from pathlib import Path

# The table's paths in a repo, in the order the gate looks: agent-skills keeps
# its source in skills/, other repos the synced copies.
TABLE_PATHS = ('skills/start-work/council-table.json',
               '.agents/skills/start-work/council-table.json',
               '.claude/skills/start-work/council-table.json',
               '.devin/skills/start-work/council-table.json')
# As the council script reads them (MODEL_LINE, RISK_LINE).
MODEL_LINE = re.compile(r'^[\s>*_-]*model[*_]*\s*:[*_\s]*(.*?)[*_\s]*$', re.I)
RISK_LINE = re.compile(r'^[\s>*_-]*risk[*_]*\s*:[*_\s]*high\b', re.I | re.M)
FENCE = re.compile(r'^(```|~~~)[^`]*$')


def beside(name, filename):
    loader = SourceFileLoader(name, str(Path(__file__).resolve().with_name(filename)))
    module = module_from_spec(spec_from_loader(loader.name, loader))
    loader.exec_module(module)
    return module


RISK_PATHS = beside('risk_paths', 'risk-paths.py')
GENERATED = '.generated-files.json'


class Failed(Exception):
    """GitHub could not answer: the gate reads gh-error."""


class NotCarried(Exception):
    pass


def git(*args, ok=False):
    done = subprocess.run(('git', '-c', 'core.quotePath=false', '-c', 'core.hooksPath=/dev/null') + args,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if ok:
        return done.returncode == 0
    if done.returncode:
        raise Failed('git %s: %s' % (args[0], done.stderr.decode('utf-8', 'replace').strip()))
    return done.stdout


def generated_config(tip):
    if not git('cat-file', '-e', '%s:%s' % (tip, GENERATED), ok=True):
        return {'files': [], 'command': None}
    try:
        config = json.loads(git('show', '%s:%s' % (tip, GENERATED)))
        files, command = config['files'], config['command']
        sound = set(config) == {'files', 'command'} and isinstance(files, list) and files \
            and all(isinstance(path, str) and path.strip('/') and not path.startswith(('/', './', ':')) for path in files) \
            and isinstance(command, str) and command.strip()
    except (KeyError, TypeError, ValueError):
        sound = False
    if not sound:
        raise NotCarried('%s on the default branch needs a "files" list of paths and a "command" string' % GENERATED)
    return config


def is_generated(path, config):
    return any(path == entry.rstrip('/') or path.startswith(entry.rstrip('/') + '/') for entry in config['files'])


def changed_paths(base, head):
    names = git('diff', '--name-only', '--no-renames', '--ignore-submodules=none', '-z', base, head)
    return {name.decode('utf-8', 'surrogateescape') for name in names.split(b'\0') if name}


def patch(base, head, path):
    text = git('diff', '--text', '--unified=0', '--no-renames', '--no-color', '--no-ext-diff', '--no-textconv',
               '--ignore-submodules=none', base, head, '--', ':(literal)' + path)
    return [b'@@' if line.startswith(b'@@ ') else line for line in text.split(b'\n') if not line.startswith(b'index ')]


def held(commit):
    if not git('cat-file', '-e', commit + '^{commit}', ok=True) \
            and not git('fetch', '-q', '--no-tags', 'origin', commit, ok=True):
        raise NotCarried('commit %s cannot be fetched' % commit[:9])
    return commit


def rebased_tree(old_base, old_head, new_base):
    done = subprocess.run(('git', 'merge-tree', '--write-tree', '--no-messages', '--merge-base=' + old_base,
                           new_base, old_head), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if done.returncode > 1:
        raise NotCarried('git cannot replay the rebase')
    return done.stdout.split(b'\n', 1)[0].decode()


def meets(old_head, new_head, tip, config):
    old_base, new_base = (git('merge-base', held(head), tip).decode().strip() for head in (old_head, new_head))
    old, new = ({path for path in changed_paths(base, head) if not is_generated(path, config)}
                for base, head in ((old_base, old_head), (new_base, new_head)))
    moved = changed_paths(old_base, new_base)
    differ = {path for path in changed_paths(rebased_tree(old_base, old_head, new_base), new_head)
              if not is_generated(path, config)}
    differ |= {path for path in old | new
               if patch(old_base, old_head, path) != patch(new_base, new_head, path)}
    if differ:
        raise NotCarried('the patch changed in %s' % RISK_PATHS.shown(min(differ)))
    return old_base, new_base, sorted(moved & new)


def regenerate(base, head, config, branch):
    paths = sorted(path for path in changed_paths(base, head) if is_generated(path, config))
    if not paths:
        return
    steps = ['git restore --source=%s --worktree -- %s' % (base, shlex.quote(':(literal)' + path))
             if git('ls-tree', base, '--', ':(literal)' + path) else 'rm -f -- ' + shlex.quote(path) for path in paths]
    said = 'git status --porcelain --untracked-files=all -- ' + ' '.join(
        shlex.quote(':(literal)' + path.rstrip('/')) for path in config['files'])
    left = 'left=$(%s)\nif [ -n "$left" ]; then echo "$left"; exit 1; fi' % said
    runner = beside('fast_check', 'fast-check.py')
    runner.load_config = lambda _: {'setup': '\n'.join([*steps, config['command']]), 'command': left}
    here = os.getcwd()
    with tempfile.TemporaryDirectory(prefix='carry-') as folder:
        tree = os.path.join(folder, 'tree')
        git('worktree', 'add', '-q', '--detach', tree, head)
        try:
            os.chdir(tree)
            code = runner.main(['--base', base, '--branch', branch])
        finally:
            os.chdir(here)
            git('worktree', 'remove', '--force', tree, ok=True)
    if code:
        raise NotCarried('%s names files its command does not reproduce: hand-edited or stale' % GENERATED)


def token(text):
    """Record text shown in a status: no shell, jq or status separators, short."""
    text = re.sub(r'[^a-z0-9._-]+', '-', str(text).lower()).strip('-')
    return text[:20] or 'empty'


def gh(*args):
    """gh's output, or None for HTTP 404. Any other failure raises Failed."""
    done = subprocess.run(('gh',) + args, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if done.returncode == 0:
        return done.stdout.decode('utf-8', 'replace')
    if b'(HTTP 404)' in done.stderr or b'(HTTP 422)' in done.stderr:
        return None
    raise Failed(done.stderr.decode('utf-8', 'replace'))


def file_at(repo, path, ref=None):
    """A file's text on the default branch, or at ref; None when it has none."""
    args = ['api', '-X', 'GET', '-H', 'Accept: application/vnd.github.raw', 'repos/%s/contents/%s' % (repo, path)]
    if ref:
        args += ['-f', 'ref=%s' % ref]
    return gh(*args)


class Record:
    """The council record, lazily loaded default-branch seat table, and PR body."""

    def __init__(self, repo, pr, line):
        self.repo, self.pr, self.line = repo, pr, line
        council = json.loads(line)['record']
        if not isinstance(council, dict):
            raise ValueError('record')
        self.council = council
        raw_rounds = council.get('rounds')
        rounds = raw_rounds if isinstance(raw_rounds, list) else []
        self.reviews = [entry for entry in rounds + [council.get('confirmation')]
                        if isinstance(entry, dict)]
        self._body = None
        self._table = None
        self._table_loaded = False
        self.risky_path = self.changed_risky_path()

    def changed_risky_path(self):
        text = file_at(self.repo, RISK_PATHS.CONFIG)
        entries = [] if text is None else RISK_PATHS.parse(text)
        pull = 'repos/%s/pulls/%s' % (self.repo, self.pr)
        count = json.loads(gh('api', pull) or '{}').get('changed_files')
        listed = gh('api', pull + '/files?per_page=100', '--paginate', '--jq',
                    '.[] | [.filename, .previous_filename] | @json') or ''
        files = [json.loads(line) for line in listed.splitlines()]
        if not isinstance(count, int) or len(files) != count:
            raise Failed('GitHub listed %d of the %s files the PR changes' % (len(files), count))
        return RISK_PATHS.risky(entries, [path for pair in files for path in pair if path])

    def body(self):
        if self._body is None:
            text = gh('pr', 'view', str(self.pr), '-R', self.repo, '--json', 'body', '--jq', '.body // ""')
            self._body = (text or '').replace('\r\n', '\n').replace('\r', '\n')
        return self._body

    def table(self):
        if not self._table_loaded:
            for path in TABLE_PATHS:
                text = file_at(self.repo, path)
                if text is not None:
                    self._table = json.loads(text)
                    break
            self._table_loaded = True
        return self._table

    # --- the seat table, as the council script reads it

    def names(self):
        tbl = self.table()
        return (tbl.get('names') or {}) if isinstance(tbl, dict) else {}

    def reviewer_of(self, seat):
        """The table's reviewer that sits as this seat name, or None."""
        tbl = self.table()
        reviewers = (tbl.get('reviewers') or {}) if isinstance(tbl, dict) else {}
        return next((reviewer for reviewer, about in reviewers.items()
                     if isinstance(about, dict) and seat in (about.get('seats') or ())), None)

    def family_of(self, reviewer):
        tbl = self.table()
        reviewers = (tbl.get('reviewers') or {}) if isinstance(tbl, dict) else {}
        return (reviewers.get(reviewer) or {}).get('family')

    def place(self, text):
        """{'lead': family[, 'sidekick': family]} for a model line, or None (as place_builder)."""
        names = self.names()
        if not names:
            return None
        parts = re.split(r'\+|\bsidekick\b', str(text).lower())
        families = []
        for part in parts:
            found = sorted({str(names[word]).lower() for word in re.findall(r'[a-z]+', part) if word in names})
            families.append(found[0] if len(found) == 1 else None)
        if len(parts) > 2 or None in families:
            return None
        return dict(zip(('lead', 'sidekick'), families))

    def families(self, entry):
        """The builder's families recorded on a review and/or placed from its builder name."""
        collected = set()
        raw = entry.get('families')
        if isinstance(raw, dict) and raw.get('lead'):
            collected.update(str(v).strip().lower() for v in raw.values() if isinstance(v, str) and v.strip())
        if isinstance(entry.get('builder'), str) and self.names():
            placed = self.place(entry['builder'])
            if placed:
                collected.update(placed.values())
        return collected

    def body_model(self):
        said, fence = None, None
        for raw in self.body().splitlines():
            marker = FENCE.match(raw.strip())
            if marker and fence in (None, marker.group(1)):
                fence = None if fence else marker.group(1)
                continue
            match = None if fence else MODEL_LINE.match(raw)
            if match and match.group(1):
                said = match.group(1)
                break
        placed = self.place(said) if said and self.names() else None
        return set(placed.values()) if placed else set()

    def risk_high(self):
        if self.risky_path:
            return True
        intent = str(self.council.get('intent') or '').replace('\r\n', '\n').replace('\r', '\n')
        return bool(RISK_LINE.search(intent) or RISK_LINE.search(self.body()))


def one_family(record, high=False):
    """R5 and R6: a Risk: high change needs a reviewer from outside the builder's families."""
    if not high and not record.risk_high():
        return None
    table = record.table()
    builder = set(record.body_model())
    for entry in record.reviews:
        builder |= record.families(entry)
    reviewed = set()
    for entry in record.reviews:
        if entry.get('set_aside'):
            continue
        for name, seat in (entry.get('seats') or {}).items():
            if not isinstance(seat, dict) or not seat.get('verdict'):
                continue
            family = record.family_of(record.reviewer_of(name)) if table is not None else seat.get('family')
            if isinstance(family, str) and family.strip():
                reviewed.add(family.strip().lower())
    if builder and (reviewed - builder):
        return None
    return 'one-family: builder %s, reviewers %s%s' % (
        '+'.join(token(family) for family in sorted(builder)) or 'unknown',
        '+'.join(token(family) for family in sorted(reviewed)) or 'none',
        ', changes ' + RISK_PATHS.shown(record.risky_path) if record.risky_path else '')


def vouched(repo, head, digest):
    shown = json.loads(gh('api', 'repos/%s/commits/%s/status' % (repo, head), '--jq', '.statuses | @json') or '[]')
    status = next((item for item in shown if item.get('context') == 'council'), {})
    return status.get('state') == 'success' \
        and (status.get('description') or '').endswith(' record sha256:' + digest[:16])


def carried_from(record):
    claim = record.council.get('carried')
    if not claim:
        return None
    listed = gh('api', 'repos/%s/issues/%s/comments' % (record.repo, record.pr), '--paginate', '--jq', '.[] | .body | @json')
    for body in map(json.loads, (listed or '').splitlines()):
        for line in body.split('\n'):
            line = line.rstrip('\r')
            if line.startswith('{"council_record":1,') \
                    and hashlib.sha256(line.encode('utf-8')).hexdigest() == claim.get('record'):
                parent = Record(record.repo, record.pr, line)
                if vouched(record.repo, (parent.council.get('passed') or {}).get('head'), claim['record']):
                    return parent
                raise NotCarried('the pass it carries has no successful council status')
    raise NotCarried('the record of the pass it carries is not on the PR')


def carries(record):
    while True:
        parent = carried_from(record)
        if not parent:
            return
        yield record, parent
        record = parent


def check(record):
    high = record.risk_high()
    for _, record in carries(record):
        high = high or record.risk_high()
    return one_family(record, high)


def check_carry(record, default, base):
    for child, parent in carries(record):
        config = generated_config('refs/remotes/origin/' + default)
        rounds = child.council['rounds']
        head = rounds[0]['head'] if rounds else child.council['passed']['head']
        passed = parent.council['passed']['head']
        before, onto, shared = meets(passed, head, 'refs/remotes/origin/' + base, config)
        if rounds and child.reviews[-1]['head'] != child.council['passed']['head']:
            raise NotCarried('commits after the last review were not read')
        read = rounds and set(shared) <= set(rounds[0].get('meets') or ()) \
            and any(seat.get('verdict') for seat in rounds[0]['seats'].values())
        if shared and not read:
            raise NotCarried('the base changed %s and no seat read where they meet' % RISK_PATHS.shown(shared[0]))
        regenerate(before, passed, config, default)
        regenerate(onto, head, config, default)


def main():
    repo, pr = sys.argv[1], sys.argv[2]
    try:
        line = sys.stdin.buffer.read().decode('utf-8').split('\n')[0].rstrip('\r')
        record = Record(repo, pr, line)
        if len(sys.argv) > 3:
            check_carry(record, *sys.argv[3:5])
            reason = None
        else:
            reason = check(record)
        if record.risky_path and not reason:
            sys.stderr.write('review-gate: high risk, changes %s\n' % RISK_PATHS.shown(record.risky_path))
    except NotCarried as why:
        print('carry-failed: %s' % why)
        return 1
    except Failed as failed:
        sys.stderr.write('record-check: %s\n' % failed)
        return 2
    except Exception as error:  # A record or table the gate cannot read never reads clean.
        sys.stderr.write('record-check: %s: %s\n' % (type(error).__name__, error))
        return 2
    print(reason or 'ok')
    return 1 if reason else 0


if __name__ == '__main__':
    sys.exit(main())
