#!/usr/bin/env python3
import argparse
import getpass
import http.client
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.request
from contextlib import suppress
from importlib.machinery import SourceFileLoader
from importlib.util import module_from_spec, spec_from_loader
from pathlib import Path

sys.dont_write_bytecode = True
COUNCIL = SourceFileLoader('start_work_council', str(Path(__file__).resolve().parents[2] / 'start-work/council'))
council = module_from_spec(spec_from_loader(COUNCIL.name, COUNCIL))
COUNCIL.exec_module(council)
handoff = council.beside('start_work_handoff', 'handoff.py')
Refuse = council.Refuse

LINEAR_URL = 'https://api.linear.app/graphql'
KEYCHAIN = ('linear-api-key-claude-code', 'linear-api-key-codex', 'linear-api-key-cursor', 'linear-api-key-grok')
STARTABLE = ('unstarted', 'started')
OWNER = ['step=planning', 'actor=owner', 'execution=any', 'state=ready']
BUILD = ['step=implementation', 'actor=agent', 'execution=any', 'state=ready',
         'next=Build the acceptance criteria through start-work.']

ANY_GOAL, ANY_CRITERION = '- Goal: x\n\n', 'AC1: x\n\n'
TITLE = re.compile(r'\s*(?:#[ \t]+|[*_]*title[*_]*[ \t]*:[*_]*[ \t]*)(\S.*)\n*', re.I)
NEEDS_PC = re.compile(r'[`*_]*(no\b.*|(yes|manual)\s*\(.*\S\s*(->|→)\s*[^\s)].*\))', re.I)
SIZE = re.compile(r'[`*_]*exception\s*\(\s*[^\s)].*\)', re.I)
HIGH_RISK = re.compile(r'[`*_]*high\b', re.I)
RISK_KIND = re.compile(r'\b(secrets?|credentials?|payments?|live client data|production deploy(?:ment)? config\w*|'
                       r'destructive migrations?|risky paths?)\b', re.I)
RISK_MEANS = ('high risk means secrets, payments, live client data, production deploy config, destructive migrations, '
              'or a risky path AGENTS.md names; anything else is normal risk, so leave the line out')

WHOLE, BARE = 'the whole file', 'bare'
DATA = 'json|jsonl|ya?ml|toml|csv|tsv|ini|cfg|txt|xml|plist|lock'
SUFFIX = ('(?:py|sh|bash|zsh|md|mdx|js|jsx|ts|tsx|mjs|cjs|css|scss|html|sql|swift|kt|java|go|rs|rb|php|c|h|cpp|cs|gd|'
          f'tscn|tf|ps1|psm1|bat|cmd|vue|svelte|{DATA})')
DATA_FILE = re.compile(rf'(^|/)(sync-hold|[^/]*\.({DATA}))$', re.I)
PATH = re.compile(rf'(?![/$@#<-]|origin/)[^\s:|<>=,;]*(/[^\s:|<>=,;]*|\.{SUFFIX})$|'
                  r'(Makefile|Dockerfile|Caddyfile|sync-hold|\.[a-z][\w-]+)$')
MENTION = re.compile(rf'`([^`]+)`|(?<![\w`/.@~-])((?:[\w.-]+/)*[\w.-]+\.{SUFFIX})(?![\w/`-])')
UNITS = re.compile(r'\s*\(((?:[^()]|\([^()]*\))*)\)')
NAME = re.compile(r'`([^`]+)`|"([^"]+)"|“([^”]+)”|\b(module docstring)\b|'
                  r'(?<![\w.])(\w+(?:\.\w+)+|\w*_\w+|\w+(?=\(\)))(?:\(\))?')
FILLER = re.compile(r'\b(the|and|a|an|new|only|its|in|of|sections?|functions?|class(es)?|methods?|helpers?|tests?|'
                    r'units?|changes?|changed|adds?|added)\b', re.I)
BULLET = r'\s*[-*+]\s'
FILES = re.compile(rf'^(?:{BULLET}+)?\s*[*_]*files[*_]*\s*:(.*(?:\n(?!\s*$|{BULLET}).+)*)', re.I | re.M)
UNCHANGED = re.compile(rf'(?:^(?:{BULLET}+)?\s*(?:edits\b.*\balongside|waits on)\b|(?<!`)\bregenerat\w*\s).*', re.I)


def unfenced(text):
    fence = None
    for line in text.splitlines():
        marker = re.match(r'(```|~~~)[^`]*$', line.strip())
        if marker and fence in (None, marker.group(1)):
            fence = None if fence else marker.group(1)
        elif not fence:
            yield line


def values_of(text, wanted):
    values, name = [], None
    for line in unfenced(text):
        heading = re.match(r'\s*#{1,6}\s+(\w*)()', line)
        field = heading or (None if re.match(BULLET, line) or line[:1].isspace() else
                            council.DECLARED.match(line) or council.HEADER.match(line))
        if field:
            name = field.group(1).lower()
        if name == wanted:
            values += [field.group(2)] if field else []
            values[-1] += '' if field else '\n' + line
    return [value.strip() for value in values]


def units_in(text, path):
    names = [next(filter(None, match.groups())) for match in NAME.finditer(text)]
    unnamed = re.search(r'[a-z]', FILLER.sub('', NAME.sub('', text)), re.I)
    constant = not path.endswith('.md') and any(re.fullmatch(r'[A-Z][A-Z0-9_]+', name) for name in names)
    if unnamed or constant or not (names or re.search(r'\bnew\b', text, re.I)):
        return WHOLE
    return {unit_name(name) for name in names}


def unit_name(raw):
    return re.sub(r'^[#\s]*(\d+\.\s+)?|\(.*\)$|[#\s]*$', '', raw).casefold()


def mentions_in(text):
    at = 0
    while match := MENTION.search(text, at):
        at = match.end()
        path = re.sub(r':\d+(-\d+)?$', '', match.group(1) or match.group(2)).removeprefix('./')
        if PATH.match(path):
            units = UNITS.match(text, at)
            if units:
                at = units.end()
                yield from ((moved, WHOLE) for moved, _ in mentions_in(units.group(1)))
            yield path, units_in(units.group(1), path) if units else BARE


def files_in(text):
    text = re.sub(r'https?://\S+', '', re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', text))
    text = re.sub(rf'\n(?!{BULLET}|\s*\n)\s*', ' ', text)
    found = {}
    for sentence in re.split(r'\n|(?<=\.)\s+(?=[A-Z`])', text):
        for path, units in mentions_in(UNCHANGED.sub('', sentence)):
            if not path.startswith('.agents/skills/'):
                found.setdefault(path, []).append(units)
    files = {}
    for path, mentions in found.items():
        named = [units for units in mentions if units != BARE]
        files[path] = WHOLE if not named or WHOLE in named or DATA_FILE.search(path) else set().union(*named)
    return files


def noted_files(text):
    notes = '\n'.join(values_of(text, 'notes'))
    entry = FILES.search(notes)
    if entry and re.match(r'[\s*_]*none\b', entry.group(1), re.I):
        return {}
    return files_in(entry.group(1) if entry else '') or files_in(notes) or None


def changed_files(text):
    files = noted_files(text)
    if files is None:
        wanted = values_of(text, 'goal') + values_of(text, 'acceptance criteria') + values_of(text, 'acceptance')
        files = files_in('\n'.join(wanted or unfenced(text)))
    return files


def shared_problems(text):
    problems = []
    for given, proof, bundle in ((ANY_CRITERION, False, False), (ANY_GOAL, False, False),
                                 (ANY_GOAL + ANY_CRITERION, True, False), (ANY_GOAL + ANY_CRITERION, False, True)):
        try:
            council.issue_intent(given + text, need_proof=proof, need_bundle=bundle)
        except Refuse as error:
            problems.append(str(error))
    return problems


def own_problems(text):
    problems = []
    count = sum(bool(council.CRITERION.match(line)) for line in unfenced(text))
    if not 3 <= count <= 7:
        problems.append(f'{count} acceptance criteria, not 3 to 7: split the issue, or fold it into a larger one')
    needs = values_of(text, 'needs pc')
    if len(needs) != 1 or not NEEDS_PC.match(' '.join(needs[0].split())):
        problems.append('give one `Needs PC:` line: no | yes (<PC command> -> <pass>) | manual (<step> -> <pass>)')
    if any(not SIZE.match(' '.join(value.split())) for value in values_of(text, 'size')):
        problems.append('`Size:` is only `Size: exception (<why>)`; otherwise leave the line out')
    if noted_files(text) is None:
        problems.append('Notes name no file: add "Files: `path` (`unit`, `unit`), ..." with what the issue changes, '
                        'or "Files: none" when it changes no repo')
    recorded = handoff.parse(text)
    if recorded['status'] not in (handoff.VALID, handoff.MISSING):
        problems.append(f'the Current handoff is {recorded["status"]} ({"; ".join(recorded["problems"])}): '
                        'delete that section and `create` writes a valid one')
    return problems


def holds_many(text):
    return sum(bool(council.GOAL_LINE.match(line)) for line in unfenced(text)) > 1


def check(text):
    title = [] if TITLE.match(text) else ['no title: start the file with "Title: <outcome in a few words>"']
    return title + shared_problems(text) + ([] if holds_many(text) else own_problems(text))


def sections_around(path):
    around, above = {}, []
    if path.endswith('.md') and Path(path).is_file():
        for line in unfenced(Path(path).read_text(encoding='utf-8')):
            if match := re.match(r'(#{1,6})\s+(.*)', line):
                above = [(level, name) for level, name in above if level < len(match.group(1))]
                around.setdefault(unit_name(match.group(2)), set()).update(name for _, name in above)
                above.append((len(match.group(1)), unit_name(match.group(2))))
    return around


def compare(mine, theirs):
    overlaps, alongside = {}, []
    for path, units in mine.items():
        for other, other_units in theirs.items():
            if path != other:
                if path.startswith(other.rstrip('/') + '/') or other.startswith(path.rstrip('/') + '/'):
                    overlaps[max(path, other, key=len)] = WHOLE
            elif WHOLE in (units, other_units):
                overlaps[path] = WHOLE
            else:
                around = sections_around(path)
                both = sorted({one for one in units for two in other_units
                               if one == two or one.startswith(two + '.') or two.startswith(one + '.')
                               or one in around.get(two, ()) or two in around.get(one, ())})
                if both:
                    overlaps[path] = ', '.join(both)
                else:
                    alongside.append(path)
    return overlaps, alongside


def issue_rows(data):
    while isinstance(data, dict):
        data = next((data[key] for key in ('data', 'issues', 'nodes') if key in data), None)
    rows = []
    for row in data if isinstance(data, list) else [None]:
        key = isinstance(row, dict) and (row.get('identifier') or row.get('number') and f'#{row["number"]}')
        if not key or not ('description' in row or 'body' in row):
            raise Refuse('--issues needs a JSON list of open issues, each with `identifier` or `number`, `title`, '
                         'and `description` or `body`', 2)
        state = row.get('state')
        if not isinstance(state, dict) or state.get('type', 'started') in STARTABLE:
            rows.append((key, row.get('title') or '', row.get('description') or row.get('body') or ''))
    return rows


def linear_key():
    key = os.environ.get('LINEAR_API_KEY', '').strip()
    for service in KEYCHAIN if sys.platform == 'darwin' else ():
        key = key or subprocess.run(['security', 'find-generic-password', '-a', getpass.getuser(), '-s', service, '-w'],
                                    capture_output=True, text=True).stdout.strip()
    if not key:
        raise Refuse('no Linear key in LINEAR_API_KEY or the Keychain: use `overlaps --issues <json>`, and create '
                     'what `create --dry-run` prints through the Linear connector', 2)
    return key


class Linear:
    def __init__(self, args):
        self.team, self.project, self.status = args.team, args.project, None
        self.key = linear_key()

    def ask(self, query, **variables):
        try:
            request = urllib.request.Request(
                LINEAR_URL, data=json.dumps({'query': query, 'variables': variables}).encode(),
                headers={'Authorization': self.key, 'Content-Type': 'application/json'})
            try:
                with urllib.request.urlopen(request, timeout=30) as response:
                    answer = json.load(response)
            except urllib.error.HTTPError as error:
                answer = json.load(error)
        except (OSError, ValueError, http.client.HTTPException):
            raise Refuse('Linear could not be reached, or gave no readable answer', 2) from None
        if not isinstance(answer, dict) or answer.get('errors') or not isinstance(answer.get('data'), dict):
            raise Refuse('Linear refused: ' + json.dumps(answer).replace(self.key, '***')[:500], 2)
        return answer['data']

    def open_issues(self):
        rows, page = [], {'hasNextPage': True, 'endCursor': None}
        while page['hasNextPage']:
            found = self.ask(
                'query($team: String!, $project: String!, $states: [String!], $after: String) { issues(first: 100, '
                'after: $after, filter: {team: {key: {eq: $team}}, project: {name: {eq: $project}}, state: {type: '
                '{in: $states}}}) { nodes { identifier title description } pageInfo { hasNextPage endCursor } } }',
                team=self.team, project=self.project, states=STARTABLE, after=page['endCursor'])['issues']
            rows, page = rows + found['nodes'], found['pageInfo']
        return rows

    def prepare(self, status, links):
        for _, key in links:
            self.ask('query($id: String!) { issue(id: $id) { id } }', id=key)
        teams = self.ask(
            'query($team: String!, $project: String!) { teams(filter: {key: {eq: $team}}) { nodes { id states { nodes '
            '{ id name } } projects(filter: {name: {eq: $project}}) { nodes { id } } } } }',
            team=self.team, project=self.project)['teams']['nodes']
        try:
            (team,), self.status = teams, status
            (project,), (state,) = team['projects']['nodes'], [state for state in team['states']['nodes']
                                                               if state['name'] == status]
        except ValueError:
            raise Refuse(f'Linear has no single team {self.team} with one project "{self.project}" and one status '
                         f'{status}', 2) from None
        self.place = {'teamId': team['id'], 'projectId': project['id'], 'stateId': state['id']}

    def create(self, title, body):
        made = self.ask('mutation($input: IssueCreateInput!) { issueCreate(input: $input) { issue { identifier url } } }',
                        input={**self.place, 'title': title, 'description': body})['issueCreate']['issue']
        return made['identifier'], made['url']

    def link(self, made, kind, key):
        self.ask('mutation($input: IssueRelationCreateInput!) { issueRelationCreate(input: $input) { success } }',
                 input={'issueId': key, 'relatedIssueId': made, 'type': kind})

    def read(self, made):
        issue = self.ask('query($id: String!) { issue(id: $id) { title description project { name } state { name } '
                         'inverseRelations(first: 100) { nodes { type issue { identifier } } } } }', id=made)['issue']
        placed = (issue['project'] or {}).get('name') == self.project and issue['state']['name'] == self.status
        return issue['title'], issue['description'] or '', placed, [
            (node['type'], node['issue']['identifier']) for node in issue['inverseRelations']['nodes']]

    def write(self, made, body):
        self.ask('mutation($id: String!, $input: IssueUpdateInput!) { issueUpdate(id: $id, input: $input) { success } }',
                 id=made, input={'description': body})


class GitHub:
    def __init__(self, args):
        self.repo, self.command = args.github, council.command('gh')
        if not self.command:
            raise Refuse('gh is not installed', 2)

    def gh(self, *args, body=None):
        return council.run([*self.command, *args], stdin=body).stdout

    def api(self, key, path='', *fields):
        try:
            return json.loads(self.gh('api', f'repos/{self.repo}/issues/{key[1:]}{path}', *fields) or '{}')
        except ValueError:
            raise Refuse('gh gave no readable answer', 2) from None

    def open_issues(self):
        return json.loads(self.gh('issue', 'list', '--repo', self.repo, '--state', 'open', '--limit', '1000',
                                  '--json', 'number,title,body'))

    def prepare(self, _status, links):
        for _, key in links:
            self.api(key)

    def create(self, title, body):
        url = self.gh('issue', 'create', '--repo', self.repo, '--title', title, '--body-file', '-', body=body).strip()
        return '#' + url.rsplit('/', 1)[-1], url

    def link(self, made, kind, key):
        if kind == 'blocks':
            self.api(made, '/dependencies/blocked_by', '-F', f'issue_id={self.api(key)["id"]}')

    def read(self, made):
        issue, blockers = self.api(made), self.api(made, '/dependencies/blocked_by')
        body = issue['body'] or ''
        return issue['title'], body, issue['state'] == 'open', [
            *(('blocks', f'#{blocker["number"]}') for blocker in blockers),
            *(('related', key) for key in re.findall(r'#\d+\b', body))]

    def write(self, made, body):
        self.gh('issue', 'edit', made[1:], '--repo', self.repo, '--body-file', '-', body=body)


def link_key(raw, github):
    key = '#' + raw.lstrip('#') if github else raw.upper()
    if not re.fullmatch(r'#\d+' if github else r'[A-Z][A-Z0-9]*-\d+', key):
        raise Refuse(f'{raw} is not an issue key of this tracker', 2)
    return key


def save_links(tracker, made, wanted):
    missing = wanted
    for _ in range(2):
        for link in missing:
            with suppress(Refuse):
                tracker.link(made, *link)
        with suppress(Refuse):
            saved = tracker.read(made)[3]
            missing = [link for link in missing if link not in saved]
    return missing


def differences(tracker, made, title, body):
    try:
        saved_title, saved_body, placed, _ = tracker.read(made)
    except Refuse as error:
        return [f'it could not be read back: {error}']
    same = handoff.parse(saved_body)['handoff'] == handoff.parse(body)['handoff']
    return check(f'Title: {saved_title}\n\n{saved_body}') + [problem for wrong, problem in (
        (saved_title != title, 'the title differs'), (not placed, 'it is not in the project and status asked for'),
        (not same, 'its handoff is not the one meant: set it by hand')) if wrong]


def risk_warnings(text):
    risks = [' '.join(value.split()) for value in values_of(text, 'risk')]
    return [f'warning: `Risk: {risk}` names no high-risk kind: {RISK_MEANS}'
            for risk in risks if HIGH_RISK.match(risk) and not RISK_KIND.search(risk)]


def cmd_check(args):
    text = args.file.read_text(encoding='utf-8')
    problems = check(text)
    print('\n'.join('- ' + problem for problem in problems) or 'check: ok' + (
        '; `create` adds the Current handoff' if handoff.parse(text)['status'] == handoff.MISSING else ''))
    print(''.join(warning + '\n' for warning in risk_warnings(text)), end='')
    return 2 if problems else 0


def cmd_overlaps(args):
    mine = changed_files(args.file.read_text(encoding='utf-8'))
    rows = issue_rows(json.loads(args.issues.read_text(encoding='utf-8')) if args.issues else
                      args.tracker(args).open_issues())
    flags, after = [], []
    for key, title, body in rows:
        theirs = changed_files(body)
        overlaps, alongside = compare(mine, theirs)
        if overlaps:
            print(f'{key} blocks: ' + '; '.join(f'{path} ({units})' for path, units in overlaps.items()) + f' | {title}')
            flags.append(f'--blocked-by {key.lstrip("#")}')
        elif alongside:
            print(f'{key} related: ' + ', '.join(alongside) + f' | {title}')
            flags.append(f'--related {key.lstrip("#")}')
            after.append('Add to Notes: Edits ' + ', '.join(f'`{path}`' for path in alongside)
                         + f' alongside {key}; no wait.')
        elif not theirs:
            after.append(f'{key} names no file, so it was not compared | {title}')
    print('\n'.join([*after, f'overlaps: {len(rows)} issues read, {len(mine)} files compared. '
                     + ('For create: ' + ' '.join(flags) if flags else 'None overlaps.')]))
    return 0


def cmd_create(args):
    text = args.file.read_text(encoding='utf-8')
    problems = check(text) + ['the file holds more than one issue: create them one at a time'] * holds_many(text)
    if problems:
        raise Refuse('nothing was created, the draft fails check:\n- ' + '\n- '.join(problems), 2)
    title, body = TITLE.match(text).group(1).strip(), TITLE.sub('', text, count=1)
    if args.question or handoff.parse(body)['status'] == handoff.MISSING:
        body = handoff.set_handoff(body, [*OWNER, 'next=' + args.question] if args.question else BUILD)[0]
    links = {link_key(raw, args.github): kind for kind, given in (('related', args.related), ('blocks', args.blocked_by))
             for raw in given}
    links = [(kind, key) for key, kind in links.items()]
    unnamed = [key for kind, key in links if kind == 'related' and not re.search(rf'{key}\b', body)]
    if args.github and unnamed:
        raise Refuse('GitHub has no related link, so name it in Notes as `overlaps` prints it: ' + ', '.join(unnamed), 2)
    status = 'Backlog' if args.backlog else 'Todo'
    if args.dry_run:
        print('\n'.join(['Dry run, nothing written.', f'Where: {args.github or f"{args.team}, {args.project}, {status}"}',
                         *(f'Link: {key} {kind} this issue' for kind, key in links), f'Title: {title}', '', body]))
        return 0
    tracker = args.tracker(args)
    tracker.prepare(status, links)
    try:
        made, url = tracker.create(title, body)
    except Refuse as error:
        raise Refuse(f'{error}\nThe issue may exist: look for "{title}" before running create again', 2) from None
    print(f'{made} {url}', flush=True)
    missing = save_links(tracker, made, links)
    failed = [f'the link "{key} {kind} {made}" did not read back after two tries' for kind, key in missing]
    if missing:
        ask = (args.question or '') + ''.join(f' Add the missing link: {key} {kind} this issue.' for kind, key in missing)
        body = handoff.set_handoff(body, [*OWNER, 'next=' + ask])[0]
        with suppress(Refuse):
            tracker.write(made, body)
    failed += differences(tracker, made, title, body)
    if failed:
        raise Refuse(f'{made} exists, so do not create it again, but:\n- ' + '\n- '.join(failed), 3)
    print('create: read back ok' + ''.join(f'; {key} {kind} it' for kind, key in links))
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(prog='issue.py', description='Check, compare and create one issue for start-work. '
                                     'Exit 2 refuses and names the fix; exit 3 created an issue that needs attention.')
    commands = parser.add_subparsers(dest='command', required=True)
    helps = {'check': 'name each problem of a draft and its fix; needs no key',
             'overlaps': 'compare the draft with the Todo and In Progress issues; run it in the repo',
             'create': 'add the handoff, create the issue, link it and read it all back'}
    checking, overlapping, creating = (commands.add_parser(name, help=about, description=about)
                                       for name, about in helps.items())
    for command, run in ((checking, cmd_check), (overlapping, cmd_overlaps), (creating, cmd_create)):
        command.set_defaults(run=run)
        command.add_argument('file', type=Path)
    for command in (overlapping, creating):
        command.add_argument('--team', help='Linear team key, with --project')
        source = command.add_mutually_exclusive_group(required=True)
        source.add_argument('--project', help='Linear project name')
        source.add_argument('--github', metavar='OWNER/NAME', help='a repo that uses GitHub Issues')
        if command is overlapping:
            source.add_argument('--issues', type=Path, metavar='JSON', help='a saved list of open issues; needs no key')
    creating.add_argument('--blocked-by', action='append', default=[], metavar='KEY', help='an issue it waits on')
    creating.add_argument('--related', action='append', default=[], metavar='KEY')
    creating.add_argument('--question', help='the undecided behaviour; hands the issue to the owner')
    creating.add_argument('--backlog', action='store_true', help='Linear only: Backlog instead of Todo')
    creating.add_argument('--dry-run', action='store_true', help='print what create would write; needs no key')
    args = parser.parse_args(argv)
    if args.command != 'check':
        args.tracker = GitHub if args.github else Linear
        if bool(args.project) != bool(args.team):
            parser.error('--team and --project go together')
    try:
        return args.run(args)
    except (Refuse, handoff.Refused, OSError, ValueError) as error:
        print(f'issue: {error}', file=sys.stderr)
        return 3 if getattr(error, 'code', 2) == 3 else 2


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    sys.stderr.reconfigure(encoding='utf-8')
    sys.exit(main())
