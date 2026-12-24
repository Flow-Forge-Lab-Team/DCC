#!/usr/bin/env python3
import argparse
import ast
import collections
import contextlib
import hashlib
import json
import posixpath
import re
import subprocess
import sys
from pathlib import PurePosixPath

CONTEXT, PASSED, FAILED = 'main-check', 'SUCCESS', 'FAILURE'
QUERY = '''query($owner:String!,$name:String!){repository(owner:$owner,name:$name){defaultBranchRef{target{
... on Commit{history(first:100){nodes{oid messageHeadline status{context(name:"main-check"){
state targetUrl createdAt description}}}}}}}}}'''
PULL = '''query($owner:String!,$name:String!,$pr:Int!){repository(owner:$owner,name:$name){pullRequest(number:$pr){
title closingIssuesReferences(first:100){nodes{url}}}}}'''
TESTS_RE, RECORD_RE = re.compile(r'\(tests:\s*([^()]+)\)\s*$'), re.compile(r'record sha256:([0-9a-f]{16})\)\s*$')
JS_EXTS, JS_SRC_EXTS = {'.js', '.mjs', '.cjs', '.ts', '.tsx', '.jsx', '.mts', '.cts'}, ('.ts', '.tsx', '.mts', '.cts', '.js', '.mjs', '.cjs', '.jsx')
JS_IMPORT_RE, PATH_TOKEN_RE = re.compile(r'''(?:from\s+|import\s*\(\s*|require\s*\(\s*|import\s+)['"]([^'"]+)['"]'''), re.compile(r'[A-Za-z0-9_.-]+(?:/[A-Za-z0-9_.-]+)+')
DOC_EXTS, DOC_NAMES = {'.md', '.markdown', '.txt', '.rst', '.png', '.jpg', '.jpeg', '.gif', '.svg', '.pdf', '.csv', '.html'}, {'README', 'LICENSE', 'CHANGELOG', 'NOTICE'}
SHARED_CONFIG_NAMES = {'package.json', 'package-lock.json', 'pnpm-lock.yaml', 'yarn.lock', 'tsconfig.json', 'pyproject.toml', 'requirements.txt', 'uv.lock', 'go.mod', 'go.sum', 'Cargo.toml', 'Cargo.lock', 'Makefile', 'conftest.py'}
VITE_CONFIG_NAMES = ('vite.config.ts', 'vite.config.mts', 'vite.config.js', 'vite.config.mjs', 'vite.config.cjs')


def gh(*args):
    return subprocess.run(['gh', 'api', *args], check=True, capture_output=True, text=True, encoding='utf-8').stdout


def ask(query, repo, jq, *fields):
    owner, name = repo.split('/')
    return json.loads(gh('graphql', '-f', 'query=' + query, '-f', 'owner=' + owner, '-f', 'name=' + name, *fields, '--jq', jq))


def commits(repo):
    nodes = ask(QUERY, repo, '.data.repository.defaultBranchRef.target.history.nodes // []')
    return [{'sha': n['oid'], 'subject': n['messageHeadline'], 'result': (n['status'] or {}).get('context') or {}} for n in nodes]


def last_commit(history):
    return next((c for c in history if c['result'].get('state') in (PASSED, FAILED)), {})


def last_result(history):
    return last_commit(history).get('result') or {}


def issue_key(url):
    linear = re.search(r'/issue/([A-Z][A-Z0-9]*-\d+)', url)
    return linear.group(1) if linear else '#' + url.rstrip('/').rsplit('/', 1)[-1]


def fixes(pull, url):
    key = issue_key(url)
    if key.startswith('#'):
        return url.lower() in [closed.lower() for closed in pull.get('closes', [])]
    keys = re.match(r'[A-Z][A-Z0-9]*-\d+(?:[,\s]+[A-Z][A-Z0-9]*-\d+)*(?=\s*:)', pull['title'])
    return bool(keys) and key in re.split(r'[,\s]+', keys.group())


def validate_test_paths(paths):
    found = []
    for raw in paths:
        norm = posixpath.normpath(raw.strip()) if isinstance(raw, str) and raw.strip() and not raw.strip().startswith('/') and '\\' not in raw else ''
        if norm in ('', '.', '..') or norm.startswith('../'):
            return []
        found.append(norm)
    return list(dict.fromkeys(found))


def test_record_line(tests):
    return json.dumps({'main_check': 1, 'tests': validate_test_paths(tests)}, sort_keys=True, separators=(',', ':'))


def test_record_digest(tests):
    return hashlib.sha256(test_record_line(tests).encode('utf-8')).hexdigest()[:16]


def record_digest_in(result):
    return m.group(1) if (m := RECORD_RE.search((result or {}).get('description') or '')) else None


def read_test_record(repo, sha, digest):
    try:
        raw = gh(f'repos/{repo}/commits/{sha}/comments', '--paginate', '--jq', '.[] | .body | @json')
    except subprocess.CalledProcessError:
        return []
    for item in raw.splitlines():
        with contextlib.suppress(ValueError):
            body = json.loads(item)
            for line in (ln.rstrip('\r') for ln in (body.splitlines() if isinstance(body, str) else ())):
                if line.startswith('{"main_check":1,') and hashlib.sha256(line.encode('utf-8')).hexdigest()[:16] == digest:
                    with contextlib.suppress(ValueError):
                        data = json.loads(line)
                        if isinstance(data, dict) and isinstance(data.get('tests'), list):
                            return validate_test_paths(data['tests'])
    return []


def failed_tests(result, repo=None, sha=None):
    m = TESTS_RE.search((result or {}).get('description') or '')
    if m:
        return validate_test_paths(m.group(1).split(','))
    digest = record_digest_in(result)
    return read_test_record(repo, sha, digest) if digest and repo and sha else []


def git(*args):
    return subprocess.run(['git', '-c', 'core.hooksPath=/dev/null', *args], check=True, capture_output=True).stdout


def pr_changed_files(base, head):
    mb = git('merge-base', base, head).decode('utf-8').strip()
    tokens = [t.decode('utf-8', 'surrogateescape') for t in git('diff', '--name-status', '-M', '-z', mb, head).split(b'\0')]
    files, idx = [], 0
    while idx < len(tokens) and tokens[idx]:
        step = 2 if tokens[idx].startswith(('R', 'C')) else 1
        files.extend(tokens[idx + 1:idx + 1 + step])
        idx += 1 + step
    return sorted(set(files))


def tree_files(ref):
    return {e.decode('utf-8', 'surrogateescape') for e in git('ls-tree', '-r', '--name-only', '-z', ref).split(b'\0') if e}


def blob_text(ref, path):
    done = subprocess.run(['git', '-c', 'core.hooksPath=/dev/null', 'show', f'{ref}:{path}'], capture_output=True)
    return done.stdout.decode('utf-8', 'replace') if done.returncode == 0 else None


def is_test_file(path):
    name = PurePosixPath(path).name
    lower = name.lower()
    return ((lower.startswith('test_') and lower.endswith('.py')) or lower.endswith(('_test.py', '_test.go', '_test.rs'))
            or '.test.' in lower or '.spec.' in lower or name.endswith(('Tests.swift', 'Test.swift', 'Test.java', 'Test.kt', 'Test.cs')))


def is_doc_file(path):
    return (p := PurePosixPath(path)).suffix.lower() in DOC_EXTS or p.name in DOC_NAMES


def parent_dir(path):
    return '' if (p := posixpath.dirname(path)) in ('', '.') else p


def is_ancestor(folder, path):
    return not folder or path == folder or path.startswith(folder + '/')


def json_blob(base, path):
    try:
        return data if isinstance((data := json.loads(blob_text(base, path) or '')), dict) else None
    except ValueError:
        return None


def load_covers_maps(base, tracked):
    return [(folder := parent_dir(path), {
        posixpath.normpath(src): {
            e if e in tracked else posixpath.normpath(posixpath.join(folder, e) if folder else e)
            for e in entries if isinstance(e, str)
        } for src, entries in data.items() if isinstance(src, str) and isinstance(entries, list)
    }) for path in sorted(p for p in tracked if PurePosixPath(p).name in ('covers.json', '.test-covers.json'))
            if (data := json_blob(base, path))]


def package_entries(pkg_dir, data, tracked):
    exp = data.get('exports')
    root_exp = exp.get('.') if isinstance(exp, dict) and '.' in exp else exp
    specs = [data[k] for k in ('main', 'module') if isinstance(data.get(k), str)]
    specs += [root_exp] if isinstance(root_exp, str) else ([v for v in root_exp.values() if isinstance(v, str)] if isinstance(root_exp, dict) else [])
    return list(dict.fromkeys(hit for spec in [*specs, 'src/index', 'index'] if (hit := resolve_js_path(pkg_dir, spec, tracked))))


def workspace_packages(base, tracked):
    return {data['name']: (parent_dir(path), package_entries(parent_dir(path), data, tracked))
            for path in sorted(p for p in tracked if PurePosixPath(p).name == 'package.json' and parent_dir(p))
            if (data := json_blob(base, path)) and isinstance(data.get('name'), str) and data['name']}


def build_py_index(tracked):
    by_mod, by_dir = {}, {}
    for path in sorted(p for p in tracked if p.endswith('.py')):
        p = PurePosixPath(path)
        parts = list(p.parts[:-1]) if p.name == '__init__.py' else [*p.parts[:-1], p.stem]
        for i in range(max(1, len(parts) - 1)) if parts else ():
            by_mod.setdefault('.'.join(parts[i:]), []).append(path)
        if parts:
            by_dir.setdefault((parent_dir(path), parts[-1]), []).append(path)
    return by_mod, by_dir


def python_imports(text, cur_path):
    try:
        tree = ast.parse(text)
    except SyntaxError:
        return set()
    mods, rel = set(), list(PurePosixPath(cur_path).parent.parts)
    for node in ast.walk(tree):
        if isinstance(node, ast.Import):
            for alias in node.names:
                parts = alias.name.split('.')
                mods.update('.'.join(parts[:i]) for i in range(1, len(parts) + 1))
        elif isinstance(node, ast.ImportFrom):
            prefix = (rel[:max(0, len(rel) - (node.level - 1))] if node.level else []) + (node.module.split('.') if node.module else [])
            mods.update('.'.join(prefix[:i]) for i in range(1, len(prefix) + 1))
            mods.update('.'.join(prefix + [a.name]) for a in node.names if a.name != '*')
    return mods


def resolve_js_path(base_dir, spec, tracked):
    joined = posixpath.normpath(posixpath.join(base_dir, spec) if base_dir else spec)
    roots = [joined]
    if '/dist/' in ('/' + joined):
        head, _, tail = joined.partition('/dist/') if '/dist/' in joined else ('', '', joined.removeprefix('dist/'))
        sub = tail.removeprefix('check/') if tail.startswith('check/') else ''
        for rel in (tail, *((sub,) if sub else ())):
            roots += [posixpath.join(head, rel) if head else rel, posixpath.join(head, 'src', rel) if head else 'src/' + rel]
    for cand in roots:
        if cand in tracked:
            return cand
        stem = next((cand[:-len(e)] for e in JS_EXTS if cand.endswith(e)), cand)
        for probe in (p for ext in JS_SRC_EXTS for p in (stem + ext, stem + '/index' + ext)):
            if probe in tracked:
                return probe
    return None


def collect_dependencies(test_path, base, tracked, pkgs, py_index):
    by_mod, by_dir = py_index
    pkg_roots = sorted({parent_dir(p) for p in tracked if PurePosixPath(p).name == 'package.json'}, key=len, reverse=True)
    test_anc = next((r for r in pkg_roots if is_ancestor(r, test_path)), '')
    queue, seen, deps, pkg_dirs = collections.deque([test_path]), {test_path}, set(), set()

    def add(path):
        deps.add(path)
        if path not in seen and not is_doc_file(path) and len(seen) < 256:
            seen.add(path)
            queue.append(path)

    while queue:
        cur = queue.popleft()
        cur_dir, text = parent_dir(cur), blob_text(base, cur) or ''
        anc = next((r for r in pkg_roots if is_ancestor(r, cur)), '')
        for tok in PATH_TOKEN_RE.findall(text):
            cands = [posixpath.normpath(posixpath.join(cur_dir, tok) if cur_dir else tok)]
            if not tok.startswith(('./', '../')):
                cands += [posixpath.normpath(tok), *([posixpath.normpath(posixpath.join(anc, tok))] if anc else [])]
            for cand in cands:
                if cand in tracked:
                    add(cand)
                    break
                if '/dist/' in ('/' + cand) and (hit := resolve_js_path('', cand, tracked)):
                    add(hit)
                    break
        if cur.endswith('.py'):
            for mod in python_imports(text, cur):
                for hit in (*by_mod.get(mod, ()), *(by_dir.get((cur_dir, mod), ()) if '.' not in mod else ())):
                    add(hit)
        if PurePosixPath(cur).suffix.lower() in JS_EXTS:
            for spec in JS_IMPORT_RE.findall(text):
                if spec.startswith('.'):
                    if hit := resolve_js_path(cur_dir, spec, tracked) or resolve_js_path(anc, spec, tracked):
                        add(hit)
                    continue
                if spec == 'vite' or spec.startswith('vite/'):
                    for root in {anc, test_anc}:
                        for cfg in VITE_CONFIG_NAMES:
                            if (hit := posixpath.join(root, cfg) if root else cfg) in tracked:
                                add(hit)
                    continue
                for pkg_name, (pkg_dir, entries) in pkgs.items():
                    if spec == pkg_name or spec.startswith(pkg_name + '/'):
                        sub = spec[len(pkg_name) + 1:]
                        if sub and (hit := resolve_js_path(pkg_dir, sub, tracked)):
                            add(hit)
                        elif entries:
                            for entry in entries:
                                add(entry)
                        else:
                            pkg_dirs.add(pkg_dir)
    return deps, pkg_dirs


def test_covers_file(test_path, changed_file, deps, pkg_dirs, covers_maps):
    if changed_file == test_path or changed_file in deps or (
            PurePosixPath(changed_file).name in SHARED_CONFIG_NAMES and is_ancestor(parent_dir(changed_file), test_path)):
        return True
    for map_dir, mapping in covers_maps:
        if is_ancestor(map_dir, test_path) and changed_file in mapping and test_path in mapping[changed_file]:
            return True
    return bool(not is_doc_file(changed_file) and not is_test_file(changed_file)
                and any(is_ancestor(pkg_dir, changed_file) for pkg_dir in pkg_dirs))


def covered_files(tests, changed, base):
    if not changed:
        return []
    tracked = tree_files(base)
    if any(test not in tracked for test in tests):
        return list(changed)
    covers_maps, pkgs, py_index, hit = load_covers_maps(base, tracked), workspace_packages(base, tracked), build_py_index(tracked), []
    for test in tests:
        deps, pkg_dirs = collect_dependencies(test, base, tracked, pkgs, py_index)
        hit.extend(path for path in changed if path not in hit and test_covers_file(test, path, deps, pkg_dirs, covers_maps))
    return hit


def main():
    parser = argparse.ArgumentParser(description='Say whether a PR may merge: exit 3 while the newest main-check result '
                                                 'on the default branch is a failure that covers the PR, unless the PR fixes its issue.')
    parser.add_argument('--repo', required=True)
    parser.add_argument('--pr', required=True)
    parser.add_argument('--base')
    parser.add_argument('--head')
    args = parser.parse_args()
    try:
        entry = last_commit(commits(args.repo))
        broken = entry.get('result') or {}
        if broken.get('state') != FAILED:
            return 0
        url = broken.get('targetUrl') or ''
        pull = ask(PULL, args.repo, '.data.repository.pullRequest | {title, closes: [.closingIssuesReferences.nodes[].url]}', '-F', 'pr=' + args.pr)
    except (subprocess.CalledProcessError, ValueError, KeyError) as error:
        print(f'main-check: could not read the result on main: {error}', file=sys.stderr)
        return 1
    if url and fixes(pull, url):
        return 0
    failed_sha = entry.get('sha')
    tests = failed_tests(broken, args.repo, failed_sha)
    if tests and args.base and args.head:
        try:
            cov_ref = failed_sha if failed_sha and not subprocess.run(['git', '-c', 'core.hooksPath=/dev/null', 'cat-file', '-e', f'{failed_sha}^{{commit}}'], capture_output=True).returncode else args.base
            hit = covered_files(tests, pr_changed_files(args.base, args.head), cov_ref)
        except (subprocess.CalledProcessError, OSError, ValueError) as error:
            print(f'main-check: could not compare failing tests with PR files: {error}', file=sys.stderr)
            return 1
        if not hit:
            print(f'main-check: main fails in {", ".join(tests)}, which does not cover this PR; allowing merge', file=sys.stderr)
            return 0
        print(f'main-check: main fails in {", ".join(tests)}, which covers {", ".join(hit)}; only the fix merges: {url or "no issue was filed yet"}', file=sys.stderr)
        return 3
    print(f'main-check: main fails its full check; only the fix merges: {url or "no issue was filed yet"}', file=sys.stderr)
    return 3


if __name__ == '__main__':
    sys.exit(main())
