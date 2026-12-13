"""Claim an issue before a run starts, and read or release claims.

Claims and releases are issue comments, so both machines and every harness
can read them. A claim stays open until a ``Claim released:`` comment names
its run id or a later claim names it under ``Overrides:``; the holder is the
earliest open claim.

``status`` prints the holder and every open claim. ``claim`` refuses a taken
issue (exit 3) unless ``--override`` passes after the owner's explicit go;
it posts its claim, re-reads, and releases with ``lost race`` when another
claim holds. ``release`` posts the release for a run id.

Standard library only, so it runs on either checkout.
"""
import argparse
import json
import shutil
import subprocess
import sys
import uuid
from datetime import datetime, timezone

REASONS = ["merged", "paused", "stopped", "handed off", "lost race", "done", "review waiting", "retryable"]


class ClaimError(Exception):
    pass


def _field(lines, name):
    for line in lines:
        if line.startswith(f"{name}: "):
            return line.split(": ", 1)[1].strip()
    return None


def parse(comments):
    """Return (claims, released run ids) from issue comment dicts."""
    claims = []
    released = set()
    for comment in comments:
        lines = (comment.get("body") or "").splitlines()
        if not lines:
            continue
        if lines[0].startswith("Claim released: "):
            released.add(lines[0].split(": ", 1)[1].strip())
            continue
        if not lines[0].startswith("Claim: "):
            continue
        run = _field(lines, "Run")
        if not run:
            continue
        claims.append({
            "run": run,
            "host": lines[0].split(": ", 1)[1].strip(),
            "session": _field(lines, "Session"),
            "at": _field(lines, "At"),
            "overrides": [line.split(": ", 1)[1].strip() for line in lines
                          if line.startswith("Overrides: ")],
            "comment_id": comment.get("id"),
            "created_at": comment.get("created_at"),
        })
    return claims, released


def _key(claim):
    return (claim["created_at"] or "", claim["comment_id"] or 0)


def open_claims(comments):
    """Return claims not released and not overridden by a later claim."""
    claims, released = parse(comments)
    return [claim for claim in claims
            if claim["run"] not in released
            and not any(_key(other) > _key(claim) and
                        claim["run"] in other["overrides"]
                        for other in claims)]


def holder(comments):
    """Return the earliest open claim, or None."""
    open_ = open_claims(comments)
    return min(open_, key=_key) if open_ else None


def _read(repo, issue):
    return _gh_items(f"repos/{repo}/issues/{issue}/comments")


def _post(repo, issue, body):
    _run(["gh", "api", "-X", "POST",
          f"repos/{repo}/issues/{issue}/comments", "-f", f"body={body}"])


def _run(argv):
    exe = shutil.which(argv[0])
    if not exe:
        raise ClaimError(f"{argv[0]} is not on PATH")
    done = subprocess.run([exe, *argv[1:]], capture_output=True,
                          encoding="utf-8", errors="replace")
    if done.returncode:
        raise ClaimError(f"{' '.join(argv)} exited {done.returncode}: "
                         f"{done.stderr.strip()[:300]}")
    return done.stdout


def _gh_items(path):
    out = _run(["gh", "api", "--paginate", path, "--jq", ".[]"])
    return [json.loads(line) for line in out.splitlines() if line.strip()]


def claim(repo, issue, host, session, override):
    comments = _read(repo, issue)
    open_ = open_claims(comments)
    if open_ and not override:
        return 3, {"state": "taken", "holder": holder(comments)}
    run = uuid.uuid4().hex[:12]
    at = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    lines = [f"Claim: {host}", f"Run: {run}", f"Session: {session}",
             f"At: {at}"]
    if override:
        lines += [f"Overrides: {other['run']}" for other in open_]
    try:
        _post(repo, issue, "\n".join(lines))
        current = holder(_read(repo, issue))
    except ClaimError as error:
        try:
            _post(repo, issue,
                  f"Claim released: {run}\nReason: retryable")
        except ClaimError:
            raise ClaimError(f"claim {run} failed ({error}); could not "
                             f"release it; release run {run} by hand")
        raise ClaimError(f"claim {run} failed ({error}); released it")
    if current and current["run"] == run:
        return 0, {"state": "held", "run": run}
    try:
        _post(repo, issue, f"Claim released: {run}\nReason: lost race")
    except ClaimError as error:
        raise ClaimError(f"claim {run} lost the race but its release failed "
                         f"({error}); release run {run} by hand")
    return 3, {"state": "taken", "holder": current}


def release(repo, issue, run, reason):
    _post(repo, issue, f"Claim released: {run}\nReason: {reason}")
    return 0, {"released": run}


def status(repo, issue):
    comments = _read(repo, issue)
    return 0, {"holder": holder(comments), "open": open_claims(comments)}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = parser.add_subparsers(dest="command", required=True)
    take = sub.add_parser("claim", help="claim an issue")
    take.add_argument("--issue", required=True, type=int)
    take.add_argument("--host", required=True,
                      choices=["workstation", "off-workstation"])
    take.add_argument("--session", required=True,
                      help="<harness> <model>, e.g. 'devin swe-2'")
    take.add_argument("--override", action="store_true",
                      help="take over open claims after the owner's go")
    take.add_argument("--repo", default="{owner}/{repo}",
                      help="owner/name (default: this checkout's remote)")
    free = sub.add_parser("release", help="release a claim")
    free.add_argument("--issue", required=True, type=int)
    free.add_argument("--run", required=True, help="run id to release")
    free.add_argument("--reason", required=True, choices=REASONS)
    free.add_argument("--repo", default="{owner}/{repo}",
                      help="owner/name (default: this checkout's remote)")
    state = sub.add_parser("status", help="print the holder and open claims")
    state.add_argument("--issue", required=True, type=int)
    state.add_argument("--repo", default="{owner}/{repo}",
                       help="owner/name (default: this checkout's remote)")
    args = parser.parse_args(argv)
    try:
        if args.command == "claim":
            code, result = claim(args.repo, args.issue, args.host,
                                 args.session, args.override)
        elif args.command == "release":
            code, result = release(args.repo, args.issue, args.run,
                                   args.reason)
        else:
            code, result = status(args.repo, args.issue)
    except ClaimError as error:
        print(f"issue_claim: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, indent=1))
    return code


if __name__ == "__main__":
    sys.exit(main())
