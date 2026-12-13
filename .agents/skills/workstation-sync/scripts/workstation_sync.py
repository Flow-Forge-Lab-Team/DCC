"""Verify the newest default branch before advancing a workstation checkout.

The registry is one JSON file per machine, ``{"repos": [<main checkout
paths>]}``. ``register`` adds a workstation main checkout, ``unregister``
removes it and ``list`` prints it.

``check`` fetches each repo, and when ``origin/<default>`` has new commits
it adds a detached worktree at that commit under the OS temp folder and
runs the profile's ``bootstrap`` (``{main}`` replaced), ``identifier_gate``
and the ``.agent/ci.yaml`` full tier (``ci.full_local``, else
``ci.full_checks``; legacy ``.agent/flow.yaml`` only when the new source is absent)
there, stopping at the first failure. It also records,
through ``gh``, merged PRs' ``Skipped off the workstation:`` lines,
labelled ``verify:workstation`` issues whose ``Merge:`` commit is in range,
and open ``handoff:workstation`` and ``needs-input`` issues. Results land
in ``<run-dir>/<repo>/check.json``.

``advance`` fast-forwards a passing repo's main checkout only when no
labelled issue is still in range and ``HEAD`` is unmoved, then removes the
temporary worktree. ``report`` writes ``<run-dir>/report.md``.

Standard library only, so it runs on either checkout.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import shlex
import subprocess
import sys
import tempfile
import urllib.parse
import uuid
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import repo_profile

TEMP_ROOT = Path(tempfile.gettempdir()) / "agent-skills-sync"


class SyncError(Exception):
    pass


def _git(main, *args, check=True):
    done = subprocess.run(["git", "-C", str(main), *args],
                          capture_output=True, text=True, encoding="utf-8",
                          errors="replace")
    if check and done.returncode:
        raise SyncError(f"git -C {main} {' '.join(args)} exited "
                        f"{done.returncode}: {done.stderr.strip()[:300]}")
    return done


def _origin_identity(main):
    """Resolve origin's host/owner/repo without exposing the raw URL."""
    url = _git(main, "remote", "get-url", "origin").stdout.strip()
    match = re.match(r"^git@([^:/]+):([^/]+)/([^/]+?)/?$", url)
    if match:
        host, owner, repo = match.groups()
    else:
        try:
            parts = urllib.parse.urlsplit(url)
        except ValueError:
            parts = None
        if (parts is None or parts.scheme not in ("https", "ssh")
                or not parts.hostname or parts.query or parts.fragment
                or parts.path.strip("/").count("/") != 1):
            raise SyncError(f"{main}: unsupported origin URL; expected "
                            f"an https or ssh owner/repo remote")
        host = parts.hostname
        owner, repo = parts.path.strip("/").split("/", 1)
    if repo.endswith(".git"):
        repo = repo[:-4]
    if not owner or not repo:
        raise SyncError(f"{main}: unsupported origin URL; expected an "
                        f"https or ssh owner/repo remote")
    return f"{host}/{owner}/{repo}"


def _gh(main, args):
    env = dict(os.environ)
    env["GH_HOST"], env["GH_REPO"] = _origin_identity(main).split("/", 1)
    done = subprocess.run(["gh", *args], cwd=str(main), env=env,
                          capture_output=True,
                          text=True, encoding="utf-8", errors="replace")
    if done.returncode:
        raise SyncError(f"gh {' '.join(args)} exited {done.returncode}: "
                        f"{done.stderr.strip()[:300]}")
    return done.stdout


def default_registry():
    if os.name == "nt":
        appdata = os.environ.get("APPDATA")
        if not appdata:
            raise SyncError("APPDATA is not set; pass --registry")
        return Path(appdata) / "agent-skills" / "workstation-sync.json"
    return Path.home() / ".config" / "agent-skills" / "workstation-sync.json"


def _load_registry(path):
    if not Path(path).is_file():
        return {"repos": []}
    data = json.loads(Path(path).read_text(encoding="utf-8"))
    if not isinstance(data, dict) or not isinstance(
            data.get("repos"), list):
        raise SyncError(f"{path}: expected {{\"repos\": [...]}}")
    return data


def _save_registry(path, data):
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_text(json.dumps(data, indent=1) + "\n",
                          encoding="utf-8")


def _posix(path):
    return Path(path).resolve().as_posix()


def _validate_checkout(repo):
    """Return the resolved main checkout, or raise SyncError."""
    main = Path(repo).resolve()
    if not main.is_dir() or _git_checkout(main) is None:
        raise SyncError(f"{repo}: not a git checkout")
    if repo_profile.main_checkout(main).resolve() != main:
        raise SyncError(f"{repo}: a worktree, not a main checkout")
    kind = repo_profile.host(main)
    if kind != "workstation":
        raise SyncError(f"{repo}: host is {kind}, not workstation")
    return main


def register(registry, repo):
    main = _validate_checkout(repo)
    data = _load_registry(registry)
    if _posix(main) not in data["repos"]:
        data["repos"].append(_posix(main))
    _save_registry(registry, data)
    return {"registered": _posix(main)}


def unregister(registry, repo):
    data = _load_registry(registry)
    path = _posix(repo)
    data["repos"] = [r for r in data["repos"] if r != path]
    _save_registry(registry, data)
    return {"unregistered": path}


def _git_checkout(path):
    done = _git(path, "rev-parse", "--git-dir", check=False)
    return done.stdout.strip() if done.returncode == 0 else None


def default_branch(main):
    done = _git(main, "symbolic-ref", "--short",
                "refs/remotes/origin/HEAD", check=False)
    if done.returncode or not done.stdout.strip().startswith("origin/"):
        raise SyncError(f"{main}: origin HEAD is not set; cannot name the "
                        f"default branch")
    return done.stdout.strip().split("/", 1)[1]


_UNSUPPORTED_TIER = object()


def _command_scalar(value):
    """Read a single-line string; refuse other YAML node forms."""
    value = value.strip()
    if not value or value.startswith("#"):
        return ""
    if value.startswith('"'):
        match = re.fullmatch(r'("(?:[^"\\]|\\.)*")\s*(?:#.*)?', value)
        if not match:
            return _UNSUPPORTED_TIER
        try:
            value = json.loads(match[1])
        except ValueError:
            return _UNSUPPORTED_TIER
    elif value.startswith("'"):
        match = re.fullmatch(r"('(?:[^']|'')*')\s*(?:#.*)?", value)
        if not match:
            return _UNSUPPORTED_TIER
        value = match[1][1:-1].replace("''", "'")
    else:
        value = re.split(r'\s+#', value, maxsplit=1)[0].strip()
        if (value.startswith(("|", ">", "[", "{", "&", "*", "!", "- "))
                or value.lower() in ("true", "false", "yes", "no", "on", "off", "null", "~")):
            return _UNSUPPORTED_TIER
    if "\n" in value or "\r" in value:
        return _UNSUPPORTED_TIER
    value = value.strip()
    return "" if value.startswith("#") else value


def full_tier(worktree):
    path = Path(worktree) / ".agent" / "ci.yaml"
    if not (path.exists() or path.is_symlink()):
        path = Path(worktree) / ".agent" / "flow.yaml"
    if not path.is_file():
        return None
    values = {}
    in_ci = False
    child_indent = None
    lines = path.read_text(encoding="utf-8").splitlines()
    for index, line in enumerate(lines):
        if not in_ci:
            in_ci = re.fullmatch(r'ci:\s*(?:#.*)?', line) is not None
            continue
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if not line[0].isspace():
            break
        indent = len(line) - len(line.lstrip())
        if child_indent is None:
            child_indent = indent
        if indent != child_indent or "\t" in line[:indent]:
            continue
        for key in ("full_local:", "full_checks:"):
            if stripped.startswith(key) and key[:-1] not in values:
                value = _command_scalar(stripped[len(key):])
                following = next((s for s in lines[index + 1:]
                                  if s.strip() and not s.lstrip().startswith("#")), "")
                if following and len(following) - len(following.lstrip()) > indent:
                    value = _UNSUPPORTED_TIER
                values[key[:-1]] = value
    command = values.get("full_local") or values.get("full_checks")
    return command if isinstance(command, str) and command else None


def _bootstrap(command, main):
    """Expand a standalone checkout argument without inserting shell syntax."""
    if not command or "{main}" not in command:
        return command
    path = str(main)
    if os.name == "nt":
        if any(char in path for char in '%!"\r\n'):
            raise repo_profile.ProfileError("bootstrap main path contains unsupported cmd expansion characters")
        argument = '"' + path + '"'
    else:
        argument = shlex.quote(path)
    pattern = r"(?<!\S)(?:\"\{main\}\"|'\{main\}'|\{main\})(?=\s|$)"
    # Split before replacement so literal placeholder text in a path is safe.
    pieces = re.split(pattern, command)
    if any("{main}" in piece for piece in pieces):
        raise repo_profile.ProfileError("bootstrap {main} must be a standalone argument")
    return argument.join(pieces)


def _step(name, command, worktree, log_dir):
    log = log_dir / f"{name}.log"
    if command is None or not command.strip():
        reason = ("no full tier in .agent/ci.yaml (or legacy .agent/flow.yaml); configure a single-line "
                  "ci.full_local command (CI check-name lists and YAML block "
                  "scalars are not executable local commands)" if name == "full_tier"
                  else "not in profile")
        log.write_text(f"{name}: {reason}\n", encoding="utf-8")
        step = {"name": name, "command": None, "exit": None,
                "skipped": reason}
        if name == "full_tier":
            step["exit"] = 1
            del step["skipped"]
            step["reason"] = reason
        return step
    done = subprocess.run(command, shell=True, cwd=str(worktree),
                          capture_output=True, text=True,
                          encoding="utf-8", errors="replace")
    log.write_text(f"$ {command}\n{done.stdout}{done.stderr}"
                   f"exit: {done.returncode}\n", encoding="utf-8")
    return {"name": name, "command": command, "exit": done.returncode}


def _skipped_lines(body):
    lines = (body or "").splitlines()
    out = []
    for i, line in enumerate(lines):
        if line.startswith("Skipped off the workstation:"):
            for item in lines[i + 1:]:
                if item.startswith("- "):
                    out.append(item)
                else:
                    break
            break
    return out


def _prs(main, old, new):
    prs = {}
    shas = _git(main, "rev-list", f"{old}..{new}").stdout.split()
    for sha in shas:
        out = _gh(main, ["api",
                         f"repos/{{owner}}/{{repo}}/commits/{sha}/pulls",
                         "--jq", ".[] | {number, body}"])
        for line in out.splitlines():
            if not line.strip():
                continue
            pr = json.loads(line)
            if pr.get("number") not in prs:
                prs[pr["number"]] = {"number": pr["number"],
                                     "skipped": _skipped_lines(
                                         pr.get("body"))}
    return sorted(prs.values(), key=lambda p: p["number"])


def _issue_numbers(main, label, state):
    encoded = label.replace(":", "%3A")
    out = _gh(main, ["api", "--paginate",
                     f"repos/{{owner}}/{{repo}}/issues?labels={encoded}"
                     f"&state={state}&per_page=100",
                     "--jq",
                     ".[] | select(.pull_request | not) | .number"])
    return [int(n) for n in out.split()]


def _verify_issues(main, new):
    found = []
    for number in _issue_numbers(main, "verify:workstation", "all"):
        out = _gh(main, ["api", "--paginate",
                         f"repos/{{owner}}/{{repo}}/issues/{number}/comments",
                         "--jq", ".[] | {body}"])
        newest = None
        for line in out.splitlines():
            if not line.strip():
                continue
            body = (json.loads(line).get("body") or "")
            if any(l.strip().startswith("Post-merge verification:")
                   for l in body.splitlines()):
                newest = body
        if newest is None:
            raise SyncError(f"issue {number}: verify:workstation label "
                            f"but no post-merge record found")
        lines = newest.splitlines()
        if not lines or lines[0].strip() \
                != "Post-merge verification: workstation":
            raise SyncError(f"issue {number}: malformed post-merge "
                            f"record header")
        merge = next((l.split(":", 1)[1].strip() for l in lines
                      if l.startswith("Merge: ")), None)
        if not merge or not re.fullmatch(r"[0-9a-fA-F]{40}", merge):
            raise SyncError(f"issue {number}: missing or invalid Merge: "
                            f"{merge!r}")
        done = _git(main, "merge-base", "--is-ancestor", merge, new,
                    check=False)
        if done.returncode:
            shallow = _git(main, "rev-parse", "--is-shallow-repository"
                           ).stdout.strip() == "true"
            if shallow:
                raise SyncError(f"issue {number}: ancestry of merge "
                                f"{merge} unavailable in a shallow "
                                f"checkout (merge-base exited "
                                f"{done.returncode})")
            if done.returncode == 1:
                continue
            rev = _git(main, "rev-list", new, check=False)
            if rev.returncode or merge.lower() in \
                    rev.stdout.lower().split():
                raise SyncError(f"issue {number}: ancestry of merge "
                                f"{merge} unavailable (merge-base "
                                f"exited {done.returncode})")
            continue
        rows = []
        if "Rows:" in lines:
            for l in lines[lines.index("Rows:") + 1:]:
                if l.startswith("- "):
                    rows.append(l)
        if not rows:
            raise SyncError(f"issue {number}: post-merge record lists "
                            f"no rows")
        found.append({"issue": number, "merge": merge, "rows": rows})
    return found


_ARCHIVE_FILES = ("advance.json", "bootstrap.log", "identifier_gate.log",
                  "full_tier.log", "check.json")


def _archive(log_dir):
    """Snapshot this run's generated files into history/<uuid>/.

    Copies first (check.json last in _ARCHIVE_FILES), then removes only
    the backed-up step logs; the JSON record pair is left for the normal
    write path to replace, so a copy failure strands nothing."""
    existing = [n for n in _ARCHIVE_FILES if (log_dir / n).is_file()]
    if not existing:
        return
    dest = log_dir / "history" / uuid.uuid4().hex
    dest.mkdir(parents=True)
    for name in existing:
        shutil.copy2(log_dir / name, dest / name)
    for name in existing:
        if name.endswith(".log"):
            os.remove(log_dir / name)


def _repo_key(repo):
    main = Path(repo).resolve()
    return (f"{main.name}-"
            + hashlib.sha1(main.as_posix().lower().encode())
            .hexdigest()[:8])


def check_repo(repo, run_dir):
    main = Path(repo).resolve()
    name = main.name
    key = _repo_key(repo)
    log_dir = Path(run_dir) / key
    log_dir.mkdir(parents=True, exist_ok=True)
    record = {"repo": name, "key": key, "main": main.as_posix(),
              "default": None, "old": None, "new": None,
              "result": None, "reason": None, "worktree": None,
              "steps": [], "prs": [], "verify": [], "handoffs": [],
              "needs_input": [], "check_id": uuid.uuid4().hex}
    _archive(log_dir)
    try:
        _check_work(record, main, log_dir)
    except (SyncError, OSError, json.JSONDecodeError, UnicodeError,
            repo_profile.ProfileError) as error:
        record.update(result="fail",
                      reason=record["reason"] or str(error),
                      error=str(error))
    return record


def _check_work(record, main, log_dir):
    try:
        main = _validate_checkout(main)
    except SyncError as error:
        record.update(result="fail", reason=str(error))
        return
    record["default"] = default_branch(main)
    default = record["default"]
    branch = _git(main, "rev-parse", "--abbrev-ref",
                  "HEAD").stdout.strip()
    if branch != default:
        record.update(result="fail",
                      reason=f"main checkout is not on {default}")
        return
    _git(main, "fetch", "origin")
    old = _git(main, "rev-parse", "HEAD").stdout.strip()
    new = _git(main, "rev-parse", f"origin/{default}").stdout.strip()
    record.update(old=old, new=new)
    if old == new:
        record["result"] = "current"
    elif _git(main, "merge-base", "--is-ancestor", old, new,
              check=False).returncode:
        record.update(result="diverged",
                      reason=f"{old[:12]} is not an ancestor of "
                             f"origin/{default}")
    else:
        worktree = TEMP_ROOT / f"{record['key']}-{new[:12]}-{record['check_id']}"
        record["worktree"] = worktree.as_posix()
        if worktree.exists():
            record.update(result="fail",
                          reason=f"temporary worktree {worktree} already "
                                 f"exists; nothing removed")
        else:
            _git(main, "worktree", "add", "--detach", str(worktree), new)
            try:
                profile = repo_profile.load(worktree)
                bootstrap = _bootstrap(profile.get("bootstrap"), main)
            except repo_profile.ProfileError as error:
                profile = error
                bootstrap = None
            commands = [
                ("bootstrap", bootstrap),
                ("identifier_gate",
                 profile.get("identifier_gate")
                 if isinstance(profile, dict) else None),
                ("full_tier", full_tier(worktree)),
            ]
            record["result"] = "pass"
            if isinstance(profile, repo_profile.ProfileError):
                record.update(result="fail", reason=str(profile))
                commands = []
            for step_name, command in commands:
                step = _step(step_name, command, worktree, log_dir)
                record["steps"].append(step)
                if step.get("exit"):
                    record.update(result="fail",
                                  reason=step.get("reason")
                                  or f"step {step_name} exited "
                                     f"{step['exit']}")
                    break
    record["prs"] = _prs(main, record["old"] or old, new)
    record["verify"] = _verify_issues(main, new)
    record["handoffs"] = _issue_numbers(main, "handoff:workstation",
                                        "open")
    record["needs_input"] = _issue_numbers(main, "needs-input", "open")


def check(repos, run_dir):
    Path(run_dir).mkdir(parents=True, exist_ok=True)
    records = []
    for repo in dict.fromkeys(_posix(r) for r in repos):
        record = check_repo(repo, run_dir)
        out = Path(run_dir) / record["key"] / "check.json"
        try:
            out.write_text(json.dumps(record, indent=1) + "\n",
                           encoding="utf-8")
        except OSError as error:
            raise SyncError(f"cannot write {out}: {error}; worktree "
                            f"{record['worktree']}")
        records.append(record)
        print(json.dumps({"repo": record["repo"],
                          "result": record["result"],
                          "reason": record["reason"]}))
        if record.get("error"):
            print(f"workstation_sync: {record['repo']}: "
                  f"{record['error']}", file=sys.stderr)
    if any(r.get("error") for r in records):
        return 2
    ok = all(r["result"] in ("current", "pass") for r in records)
    return 0 if ok else 1


def advance_repo(repo_dir):
    repo_dir = Path(repo_dir)
    record = json.loads((repo_dir / "check.json").read_text(
        encoding="utf-8"))
    check_id = record.get("check_id")
    prior_file = repo_dir / "advance.json"
    prior = (json.loads(prior_file.read_text(encoding="utf-8"))
             if prior_file.is_file() else {})
    out_path = repo_dir / "advance.json"
    result = {"result": "skipped", "reason": "check did not pass",
              "head": None, "check_id": check_id}
    if record["result"] == "pass":
        main = Path(record["main"])
        try:
            _advance(record, main, prior, check_id, out_path, result)
        except (SyncError, OSError, json.JSONDecodeError, UnicodeError,
                repo_profile.ProfileError) as error:
            if result.get("result") != "advanced":
                result["result"] = "refused"
            result.update(reason=result.get("reason") or str(error),
                          error=str(error))
            try:
                _save(out_path, result)
            except OSError as write_error:
                raise SyncError(
                    f"cannot record advance in {out_path}: {write_error}; "
                    f"head {result.get('head')} in {record['main']}; "
                    f"worktree {record.get('worktree')}")
    kept = record.get("worktree")
    result["worktree"] = (kept if kept and Path(kept).exists() else None)
    _save(out_path, result)
    return record["repo"], result


def _save(path, result):
    path.write_text(json.dumps(result, indent=1) + "\n",
                    encoding="utf-8")


def _cleanup(main, record, result):
    try:
        if record.get("worktree") and Path(record["worktree"]).exists():
            _git(main, "worktree", "remove", "--force",
                 record["worktree"])
        _git(main, "worktree", "prune")
        result.pop("cleanup_error", None)
    except (SyncError, OSError) as error:
        result["cleanup_error"] = str(error)


def _advance(record, main, prior, check_id, out_path, result):
    """Advance record's main checkout, filling result in place."""
    result["check_id"] = check_id
    if (prior.get("check_id") == check_id
            and prior.get("result") == "advanced"):
        branch = _git(main, "rev-parse", "--abbrev-ref",
                      "HEAD").stdout.strip()
        current = _git(main, "rev-parse", "HEAD").stdout.strip()
        if branch != record["default"] or current != record["new"]:
            result.update(prior)
            result["check_id"] = check_id
            result.update(
                retry_refused="main checkout is not at the recorded "
                              f"advanced head {prior.get('head')}",
                current_branch=branch, current_head=current)
            return
        result.update(prior)
        result["check_id"] = check_id
        for field in ("retry_refused", "current_branch", "current_head"):
            result.pop(field, None)
        _cleanup(main, record, result)
        result.pop("error", None)
        result["reason"] = None
        _save(out_path, result)
        return
    issues = _verify_issues(main, record["new"])
    result["pending"] = issues
    pending = [v["issue"] for v in issues]
    reason = None
    if _git(main, "rev-parse", "--abbrev-ref",
            "HEAD").stdout.strip() != record["default"]:
        reason = "main checkout is not on " + record["default"]
    elif pending:
        reason = ("verify:workstation issues in range: "
                  + ", ".join(str(n) for n in pending))
    elif _git(main, "rev-parse", "HEAD").stdout.strip() \
            != record["old"]:
        reason = "main checkout HEAD moved since check"
    if reason:
        result.update(result="refused", reason=reason, head=None)
        return
    done = _git(main, "merge", "--ff-only", "--no-overwrite-ignore",
                record["new"], check=False)
    if done.returncode:
        result.update(result="refused",
                      reason=done.stderr.strip()[:300], head=None)
        return
    result.update(result="advanced", reason=None, head=record["new"])
    _save(out_path, result)
    _cleanup(main, record, result)


def advance(run_dir, repos):
    refused = failed = 0
    wanted = ({_repo_key(r): _posix(r) for r in repos}
              if repos is not None else None)
    seen = set()
    for repo_dir in sorted(Path(run_dir).iterdir()):
        if not (repo_dir / "check.json").is_file():
            continue
        if wanted is not None:
            path = wanted.get(repo_dir.name)
            if path is None:
                continue
            seen.add(path)
        try:
            record = json.loads((repo_dir / "check.json").read_text(
                encoding="utf-8"))
            if wanted is not None and record.get("main") != path:
                raise SyncError(f"{repo_dir.name}: record is for "
                                f"{record.get('main')}, not {path}")
            name, result = advance_repo(repo_dir)
            print(json.dumps({"repo": name, **result}))
        except (SyncError, OSError, json.JSONDecodeError, UnicodeError,
                repo_profile.ProfileError) as error:
            print(json.dumps({"repo": repo_dir.name, "result": "error",
                              "reason": str(error)}))
            print(f"workstation_sync: {repo_dir.name}: {error}",
                  file=sys.stderr)
            failed += 1
            continue
        problem = result.get("error") or result.get("cleanup_error")
        if problem:
            print(f"workstation_sync: {name}: {problem}",
                  file=sys.stderr)
            failed += 1
        elif result.get("retry_refused") \
                or result["result"] == "refused":
            refused += 1
    if wanted is not None:
        for path in wanted.values():
            if path not in seen:
                print(json.dumps({"repo": path, "result": "refused",
                                  "reason": "no check record in this "
                                            "run dir", "head": None}))
                refused += 1
    return 2 if failed else (1 if refused else 0)


def report(run_dir):
    run_dir = Path(run_dir)
    lines = ["# Workstation sync report", ""]
    errors = 0
    for repo_dir in sorted(run_dir.iterdir()):
        if not (repo_dir / "check.json").is_file():
            continue
        try:
            record = json.loads((repo_dir / "check.json").read_text(
                encoding="utf-8"))
        except (OSError, json.JSONDecodeError, UnicodeError) as error:
            print(f"workstation_sync: {repo_dir.name}: {error}",
                  file=sys.stderr)
            lines.append(f"## {repo_dir.name}")
            lines.append(f"- check record unreadable: {error}")
            lines.append("")
            errors += 1
            continue
        lines.append(f"## {record['repo']}")
        lines.append(f"- {record['old']} → {record['new']} "
                     f"({record['result']}"
                     + (f": {record['reason']}" if record["reason"] else "")
                     + ")")
        for step in record["steps"]:
            lines.append(f"- step {step['name']}: "
                         f"{step.get('skipped') or 'exit ' + str(step['exit'])}")
        for pr in record["prs"]:
            for skipped in pr["skipped"]:
                lines.append(f"- PR #{pr['number']} skipped: {skipped}")
        verify = record["verify"]
        advance_file = repo_dir / "advance.json"
        adv = None
        adv_error = None
        if advance_file.is_file():
            try:
                adv = json.loads(advance_file.read_text(
                    encoding="utf-8"))
            except (OSError, json.JSONDecodeError, UnicodeError) as e:
                adv_error = e
        if adv_error is not None:
            print(f"workstation_sync: {repo_dir.name}: advance record "
                  f"unreadable: {adv_error}", file=sys.stderr)
            lines.append(f"- advance: unreadable ({adv_error})")
            errors += 1
        elif adv and adv.get("check_id") == record.get("check_id"):
            verify = adv.get("pending", verify)
            lines.append(f"- advance: {adv['result']}"
                         + (f" at {adv['head']}" if adv.get("head") else "")
                         + (f" ({adv['reason']})" if adv["reason"] else ""))
            if adv.get("retry_refused"):
                lines.append(f"- retry refused: {adv['retry_refused']} "
                             f"(current branch "
                             f"{adv.get('current_branch')}, head "
                             f"{adv.get('current_head')})")
            if adv.get("cleanup_error"):
                lines.append(f"- cleanup error: {adv['cleanup_error']}")
        else:
            lines.append("- advance: not attempted")
        for item in verify:
            lines.append(f"- verify:workstation #{item['issue']} "
                         f"(merge {item['merge']}):")
            lines += [f"  {row}" for row in item["rows"]]
        for n in record["handoffs"]:
            lines.append(f"- handoff:workstation #{n}")
        for n in record["needs_input"]:
            lines.append(f"- needs-input #{n}")
        if record.get("worktree") and Path(record["worktree"]).exists():
            lines.append(f"- kept worktree: {record['worktree']}")
        history = repo_dir / "history"
        if history.is_dir():
            for old_dir in sorted(history.iterdir()):
                old_file = old_dir / "check.json"
                if not old_file.is_file():
                    continue
                try:
                    old = json.loads(old_file.read_text(
                        encoding="utf-8"))
                except (OSError, json.JSONDecodeError, UnicodeError):
                    continue
                if old.get("worktree"):
                    lines.append(
                        f"- earlier check {old['old']} → {old['new']} "
                        f"kept worktree: {old['worktree']}"
                        + ("" if Path(old["worktree"]).exists()
                           else " (missing)"))
        lines.append("")
    path = run_dir / "report.md"
    path.write_text("\n".join(lines), encoding="utf-8")
    return path, errors


def _repos(args):
    if args.repo:
        return args.repo
    data = _load_registry(args.registry or default_registry())
    if not data["repos"]:
        raise SyncError("no registered repos; pass --repo or register one")
    return data["repos"]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("register", "unregister"):
        command = sub.add_parser(name)
        command.add_argument("--repo", required=True)
        command.add_argument("--registry", default=None)
    listing = sub.add_parser("list")
    listing.add_argument("--registry", default=None)
    for name in ("check", "advance"):
        command = sub.add_parser(name)
        command.add_argument("--repo", action="append")
        command.add_argument("--registry", default=None)
        command.add_argument("--run-dir", required=True)
    rep = sub.add_parser("report")
    rep.add_argument("--run-dir", required=True)
    rep.add_argument("--registry", default=None)
    args = parser.parse_args(argv)
    try:
        if args.command == "report":
            path, errors = report(args.run_dir)
            print(path)
            return 2 if errors else 0
        if args.command == "register":
            result = register(args.registry or default_registry(),
                              args.repo)
        elif args.command == "unregister":
            result = unregister(args.registry or default_registry(),
                                args.repo)
        elif args.command == "list":
            registry = args.registry or default_registry()
            print(json.dumps(_load_registry(registry)["repos"]))
            return 0
        elif args.command == "check":
            return check(_repos(args), args.run_dir)
        elif args.command == "advance":
            return advance(args.run_dir,
                           _repos(args) if args.repo or args.registry else None)
    except (SyncError, OSError, json.JSONDecodeError, UnicodeError,
            repo_profile.ProfileError) as error:
        print(f"workstation_sync: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
