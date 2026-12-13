"""Find open PRs that have stalled, and say when a PR branch needs updating.

``list`` reads every open PR in the repo and sorts each into one bucket:

- ``active``: something happened on it within ``--idle-hours``.
- ``resume``: idle, linked to an issue, no open claim and no pause; a
  continuation run (``start-work <issue>``) can pick it up.
- ``stale-claim``: idle, but a run still holds the issue's claim. Taking it
  over is an override, which needs the owner's go.
- ``owner``: idle and waiting on the owner (a ``needs-input`` or
  ``handoff:`` label, or the last run released its claim as ``paused``,
  ``stopped`` or ``handed off``). ``needs-pc`` waits for a PC check unless
  the newest PC result for the current head is a fail: that is fix work, and
  a ``paused`` release before that fail (the wait for the PC) no longer
  holds it.
- ``needs-handoff``: idle and linked to a Linear issue whose Current
  handoff was not passed in, or is not valid.
- ``unlinked``: idle, but neither the body nor the title names an issue, so
  no run can continue it.
- ``draft``: idle draft PRs, listed only.

A PR is linked to a GitHub issue by a closing keyword in its body
(``Closes #<n>``), else to Linear issues by keys that start its title
(``KEY-1: summary`` or ``KEY-1, KEY-2: summary``). Linear has no claim
comments: ``--handoffs`` takes a JSON file of ``handoff.py show`` outputs
keyed by issue key, and each key's handoff decides the bucket. Only a valid,
``ready`` handoff for an ``agent`` resumes; ``in-progress`` is a stale claim;
an ``owner`` or ``external`` actor, ``waiting`` or ``blocked`` is ``owner``.
A PR with several keys takes the strictest of them.

Idle PRs come oldest first. Nothing is posted or changed.

``update-needed`` reads one PR's ``mergeable_state`` and says whether its
branch must be updated before merge: only on a conflict (``dirty``) or when
the repo requires up-to-date branches (``behind``). A default branch that
merely moved is not a reason to rebase.

Standard library plus ``gh`` only, so it runs on either checkout; it
never reads Linear.
"""
import argparse
import json
import re
import sys
import time
from datetime import datetime, timezone

import issue_claim

CLOSES = re.compile(
    r"\b(?:close[sd]?|fix(?:e[sd])?|resolve[sd]?)\s+#(\d+)\b", re.IGNORECASE)
LINEAR_TITLE = re.compile(
    r"^\s*([A-Z][A-Z0-9]*-\d+(?:\s*,\s*[A-Z][A-Z0-9]*-\d+)*)\s*:")
LINEAR_KEY = re.compile(r"[A-Z][A-Z0-9]*-\d+")
OWNER_LABELS = ("needs-input", "needs-greg", "needs-pc")
OWNER_LABEL_PREFIXES = ("handoff:",)
OWNER_RELEASES = ("paused", "stopped", "handed off")
UPDATE_STATES = {"dirty": "conflict with the default branch",
                 "behind": "the repo requires an up-to-date branch"}


class SweepError(Exception):
    pass


def _time(text):
    return datetime.fromisoformat(text.replace("Z", "+00:00")) if text else None


def linked_issue(body):
    match = CLOSES.search(body or "")
    return int(match.group(1)) if match else None


def linear_keys(title):
    """Linear keys that start a PR title, in order, else an empty list."""
    match = LINEAR_TITLE.match(title or "")
    return LINEAR_KEY.findall(match.group(1)) if match else []


def handoff_bucket(entry):
    """Return (bucket, why) for one key's ``handoff.py show`` output."""
    if not isinstance(entry, dict) or entry.get("status") != "valid":
        status = entry.get("status") if isinstance(entry, dict) else None
        return "needs-handoff", f"handoff {status or 'not given'}"
    handoff = entry.get("handoff") or {}
    actor, state = handoff.get("actor"), handoff.get("state")
    if state == "in-progress":
        return "stale-claim", f"handoff in-progress ({actor})"
    if actor != "agent" or state != "ready":
        return "owner", f"handoff {state} for {actor}"
    return "resume", None


# A PR with several keys takes the strictest bucket among them.
HANDOFF_ORDER = ("stale-claim", "owner", "needs-handoff", "resume")


def last_release(comments):
    """Return the holder's disposition, ignoring a loser's cleanup release."""
    return _last_release(comments)[0]


def _last_release(comments):
    """Return (disposition, released-at) of the holder's newest release."""
    latest, latest_at = None, None
    history = []
    for comment in sorted(comments, key=lambda c: (c.get("created_at") or "",
                                                   c.get("id") or 0)):
        lines = (comment.get("body") or "").splitlines()
        if lines and lines[0].startswith("Claim released: "):
            run = lines[0].split(": ", 1)[1].strip()
            current = issue_claim.holder(history)
            reason = issue_claim._field(lines, "Reason") or ""
            if current and current["run"] == run and reason != "lost race":
                latest, latest_at = reason, _time(comment.get("created_at"))
        history.append(comment)
    return latest, latest_at


def last_activity(pr, checks):
    times = [_time(pr.get("updated_at"))]
    times += [_time(c.get("completed_at") or c.get("started_at"))
              for c in checks]
    return max(t for t in times if t)


def check_state(checks):
    if not checks:
        return "none"
    if any(c.get("status") != "completed" for c in checks):
        return "pending"
    bad = {"failure", "timed_out", "cancelled", "action_required"}
    if any(c.get("conclusion") in bad for c in checks):
        return "failed"
    return "passed"


def pc_result(comments, head):
    """Newest person-posted PC pass/fail naming this full head, else none.

    Mirrors ``review-gate.sh pc``.
    """
    return _pc_newest(comments, head)[0]


def _pc_newest(comments, head):
    """Return (result, posted-at) of the newest PC result for this head."""
    result, at = "none", None
    for comment in comments or []:
        if (comment.get("user") or {}).get("type") != "User":
            continue
        lines = [line.rstrip("\r") for line in
                 (comment.get("body") or "").split("\n")]
        if not head or f"Head: {head}" not in lines:
            continue
        if "PC check: pass" in lines:
            result, at = "pass", _time(comment.get("created_at"))
        elif "PC check: fail" in lines:
            result, at = "fail", _time(comment.get("created_at"))
    return result, at


def classify(pr, checks, issue, comments, issue_labels, now, idle_hours,
             pr_comments=None, keys=(), handoffs=None):
    """Return one row for an open PR; pure, so tests can drive it.

    ``issue`` is a GitHub issue number; ``keys`` are Linear keys, used only
    when ``issue`` is None, with ``handoffs`` keyed by those keys.
    """
    keys = [] if issue is not None else list(keys)
    labels = {l["name"] for l in pr.get("labels") or []} | set(issue_labels)
    held = labels & set(OWNER_LABELS)
    failed_at = None
    if held == {"needs-pc"}:
        result, at = _pc_newest(pr_comments, (pr.get("head") or {}).get("sha"))
        if result == "fail":
            held, failed_at = set(), at  # a current-head PC fail is fix work
    released, released_at = _last_release(comments)
    # A "paused" release before that fail was the wait for the PC check, so
    # the fail answers it. "stopped" and "handed off" stay owner holds.
    pc_answered = bool(released == "paused" and failed_at and released_at
                       and failed_at > released_at)
    idle = (now - last_activity(pr, checks)).total_seconds() / 3600
    row = {
        "pr": pr["number"],
        "title": pr.get("title"),
        "issue": issue,
        "head": (pr.get("head") or {}).get("sha"),
        "idle_hours": round(idle, 1),
        "checks": check_state(checks),
        "tracker": "github" if issue is not None else
                   ("linear" if keys else None),
    }
    if keys:
        row["keys"] = keys
    if idle < idle_hours:
        row["bucket"] = "active"
    elif pr.get("draft"):
        row["bucket"] = "draft"
    elif issue is None and not keys:
        row["bucket"] = "unlinked"
    elif (held or
          any(l.startswith(OWNER_LABEL_PREFIXES) for l in labels)):
        row["bucket"] = "owner"
        row["why"] = "label: " + ", ".join(sorted(labels))
    elif keys:
        verdicts = [(key,) + handoff_bucket((handoffs or {}).get(key))
                    for key in keys]
        key, bucket, why = min(
            verdicts, key=lambda v: HANDOFF_ORDER.index(v[1]))
        row["bucket"] = bucket
        if why:
            row["why"] = f"{key}: {why}"
    elif issue_claim.open_claims(comments):
        held = issue_claim.holder(comments)
        row["bucket"] = "stale-claim"
        row["why"] = f"run {held['run']} ({held['session']}) holds the claim"
    elif released in OWNER_RELEASES and not pc_answered:
        row["bucket"] = "owner"
        row["why"] = f"last run released its claim: {released}"
    else:
        row["bucket"] = "resume"
    return row


def _run(argv):
    try:
        return issue_claim._run(argv)
    except issue_claim.ClaimError as error:
        raise SweepError(str(error))


def _items(path, key=None):
    jq = f".{key}[]" if key else ".[]"
    out = _run(["gh", "api", "--paginate", path, "--jq", jq])
    return [json.loads(line) for line in out.splitlines() if line.strip()]


def _read_prs(repo):
    return _items(f"repos/{repo}/pulls?state=open&per_page=100")


def _read_checks(repo, sha):
    return _items(f"repos/{repo}/commits/{sha}/check-runs?per_page=100",
                  key="check_runs")


def _read_issue_labels(repo, issue):
    return [l["name"] for l in
            _items(f"repos/{repo}/issues/{issue}/labels?per_page=100")]


def _read_comments(repo, issue):
    try:
        return issue_claim._read(repo, issue)
    except issue_claim.ClaimError as error:
        raise SweepError(str(error))


def _read_pr(repo, pr):
    return json.loads(_run(["gh", "api", f"repos/{repo}/pulls/{pr}"]))


ORDER = ["resume", "stale-claim", "owner", "needs-handoff", "unlinked",
         "draft", "active"]


def _issues(row):
    """The issues a row is linked to: a GitHub number or Linear keys."""
    if row.get("issue") is not None:
        return {row["issue"]}
    return set(row.get("keys") or ())


def select(rows, credits_available=True):
    """Choose at most three oldest eligible issues; never dispatch work.

    A row is eligible only when every issue it carries is eligible: no
    ineligible peer PR holds any of them and none is already selected.
    """
    if not credits_available:
        return []
    blocked = set()
    for row in rows:
        if row["bucket"] != "resume":
            blocked |= _issues(row)
    selected, seen = [], set()
    for row in sorted(rows, key=lambda r: -r["idle_hours"]):
        issues = _issues(row)
        if (row["bucket"] == "resume" and issues
                and not issues & (seen | blocked)
                and len(seen | issues) <= 3):
            selected.append(row)
            seen |= issues
            if len(seen) == 3:
                break
    return selected


def read_handoffs(path):
    """Read ``{key: handoff.py show output}`` from a JSON file."""
    try:
        with open(path, encoding="utf-8-sig") as handle:
            data = json.load(handle)
    except (OSError, ValueError) as error:
        raise SweepError(f"cannot read handoffs from {path}: {error}")
    if not isinstance(data, dict):
        raise SweepError(f"handoffs in {path} must be a JSON object by key")
    return data


def sweep(repo, idle_hours, now, handoffs=None):
    rows = []
    for pr in _read_prs(repo):
        issue = linked_issue(pr.get("body"))
        keys = linear_keys(pr.get("title")) if issue is None else []
        checks = _read_checks(repo, pr["head"]["sha"])
        comments = _read_comments(repo, issue) if issue else []
        labels = _read_issue_labels(repo, issue) if issue else []
        pr_comments = None
        if "needs-pc" in {l["name"] for l in pr.get("labels") or []}:
            pr_comments = _read_comments(repo, pr["number"])
        rows.append(classify(pr, checks, issue, comments, labels, now,
                             idle_hours, pr_comments=pr_comments, keys=keys,
                             handoffs=handoffs))
    rows.sort(key=lambda r: (ORDER.index(r["bucket"]), -r["idle_hours"]))
    counts = {b: sum(r["bucket"] == b for r in rows) for b in ORDER}
    return {"idle_hours": idle_hours, "counts": counts, "prs": rows, "selected": select(rows)}


def update_needed(state):
    """Return (update?, reason) for a REST ``mergeable_state``."""
    if state in UPDATE_STATES:
        return True, UPDATE_STATES[state]
    if state in (None, "unknown"):
        return False, "GitHub has not computed mergeability; read it again"
    return False, "no conflict and no up-to-date rule; merge as is"


def read_update(repo, pr, tries=4, wait=3.0, sleep=time.sleep):
    state = None
    for attempt in range(tries):
        state = _read_pr(repo, pr).get("mergeable_state")
        if state not in (None, "unknown"):
            break
        if attempt + 1 < tries:
            sleep(wait)
    update, reason = update_needed(state)
    return {"pr": pr, "mergeable_state": state, "update": update,
            "reason": reason}


def main(argv=None, now=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = parser.add_subparsers(dest="command", required=True)
    find = sub.add_parser("list", help="sort open PRs into buckets")
    find.add_argument("--idle-hours", type=float, default=2.0,
                      help="hours without activity before a PR counts "
                           "as stalled (default 2)")
    find.add_argument("--handoffs", metavar="FILE",
                      help="JSON object of `handoff.py show` outputs keyed "
                           "by Linear issue key")
    find.add_argument("--repo", default="{owner}/{repo}",
                      help="owner/name (default: this checkout's remote)")
    need = sub.add_parser("update-needed",
                          help="say whether a PR branch must be updated")
    need.add_argument("--pr", required=True, type=int)
    need.add_argument("--repo", default="{owner}/{repo}",
                      help="owner/name (default: this checkout's remote)")
    args = parser.parse_args(argv)
    try:
        if args.command == "list":
            if args.idle_hours <= 0:
                parser.error("--idle-hours must be above 0")
            handoffs = read_handoffs(args.handoffs) if args.handoffs else None
            result = sweep(args.repo, args.idle_hours,
                           now or datetime.now(timezone.utc), handoffs)
        else:
            result = read_update(args.repo, args.pr)
    except SweepError as error:
        print(f"pr_sweep: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
