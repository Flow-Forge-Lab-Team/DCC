"""Read a repo's issue profile and tell which machine a checkout is.

The profile is the optional ``.agent/issue-profile.json`` at the repo root.
Every key is optional:

- ``contract``: path of the repo's issue contract;
- ``workstation_markers``: paths that exist only in the workstation's main
  checkout, such as gitignored data;
- ``bootstrap``: command run in a fresh worktree, with ``{main}`` replaced by
  the main checkout path;
- ``identifier_gate``: command that must pass before every commit.

``show`` prints the profile as JSON, or ``{}`` when the repo has none.

``host`` prints ``workstation`` when every marker exists in the main
checkout, ``off-workstation`` when any is missing, and ``unknown`` when the
profile names no markers. A worktree answers for its main checkout, because
the markers are gitignored inputs that only the main checkout holds.

An invalid profile exits 2 with the file and the problem, never defaults.
Standard library only, so it runs on either checkout.
"""
import argparse
import json
import subprocess
import sys
from pathlib import Path, PurePosixPath, PureWindowsPath

PROFILE = Path(".agent") / "issue-profile.json"
TEXT_KEYS = ("contract", "bootstrap", "identifier_gate")
MARKERS = "workstation_markers"


class ProfileError(Exception):
    pass


def load(repo):
    path = Path(repo) / PROFILE
    if not path.is_file():
        return {}
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except UnicodeDecodeError as e:
        raise ProfileError(f"{path}: not UTF-8 at byte {e.start}; save it "
                           f"as UTF-8") from None
    except json.JSONDecodeError as e:
        raise ProfileError(f"{path}: invalid JSON at line {e.lineno} "
                           f"column {e.colno}: {e.msg}") from None
    if not isinstance(data, dict):
        raise ProfileError(f"{path}: expected a JSON object")
    for key, value in data.items():
        if key not in TEXT_KEYS and key != MARKERS:
            raise ProfileError(f"{path}: unknown key {key!r}")
        if key in TEXT_KEYS and not (isinstance(value, str) and value.strip()):
            raise ProfileError(f"{path}: {key!r} must be a non-empty string")
    markers = data.get(MARKERS)
    if MARKERS in data:
        if not (isinstance(markers, list) and markers and all(
                isinstance(m, str) and m.strip() for m in markers)):
            raise ProfileError(
                f"{path}: {MARKERS!r} must be a non-empty list of paths")
        for marker in markers:
            if _escapes(marker):
                raise ProfileError(f"{path}: marker {marker!r} must be a "
                                   f"relative path inside the repo")
    return data


def host(repo):
    markers = load(repo).get(MARKERS)
    if not markers:
        return "unknown"
    main = main_checkout(repo)
    present = all((main / m).exists() for m in markers)
    return "workstation" if present else "off-workstation"


def main_checkout(repo):
    try:
        result = subprocess.run(
            ["git", "-C", str(repo), "rev-parse", "--path-format=absolute",
             "--git-common-dir"],
            capture_output=True, text=True, check=True)
    except (OSError, subprocess.CalledProcessError):
        return Path(repo)
    common = Path(result.stdout.strip())
    return common.parent if common.name == ".git" else Path(repo)


def _escapes(marker):
    for pure in (PurePosixPath(marker), PureWindowsPath(marker)):
        if pure.is_absolute() or pure.drive or pure.root or ".." in pure.parts:
            return True
    return False


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    for name, text in (("show", "print the repo's issue profile"),
                       ("host", "print workstation, off-workstation or "
                                "unknown")):
        command = sub.add_parser(name, help=text)
        command.add_argument("--repo", default=".",
                             help="repo or worktree path (default: .)")
    args = parser.parse_args(argv)
    try:
        if args.command == "show":
            print(json.dumps(load(args.repo), indent=2))
        else:
            print(host(args.repo))
    except ProfileError as e:
        print(f"repo_profile: {e}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
