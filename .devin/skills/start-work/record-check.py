#!/usr/bin/env python3
"""Check the load-bearing Risk: high cross-family rule from the PR's council record.

The review gate calls this once it has verified the commit status digest
matches the PR comment's council record:

    printf '%s\\n' "$record_line" | python3 -I -B record-check.py <owner/name> <pr>

Non-Risk: high PRs return `ok` immediately without reading the seat table. When
`Risk: high` appears in the PR body or council intent, this checks via the
default branch's `council-table.json` that a non-set-aside verdict came from a
reviewer family outside the builder's families (`one-family` hold if not).
Exits 0 (`ok`), 1 (`one-family: ...`), or 2 (`gh-error`).
"""
import json
import re
import subprocess
import sys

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


class Failed(Exception):
    """GitHub could not answer: the gate reads gh-error."""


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
        """A `Risk: high` line in the issue the council was given or in the PR body."""
        intent = str(self.council.get('intent') or '').replace('\r\n', '\n').replace('\r', '\n')
        return bool(RISK_LINE.search(intent) or RISK_LINE.search(self.body()))


def one_family(record):
    """R5 and R6: a Risk: high change needs a reviewer from outside the builder's families."""
    if not record.risk_high():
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
    return 'one-family: builder %s, reviewers %s' % (
        '+'.join(token(family) for family in sorted(builder)) or 'unknown',
        '+'.join(token(family) for family in sorted(reviewed)) or 'none')


def check(record):
    return one_family(record)


def main():
    repo, pr = sys.argv[1], sys.argv[2]
    try:
        line = sys.stdin.buffer.read().decode('utf-8').split('\n')[0].rstrip('\r')
        reason = check(Record(repo, pr, line))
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
