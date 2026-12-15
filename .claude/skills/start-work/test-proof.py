#!/usr/bin/env python3
"""Check that a change's new tests fail on the base commit and pass on the head.

  test-proof.py --base REV (--proof TYPE | --body FILE)

Run it in the head checkout. REV is the commit the change applies to; in CI
the merge commit's first parent. --body reads the PR body's top-level
`Proof:` line; a body without one passes with a notice.

- `Proof: tests`: the test files the change added or edited, by the config's
  `tests` patterns, run on a worktree of REV with the head's versions of them,
  and of the files the `support` patterns match, laid over it. That run must
  fail, and each file that fails must show an assertion raised in the laid-over
  files or a missing name the change adds: a module, script, function, class or
  attribute that a file the change adds or edits, other than those laid over,
  defines. Every failure is listed with its kind. Then the same files run on
  the head and must pass.
- `Proof: refactor` or `none`: the change must add no test file, nor rename
  another file into one. Runs nothing.

The config is `.test-proof.json`, read from REV, so a change cannot redefine
what counts as a test:
  {"tests": ["tests/test_*.py"], "support": ["tests/**"], "runner": "unittest",
   "command": ["python3", "-m", "unittest", "discover", "-s", "{dir}", "-p", "{name}"]}
The command runs once per test file; {file}, {dir} and {name} are its path,
folder and file name. The runner reads the command's output: `unittest` reads
unittest's text report. Exit 0 proved or nothing to check, 1 not proved,
2 a usage or config error.
"""
import argparse
import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

CONFIG = '.test-proof.json'
PROOFS = ('tests', 'refactor', 'none')
# Same rule as the council's: Proof counts only at the start of a line.
DECLARED = re.compile(r'^[*_]*proof[*_]*\s*:[*_]*\s*(.*?)\s*$', re.I)
RUNNERS = ('unittest',)
MISSING = {'ModuleNotFoundError': ('module', re.compile(r"No module named '([^']+)'")),
           'ImportError': ('name', re.compile(r"cannot import name '([^']+)' from '([^']+)'")),
           'AttributeError': ('name', re.compile(r"has no attribute '([^']+)'")),
           'NameError': ('name', re.compile(r"name '([^']+)' is not defined")),
           'FileNotFoundError': ('file', re.compile(r"No such file or directory: '([^']+)'"))}
HEADER = 'Traceback (most recent call last):'
CHAINS = ('During handling of the above exception, another exception occurred:',
          'The above exception was the direct cause of the following exception:')


class Stop(Exception):
    def __init__(self, message, code):
        super().__init__(message)
        self.code = code


def git(*args, cwd='.'):
    run = subprocess.run(['git', *args], cwd=cwd, capture_output=True, text=True)
    if run.returncode:
        raise Stop('git %s failed: %s' % (' '.join(args), run.stderr.strip()), 2)
    return run.stdout


def glob(pattern):
    out, i = [], 0
    while i < len(pattern):
        if pattern.startswith('**/', i):
            out.append('(?:.*/)?')
            i += 3
        elif pattern.startswith('**', i):
            out.append('.*')
            i += 2
        else:
            out.append({'*': '[^/]*', '?': '[^/]'}.get(pattern[i], re.escape(pattern[i])))
            i += 1
    return re.compile(''.join(out) + r'\Z')


def matches(path, patterns):
    return any(glob(p).match(path) for p in patterns)


def proof_from(body):
    values = {m.group(1).split()[0].lower() for m in map(DECLARED.match, body.splitlines())
              if m and m.group(1)}
    if len(values) > 1:
        raise Stop('the PR body declares Proof: %s; give one' % ' and '.join(sorted(values)), 2)
    return values.pop() if values else None


def load_config(base):
    run = subprocess.run(['git', 'show', '%s:%s' % (base, CONFIG)], capture_output=True, text=True)
    if run.returncode:
        raise Stop('the base commit has no %s: this repo has not declared its test files and '
                   'test command, so nothing can be proved' % CONFIG, 2)
    try:
        config = json.loads(run.stdout)
    except ValueError as error:
        raise Stop('%s at the base commit is not JSON: %s' % (CONFIG, error), 2)
    ok = (isinstance(config, dict) and config.get('runner') in RUNNERS
          and all(isinstance(config.get(k, []), list) and all(isinstance(v, str) for v in config.get(k, []))
                  for k in ('tests', 'support', 'command'))
          and config.get('tests') and config.get('command'))
    if not ok:
        raise Stop('%s at the base commit needs "tests" and "command" lists of strings and a '
                   '"runner" from %s' % (CONFIG, ', '.join(RUNNERS)), 2)
    return config


def changes(base):
    """{path: (status letter, old path)} for base..HEAD; a renamed file is R under its new path."""
    out = {}
    for line in git('diff', '--name-status', '-M', base, 'HEAD').splitlines():
        fields = line.split('\t')
        out[fields[-1]] = (fields[0][0], fields[1])
    return out


def run_files(root, files, config):
    """[(file, exit code, output)] for the command run once per test file, in parallel."""
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE='1')

    def one(path):
        folder, name = os.path.split(path)
        argv = [a.replace('{file}', path).replace('{dir}', folder or '.').replace('{name}', name)
                for a in config['command']]
        run = subprocess.run(argv, cwd=root, env=env, capture_output=True, text=True)
        return (path, run.returncode, run.stdout + run.stderr)

    if len(files) <= 1:
        return [one(path) for path in files]
    workers = min(len(files), max(1, os.cpu_count() or 4))
    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as pool:
        return list(pool.map(one, files))


def last_exception(body, failed):
    """(exception line, [(file, function)] frames) of the last traceback in a chain.

    Read forward, so a traceback quoted inside a message is not taken for the
    exception. A FAIL ends at its first AssertionError: any quote comes after it."""
    lines = body.splitlines()
    i = lines.index(HEADER) if HEADER in lines else len(lines)
    found = ('', [])
    while i < len(lines):
        i, frames = i + 1, []
        while i < len(lines) and lines[i].startswith(' '):
            m = re.match(r'  File "(.*)", line \d+, in (\S+)', lines[i])
            frames += [m.groups()] if m else []
            i += 1
        found = (lines[i] if i < len(lines) else '', frames)
        if failed and found[0].split(':', 1)[0].rsplit('.', 1)[-1] == 'AssertionError':
            break
        i = next((k + 2 for k in range(i + 1, len(lines) - 2)
                  if lines[k] in CHAINS and lines[k + 2] == HEADER), len(lines))
    return found


def unittest_failures(output):
    """[(test, FAIL or ERROR, exception line, frames)] from unittest's text report."""
    found = []
    for block in re.split(r'(?m)^={20,}\n', output)[1:]:
        # unittest prints the first line of a test's docstring between the header and the rule.
        head = re.match(r'(FAIL|ERROR): (.*)\n(?:.*\n)??-{20,}\n', block)
        if head:
            body = block[head.end():].split('\n' + '-' * 70 + '\nRan ', 1)[0]
            found.append((head.group(2), head.group(1)) + last_exception(body, head.group(1) == 'FAIL'))
    return found


def defines(diff, name):
    return re.search(r'(?m)^\+\s*(?:(?:async\s+)?def\s+%s\s*\(|class\s+%s\b|(?:self\.)?%s\s*(?::[^=\n]*)?=(?!=))'
                     % ((re.escape(name),) * 3), diff)


def module_file(module, path):
    return re.search(r'(?:^|/)%s(?:\.py|/.*\.py)$' % re.escape(module.replace('.', '/')), path)


def in_tree(frames, base_root):
    """The frames in the tree, as repo paths; the standard library's (mock.py) are left out."""
    return [(rel.replace(os.sep, '/'), func) for file, func in frames
            for rel in [os.path.relpath(os.path.realpath(os.path.join(base_root, file)), base_root)]
            if not rel.startswith('..')]


def in_test_method(inside, config):
    return any(func.startswith('test') and matches(rel, config['tests']) for rel, func in inside)


def kind(status, line, frames, base_root, config, added, diffs):
    """What a failure shows, and whether it is proof."""
    inside = in_tree(frames, base_root)
    if status == 'FAIL':
        if (inside and matches(inside[-1][0], config['tests'] + config.get('support', []))
                and in_test_method(inside, config)):
            return 'assertion', True
        return 'assertion outside a test method, in ' + (inside[-1][0] if inside else 'no file of the tree'), False
    exception = line.split(':', 1)[0].strip().rsplit('.', 1)[-1]
    if exception in ('SyntaxError', 'IndentationError', 'TabError'):
        return 'syntax error: ' + line, False
    what, pattern = MISSING.get(exception, (None, None))
    m = pattern and pattern.search(line)
    if not m:
        return 'error before any assertion: ' + line, False
    name = m.group(1)
    if what == 'file':
        rel = os.path.relpath(os.path.realpath(os.path.join(base_root, name)), base_root)
        name = rel.replace(os.sep, '/')
        ok = name in added
    elif what == 'module':
        ok = any(module_file(name, p) for p in added)
    else:
        owner = m.group(2) if m.re.groups > 1 else None
        ok = any(defines(diff, name) for path, diff in diffs.items() if not owner or module_file(owner, path))
    return 'missing %s %r that the change %s' % (what, name, 'adds' if ok else 'does not add'), ok


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--base', required=True)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument('--proof', choices=PROOFS)
    source.add_argument('--body')
    args = parser.parse_args(argv)
    try:
        return check(args)
    except Stop as stop:
        print('test-proof: ' + str(stop), file=sys.stderr)
        return stop.code


def check(args):
    proof = args.proof
    if args.body is not None:
        with open(args.body, encoding='utf-8') as handle:
            proof = proof_from(handle.read())
        if proof is None:
            print(('::notice::' if os.environ.get('GITHUB_ACTIONS') == 'true' else '') +
                  'test-proof: the PR body has no Proof: line; nothing to check')
            return 0
        if proof not in PROOFS:
            raise Stop('Proof: %s is not one of %s' % (proof, ', '.join(PROOFS)), 2)
    os.chdir(git('rev-parse', '--show-toplevel').strip())
    base = git('rev-parse', '--verify', args.base + '^{commit}').strip()
    config = load_config(base)
    changed = changes(base)
    if proof != 'tests':
        added = sorted(p for p, (s, old) in changed.items() if matches(p, config['tests'])
                       and (s == 'A' or s == 'R' and not matches(old, config['tests'])))
        if added:
            raise Stop('Proof: %s, but the change adds test files: %s' % (proof, ', '.join(added)), 1)
        print('test-proof: Proof: %s and no test file added; nothing to run' % proof)
        return 0
    live = {p for p, (s, _) in changed.items() if s != 'D'}
    tests = sorted(p for p in live if matches(p, config['tests']))
    if not tests:
        raise Stop('Proof: tests, but the change brought no test: no added or edited file matches %s'
                   % ', '.join(config['tests']), 1)
    laid = sorted(p for p in live if p in tests or matches(p, config.get('support', [])))
    added = {p for p, (s, _) in changed.items() if s in 'AR' and p not in laid}
    diffs = {p: git('diff', '--unified=0', '--no-renames', base, 'HEAD', '--', p)
             for p in sorted(live) if p not in laid}
    print('test-proof: tests: ' + ', '.join(tests))
    tmp = tempfile.mkdtemp(prefix='test-proof-')
    tree = os.path.join(tmp, 'base')
    try:
        git('-c', 'core.hooksPath=/dev/null', 'worktree', 'add', '--detach', '--quiet', tree, base)
        real = os.path.realpath(tree)
        for path in laid:
            target = os.path.join(tree, path)
            if not (os.path.realpath(os.path.dirname(target)) + os.sep).startswith(real + os.sep):
                raise Stop('%s lies under a link on the base commit; refusing to write through it' % path, 2)
            os.makedirs(os.path.dirname(target), exist_ok=True)
            if os.path.islink(target):
                os.unlink(target)
            shutil.copy2(path, target)
        base_runs = run_files(tree, tests, config)
    finally:
        subprocess.run(['git', 'worktree', 'remove', '--force', tree], capture_output=True)
        shutil.rmtree(tmp, ignore_errors=True)
    if all(code == 0 for _, code, _ in base_runs):
        raise Stop('the tests pass on the base commit %s, so they do not show the change' % base[:12], 1)
    unproved = []
    print('test-proof: on the base commit %s with the head\'s tests laid over:' % base[:12])
    for path, code, output in base_runs:
        failures = unittest_failures(output)
        if code and not failures:
            print('  %s: the run failed without a test report:\n%s' % (path, output[-2000:]))
        proved, set_up = False, False
        for test, status, line, frames in failures:
            said, ok = kind(status, line, frames, real, config, added, diffs)
            proved = proved or ok
            # An error outside any test method (set-up, loading) is never covered by another test's proof.
            set_up = set_up or not ok and not in_test_method(in_tree(frames, real), config)
            print('  %s: %s: %s' % (path, test, said))
        if code and (not proved or set_up):
            unproved.append(path)
    if unproved:
        raise Stop('%s on the base commit: no failure is an assertion in a test or a missing name the change '
                   'adds, or a failure outside any test method is neither, so the run is not proof'
                   % ', '.join(unproved), 1)
    for path, code, output in run_files('.', tests, config):
        if code:
            raise Stop('%s fails on the head:\n%s' % (path, output[-4000:]), 1)
        if not re.search(r'(?m)^Ran [1-9]\d* tests? in ', output):
            raise Stop('%s runs no test on the head' % path, 1)
    print('test-proof: ok: the tests fail on the base commit and pass on the head')
    return 0


if __name__ == '__main__':
    sys.exit(main())
