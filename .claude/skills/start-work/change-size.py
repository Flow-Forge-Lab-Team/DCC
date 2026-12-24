#!/usr/bin/env python3
"""Count a change's hand-written lines, the size the council holds to LIMIT.

  change-size.py [--attributes FILE] [--agent-files FILE] [--added] [DIFF]

Reads a unified git diff (DIFF, or stdin) and prints the count, then each
counted file with its lines, most first. A changed line is an added or a
removed line. With --added it prints instead the added lines of files that
are not tests, the count of a council's fixes (FLO-4996), then each file.
Left out:
- a file that .gitattributes marks linguist-generated;
- a lock file;
- a file in a folder agent-files.txt lists (`<folder>/**`): the synced skill copies;
- the unchanged lines of a renamed file: a diff made with -M shows only its changed lines;
- a run of three or more lines removed in one place and added unchanged in another.
--attributes and --agent-files give those two files as the base commit holds
them, never as the change has them, so a change cannot leave out its own lines.
A test file is one with a folder named in TEST_FOLDERS on its path, or a name
like test_*, *_test.*, *.test.* or *.spec.*.
The fixes a council takes are capped at FIX_CAP lines or FIX_SHARE percent of
the change at round 1, whichever is larger: fix_cap() gives it.
This reads text only and runs nothing from the diff.
"""
import argparse
import re
import sys

LIMIT = 1000
MOVED = 3
LOCKS = ('package-lock.json', 'npm-shrinkwrap.json', 'pnpm-lock.yaml', 'go.sum', 'go.work.sum', 'packages.lock.json',
         'gradle.lockfile', '.terraform.lock.hcl')
FIX_CAP = 60
FIX_SHARE = 15
TEST_FOLDERS = ('test', 'tests', '__tests__', 'spec', 'e2e', 'fixtures', 'testdata')
TEST_NAME = re.compile(r'^(test_.*|.*_test\..*|.*\.test\..*|.*\.spec\..*)$')
HUNK = re.compile(r'^@@ -\d+(?:,(\d+))? \+(\d+)(?:,(\d+))? @@')


def glob(pattern):
    """A .gitattributes or agent-files.txt pattern as a regex on a repo path."""
    anchored = '/' in pattern.rstrip('/')
    pattern = pattern.strip('/')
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
    return re.compile(('' if anchored else '(?:.*/)?') + ''.join(out) + '$')


def rules(attributes='', agent_files=''):
    """(pattern, generated) pairs, the later winning, and the synced folders."""
    generated = []
    for line in attributes.splitlines():
        parts = line.split()
        if not parts or parts[0].startswith('#'):
            continue
        for attr in parts[1:]:
            name, _, value = attr.lstrip('-!').partition('=')
            if name == 'linguist-generated':
                on = not attr.startswith(('-', '!')) and value.lower() not in ('false', '0')
                generated.append((glob(parts[0]), on))
    folders = [glob(line.strip()) for line in agent_files.splitlines()
               if line.strip().endswith('/**') and not line.strip().startswith('#')]
    return generated, folders


def left_out(path, generated, folders):
    name = path.rsplit('/', 1)[-1]
    if name.endswith('.lock') or name in LOCKS:
        return True
    if any(folder.match(path) for folder in folders):
        return True
    marked = False
    for pattern, on in generated:
        if pattern.match(path):
            marked = on
    return marked


def test_file(path):
    """True for a test file, by its path alone."""
    *folders, name = path.split('/')
    return any(folder in TEST_FOLDERS for folder in folders) or bool(TEST_NAME.match(name))


def fix_cap(change):
    """The non-test lines a council's fixes may add to a change of this many lines."""
    return max(FIX_CAP, change * FIX_SHARE // 100)


def path_of(line, prefix):
    """The path of a ---/+++ line; None for /dev/null."""
    text = line[4:].rstrip('\t')
    if text == '/dev/null':
        return None
    if text.startswith('"') and text.endswith('"'):
        text = text[1:-1]
    return text[2:] if text.startswith(prefix) else text


def files(diff):
    """[path, [run, ...]] for each file with hunks.

    A run is (sign, [line, ...], [number, ...]): an added line's number in the new file.
    """
    out, old, new, left = [], None, None, None
    lines = diff.split('\n')
    i = 0
    while i < len(lines):
        line = lines[i]
        i += 1
        if line.startswith('diff --git '):
            old = new = None
        elif line.startswith('--- ') and new is None:
            old = path_of(line, 'a/')
        elif line.startswith('+++ '):
            new = path_of(line, 'b/')
            out.append([new or old or '', []])
        else:
            hunk = HUNK.match(line)
            if not hunk or not out:
                continue
            left = [int(hunk.group(1) or 1), int(hunk.group(3) or 1)]
            runs, last, at = out[-1][1], None, int(hunk.group(2))
            # The hunk body is read by its line counts, so a removed line that
            # reads like a file header is still a removed line.
            while i < len(lines) and (left[0] > 0 or left[1] > 0):
                body = lines[i]
                i += 1
                sign = body[:1]
                if sign == '\\':
                    continue
                if sign in ('-', '+'):
                    left[sign == '+'] -= 1
                    if sign != last:
                        runs.append((sign, [], []))
                    runs[-1][1].append(body[1:])
                    if sign == '+':
                        runs[-1][2].append(at)
                        at += 1
                    last = sign
                else:
                    left[0] -= 1
                    left[1] -= 1
                    at += 1
                    last = None
    return out


def tally(diff, attributes='', agent_files=''):
    """({path: changed lines}, {path: [number of each added line]}), each hand-written.

    A moved block counts in neither.
    """
    generated, folders = rules(attributes, agent_files)
    kept = [(path, runs) for path, runs in files(diff) if not left_out(path, generated, folders)]
    sizes = {}
    for path, runs in kept:
        sizes[path] = sizes.get(path, 0) + sum(len(lines) for _, lines, _ in runs)
    added = [(path, lines, numbers) for path, runs in kept for sign, lines, numbers in runs if sign == '+']
    used = [[False] * len(lines) for _, lines, _ in added]
    windows = {}
    for a, (_, lines, _) in enumerate(added):
        for j in range(len(lines) - MOVED + 1):
            windows.setdefault(tuple(lines[j:j + MOVED]), []).append((a, j))
    for path, runs in kept:
        for text in (lines for sign, lines, _ in runs if sign == '-'):
            i = 0
            while i <= len(text) - MOVED:
                # The longest unused added run this removed text reappears in.
                best = (0, None, None)
                for a, j in windows.get(tuple(text[i:i + MOVED]), ()):
                    other, k = added[a][1], 0
                    while i + k < len(text) and j + k < len(other) and not used[a][j + k] \
                            and text[i + k] == other[j + k]:
                        k += 1
                    if k > best[0]:
                        best = (k, a, j)
                k, a, j = best
                if k < MOVED:
                    i += 1
                    continue
                for step in range(k):
                    used[a][j + step] = True
                sizes[path] -= k
                sizes[added[a][0]] -= k
                i += k
    fresh = {}
    for (path, _, numbers), moved in zip(added, used):
        fresh.setdefault(path, []).extend(number for number, gone in zip(numbers, moved) if not gone)
    return ({path: lines for path, lines in sizes.items() if lines},
            {path: numbers for path, numbers in fresh.items() if numbers})


def count(diff, attributes='', agent_files=''):
    """(total, {path: lines}) for the hand-written changed lines of a diff."""
    sizes, _ = tally(diff, attributes, agent_files)
    return sum(sizes.values()), sizes


def added_lines(diff, attributes='', agent_files=''):
    """{path: [number, ...]} of the hand-written added lines of a diff's files that are not tests."""
    _, fresh = tally(diff, attributes, agent_files)
    return {path: numbers for path, numbers in fresh.items() if not test_file(path)}


def added(diff, attributes='', agent_files=''):
    """(total, {path: lines}) for the hand-written added lines of a diff's files that are not tests."""
    grown = {path: len(numbers) for path, numbers in added_lines(diff, attributes, agent_files).items()}
    return sum(grown.values()), grown


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('diff', nargs='?')
    parser.add_argument('--attributes', help='.gitattributes as the base commit holds it')
    parser.add_argument('--agent-files', help='agent-files.txt as the base commit holds it')
    parser.add_argument('--added', action='store_true', help='count the added lines of files that are not tests')
    args = parser.parse_args(argv)

    def read(path):
        if not path:
            return ''
        with open(path, encoding='utf-8', errors='replace', newline='') as handle:
            return handle.read()
    diff = read(args.diff) if args.diff else sys.stdin.buffer.read().decode('utf-8', 'replace')
    total, sizes = (added if args.added else count)(diff, read(args.attributes), read(args.agent_files))
    print(total)
    for path, lines in sorted(sizes.items(), key=lambda item: (-item[1], item[0])):
        print('%d\t%s' % (lines, path))
    return 0


if __name__ == '__main__':
    sys.exit(main())
