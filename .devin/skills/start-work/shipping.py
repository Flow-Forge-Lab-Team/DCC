import argparse
import json
import math
import re
import sqlite3
import statistics
import sys
import time
import uuid
from collections import defaultdict
from contextlib import closing
from pathlib import Path


EVENTS = ('start', 'draft', 'council', 'pass', 'ask', 'reply', 'gate', 'merged')
STAGES = ('build', 'open', 'review', 'owner', 'landing', 'total')


def intervals(events):
    times = defaultdict(list)
    waiting = None
    owner = 0
    paired = True
    reviewing = False
    for event, at in events:
        times[event].append(at)
        if event in ('council', 'pass'):
            reviewing = event == 'council'
        if event == 'ask':
            if waiting is None:
                waiting = at
        elif event == 'reply':
            if waiting is None or at < waiting:
                paired = False
            else:
                owner += at - waiting
                waiting = None
        if event == 'merged':
            break

    def span(start, stop, index=0):
        if times[start] and times[stop]:
            seconds = times[stop][-1] - times[start][index]
            if seconds >= 0:
                return seconds / 60
        return None

    review = span('council', 'pass')
    if reviewing:
        review = None
    return dict(build=span('start', 'draft'), open=span('draft', 'merged'),
                review=review, owner=owner / 60 if paired and waiting is None and times['ask'] else None,
                landing=span('gate', 'merged', -1), total=span('start', 'merged'))


def report(rows):
    grouped = defaultdict(list)
    for key, event, at in rows:
        grouped[key].append((event, at))
    minutes = {key: intervals(events) for key, events in grouped.items()}
    samples = {stage: sorted(item[stage] for item in minutes.values() if item[stage] is not None)
               for stage in STAGES}
    totals = samples['total']
    return dict(minutes=minutes, counts={k: len(v) for k, v in samples.items()},
                medians={k: statistics.median(v) if v else None for k, v in samples.items()},
                p90_total=totals[math.ceil(.9 * len(totals)) - 1] if totals else None,
                within_hour_pct=100 * sum(v <= 60 for v in totals) / len(totals) if totals else None)


def record(root, run, key=None, event=None):
    root.mkdir(mode=0o700, parents=True, exist_ok=True)
    with closing(sqlite3.connect(root / 'events.sqlite', timeout=1)) as db, db:
        db.execute('CREATE TABLE IF NOT EXISTS events (run TEXT, issue TEXT, stage TEXT, at REAL)')
        if event:
            db.execute('INSERT INTO events VALUES (?, ?, ?, ?)', (run, key, event, time.time()))
        return report(db.execute('SELECT issue, stage, at FROM events WHERE run=? ORDER BY rowid', (run,)))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('run', nargs='?')
    parser.add_argument('issue', nargs='?')
    parser.add_argument('event', nargs='?', choices=EVENTS)
    args = parser.parse_args()
    if not args.run:
        print(uuid.uuid4().hex)
        return
    if not re.fullmatch('[a-f0-9]{32}', args.run):
        parser.error('expected the generated run token')
    if args.issue is not None and (not args.event or not re.fullmatch(r'(?:[A-Z][A-Z0-9]*-)?[0-9]+', args.issue)):
        parser.error('supply a tracker key or issue number and a stage')
    try:
        root = Path.home() / '.local/state/agent-work/shipping'
        summary = record(root, args.run, args.issue, args.event)
        if not args.event:
            print(json.dumps(summary))
    except (OSError, RuntimeError, sqlite3.Error) as exc:
        print(f'Shipping timing unavailable ({type(exc).__name__})', file=sys.stderr)


if __name__ == '__main__':
    main()
