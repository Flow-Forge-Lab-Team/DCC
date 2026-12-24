#!/usr/bin/env python3
import argparse
import json
import re
import subprocess
import sys

CONTEXT = 'main-check'
PASSED, FAILED = 'SUCCESS', 'FAILURE'
QUERY = '''query($owner:String!,$name:String!){repository(owner:$owner,name:$name){defaultBranchRef{target{
... on Commit{history(first:100){nodes{oid messageHeadline status{context(name:"main-check"){
state targetUrl createdAt}}}}}}}}}'''
PULL = '''query($owner:String!,$name:String!,$pr:Int!){repository(owner:$owner,name:$name){pullRequest(number:$pr){
title closingIssuesReferences(first:100){nodes{url}}}}}'''


def gh(*args):
    return subprocess.run(['gh', 'api', *args], check=True, capture_output=True, text=True, encoding='utf-8').stdout


def ask(query, repo, jq, *fields):
    owner, name = repo.split('/')
    return json.loads(gh('graphql', '-f', 'query=' + query, '-f', 'owner=' + owner, '-f', 'name=' + name, *fields,
                         '--jq', jq))


def commits(repo):
    nodes = ask(QUERY, repo, '.data.repository.defaultBranchRef.target.history.nodes // []')
    return [{'sha': node['oid'], 'subject': node['messageHeadline'],
             'result': (node['status'] or {}).get('context') or {}} for node in nodes]


def last_result(history):
    return next((commit['result'] for commit in history if commit['result'].get('state') in (PASSED, FAILED)), {})


def issue_key(url):
    linear = re.search(r'/issue/([A-Z][A-Z0-9]*-\d+)', url)
    return linear.group(1) if linear else '#' + url.rstrip('/').rsplit('/', 1)[-1]


def fixes(pull, url):
    key = issue_key(url)
    if key.startswith('#'):
        return url.lower() in [closed.lower() for closed in pull.get('closes', [])]
    keys = re.match(r'[A-Z][A-Z0-9]*-\d+(?:[,\s]+[A-Z][A-Z0-9]*-\d+)*(?=\s*:)', pull['title'])
    return bool(keys) and key in re.split(r'[,\s]+', keys.group())


def main():
    parser = argparse.ArgumentParser(description='Say whether a PR may merge: exit 3 while the newest main-check result '
                                                 'on the default branch is a failure, unless the PR fixes its issue.')
    parser.add_argument('--repo', required=True)
    parser.add_argument('--pr', required=True)
    args = parser.parse_args()
    try:
        broken = last_result(commits(args.repo))
        if broken.get('state') != FAILED:
            return 0
        url = broken.get('targetUrl') or ''
        pull = ask(PULL, args.repo, '.data.repository.pullRequest | {title, closes: [.closingIssuesReferences.nodes[].url]}',
                   '-F', 'pr=' + args.pr)
    except (subprocess.CalledProcessError, ValueError, KeyError) as error:
        print(f'main-check: could not read the result on main: {error}', file=sys.stderr)
        return 1
    if url and fixes(pull, url):
        return 0
    print(f'main-check: main fails its full check; only the fix merges: {url or "no issue was filed yet"}', file=sys.stderr)
    return 3


if __name__ == '__main__':
    sys.exit(main())
