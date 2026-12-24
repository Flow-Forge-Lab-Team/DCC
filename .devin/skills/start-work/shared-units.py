#!/usr/bin/env python3
import argparse
import ast
import re
import sys
from importlib.machinery import SourceFileLoader
from importlib.util import module_from_spec, spec_from_loader
from pathlib import Path

HERE = Path(__file__).resolve().parent
AGENT_FILES = ['skills/start-work/references/agent-files.txt'] + [
    root + '/start-work/references/agent-files.txt' for root in ('.claude/skills', '.agents/skills', '.devin/skills')]
WHOLE = {'.json', '.jsonl', '.yaml', '.yml', '.toml', '.ini', '.cfg', '.csv', '.tsv', '.txt', '.lock', '.xml', '.plist'}
MODS = (r'(?:(?:export|default|public|private|protected|internal|fileprivate|static|final|override|open|async|abstract|'
        r'unsafe|const|mutating|indirect|sealed|data|inline|virtual|suspend|pub(?:\([^)]*\))?|@\w+(?:\([^)]*\))?)\s+)*')
CONTAINER = re.compile(r'\s*' + MODS + r'(?:(?:class|struct|enum|interface|trait|protocol|actor|record|object|namespace|'
                       r'module|mod)\s+(?P<name>[\w$.]+)|(?P<text>(?:impl|extension)\b[^{]*)|describe(?:\.\w+)?\((?P<case>.*))')
FUNCTION = re.compile(r'\s*' + MODS + r'(?:(?:def|func|fn|fun|function\*?|type)\s+(?P<name>(?:\([^)]*\)\s*)?[\w$.]+)|'
                      r'(?:test|it)(?:\.\w+)?\((?P<case>.*)|(?:const|let|var|val)\s+(?P<value>[\w$]+).*(?:[({\[]|=>)\s*$|'
                      r'(?:[\w$<>\[\],.?*&:]+\s+)*(?P<method>[#\w$]+)\s*(?:<[^>]*>)?\([^;]*[{(,]\s*$)')
CONTROL = {'if', 'for', 'while', 'switch', 'catch', 'return', 'else', 'elif', 'until', 'guard', 'with', 'using', 'await', 'do'}
HEADING = re.compile(r'(#{1,6})\s+(.*?)\s*#*\s*$')
FENCE = re.compile(r'\s{0,3}(`{3,}|~{3,})')
HEREDOC = re.compile(r'(?<!<)<<(-?)[ \t]*(?:\'([^\']*)\'|"([^"]*)"|\\?([^\s;&|<>()\'"]+))')
QUOTES = {'`': ('.js', '.jsx', '.ts', '.tsx', '.mjs', '.cjs', '.mts', '.cts', '.go'),
          '"""': ('.swift', '.kt', '.java', '.cs', '.scala')}
TOKEN = re.compile(r'"""|`|/\*|//.*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
LEAD = re.compile(r'\s*(?:@|#(?!!)|//|/\*|\*)')


def beside(name):
    loader = SourceFileLoader(name.replace('-', '_'), str(HERE / (name + '.py')))
    module = module_from_spec(spec_from_loader(loader.name, loader))
    sys.dont_write_bytecode = True
    loader.exec_module(module)
    return module


SIZE = beside('change-size')
CARRY = beside('record-check')


def indent(line):
    return len(line) - len(line.lstrip())


def python_spans(text, lines):
    def inside(node):
        for child in ast.iter_child_nodes(node):
            if isinstance(child, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)):
                first = min([child.lineno] + [mark.lineno for mark in child.decorator_list])
                yield led(lines, first - 1), child.end_lineno, child.name
                if isinstance(child, ast.ClassDef):
                    yield from inside(child)
            else:
                yield from inside(child)
    return list(inside(ast.parse(text)))


def led(lines, start):
    while start and LEAD.match(lines[start - 1]) and indent(lines[start - 1]) == indent(lines[start]):
        start -= 1
    return start


def markdown_spans(lines):
    heads, fence = [], None
    for at, line in enumerate(lines):
        mark = FENCE.match(line)
        if fence:
            if mark and mark.group(1).startswith(fence):
                fence = None
        elif mark:
            fence = mark.group(1)
        elif HEADING.match(line):
            level, title = HEADING.match(line).groups()
            heads.append((at, len(level), title))
    return [(at, next((later for later, other, _ in heads if later > at and other <= level), len(lines)), title)
            for at, level, title in heads]


def end_of(lines, start):
    depth, braced = indent(lines[start]), lines[start].rstrip().endswith('{')
    for at in range(start + 1, len(lines)):
        line = lines[at].strip()
        if not line or indent(lines[at]) > depth:
            continue
        if line[0] in '{})]' or line == 'end':
            if line[-1] in '{([' or line.endswith('=>'):
                braced = True
            elif not braced or line[0] == '}' and indent(lines[at]) == depth:
                return at + 1
        elif not braced:
            return at
    return len(lines)


def header(line, styles):
    if styles:
        return (line.strip(), False) if line.rstrip().endswith('{') else None
    found = CONTAINER.match(line)
    if found:
        return (found.group('name') or found.group('text') or found.group('case')).strip(), True
    found = FUNCTION.match(line)
    if found and found.group('method') not in CONTROL:
        return next(text for text in found.groups() if text is not None).strip(), False
    return None


def heredocs(lines):
    out, at = list(lines), 0
    while at < len(lines):
        ends, at = [found.groups() for found in HEREDOC.finditer(lines[at])], at + 1
        for dash, *words in ends:
            word = next(word for word in words if word is not None)
            stop = next((n for n in range(at, len(lines))
                         if (lines[n].lstrip('\t') if dash else lines[n]).rstrip('\r') == word), None)
            if stop is not None:
                out[at:stop + 1] = [''] * (stop + 1 - at)
                at = stop + 1
    return out


def structure(path, lines):
    suffix = Path(path).suffix.lower()
    if suffix in ('.sh', '.bash', '.zsh') or re.match(r'#!.*sh\b', lines[0]):
        return heredocs(lines)
    out, close = [], None
    quotes = [quote for quote, suffixes in QUOTES.items() if suffix in suffixes]
    for line in lines:
        out.append('' if close else line)
        at = 0
        while at is not None:
            if close:
                end = re.compile(r'(?:\\.|[^\\])*?' + re.escape(close)).match(line, at)
                at, close = (end.end(), None) if end else (None, close)
            else:
                mark = next((found for found in TOKEN.finditer(line, at)
                             if found.group() == '/*' or found.group() in quotes), None)
                at, close = (mark.end(), '*/' if mark.group() == '/*' else mark.group()) if mark else (None, None)
    return out


def spans(path, lines):
    lines = structure(path, lines)
    out, busy, styles = [], 0, path.endswith(('.css', '.scss', '.less'))
    for at, line in enumerate(lines):
        opened = line + ' {' if at + 1 < len(lines) and lines[at + 1].strip() == '{' else line
        named = header(opened, styles) if at >= busy and line.strip() else None
        if named:
            end = end_of(lines, at)
            out.append((led(lines, at), end, named[0]))
            if not named[1]:
                busy = end
    return out


def units(path, data):
    if data is None:
        return {}
    if b'\0' in data or Path(path).suffix.lower() in WHOLE:
        return {('the whole file',): [data]}
    text = data.decode('utf-8', 'replace')
    lines = text.split('\n')
    found = None
    if path.lower().endswith(('.md', '.markdown')):
        found = markdown_spans(lines)
    elif path.endswith('.py') or lines[0].startswith('#!') and 'python' in lines[0]:
        try:
            found = python_spans(text, lines)
        except (SyntaxError, ValueError, RecursionError):
            found = None
    if found is None:
        found = spans(path, lines)
    out, seen, stack, owner = {}, {}, [], [()] * len(lines)
    for start, end, name in sorted(found, key=lambda span: (span[0], -span[1])):
        while stack and stack[-1][0] <= start:
            stack.pop()
        key = (stack[-1][1] if stack else ()) + (name,)
        seen[key] = seen.get(key, 0) + 1
        if seen[key] > 1:
            key = key[:-1] + ('%s (%d)' % (name, seen[key]),)
        stack.append((end, key))
        owner[start:end] = [key] * (end - start)
    blanks, before = [], None
    for key, line in zip(owner, lines):
        if not line.strip():
            blanks.append(line)
            continue
        if key == before:
            out[key] += blanks
        out.setdefault(key, []).append(line)
        blanks, before = [], key
    return out


def changed(old, new):
    return {key for key in old.keys() | new.keys() if old.get(key) != new.get(key)}


def overlap(ours, theirs):
    return {max(mine, other, key=len) for mine in ours for other in theirs
            if mine == other or mine and other and mine[:len(other)] == other[:len(mine)]}


def shown(key):
    return ' > '.join(key) if key else 'code outside any function or section'


def blob(commit, path):
    listed = CARRY.git('ls-tree', '--full-tree', '-z', commit, '--', ':(literal)' + path)
    if not listed:
        return None
    kind, oid = listed.split(b'\t', 1)[0].decode().split()[1:]
    return CARRY.git('cat-file', 'blob', oid) if kind == 'blob' else oid.encode()


def renamed(base, side):
    names = CARRY.git('diff', '--name-status', '-M', '--diff-filter=R', '-z', base, side).split(b'\0')
    return {old.decode('utf-8', 'surrogateescape'): new.decode('utf-8', 'surrogateescape')
            for old, new in zip(names[1::3], names[2::3])}


def shared(main, head):
    base = CARRY.git('merge-base', main, head).decode().strip()

    def text(path):
        return (blob(main, path) or b'').decode('utf-8', 'replace')
    generated, folders = SIZE.rules(text('.gitattributes'), next(filter(None, map(text, AGENT_FILES)), ''))
    try:
        config = CARRY.generated_config(main)
    except CARRY.NotCarried:
        config = {'files': []}
    moves = {side: renamed(base, side) for side in (main, head)}
    both = {new for old, new in moves[main].items() if moves[head].get(old) == new}
    for path in sorted((CARRY.changed_paths(base, main) & CARRY.changed_paths(base, head)) - both):
        if SIZE.left_out(path, generated, folders) or CARRY.is_generated(path, config):
            continue
        old, theirs, ours = (units(path, blob(side, moves.get(side, {}).get(path, path)))
                             for side in (base, main, head))
        for key in sorted(overlap(changed(old, ours), changed(old, theirs))):
            yield '%s: %s' % (path, shown(key))


def main():
    parser = argparse.ArgumentParser(description='Name each unit that both a PR head and main changed since the PR '
                                                 'branched off. Exit 0: none, 3: some, else: unknown.')
    parser.add_argument('main')
    parser.add_argument('head')
    args = parser.parse_args()
    try:
        found = list(shared(args.main, args.head))
    except CARRY.Failed as why:
        print('shared-units: %s' % why, file=sys.stderr)
        return 2
    for line in found:
        print('shared-units: both changed %s' % line)
    return 3 if found else 0


if __name__ == '__main__':
    sys.exit(main())
