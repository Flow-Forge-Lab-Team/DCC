#!/usr/bin/env python3
"""Read or set the Current handoff section of an issue body (handoff v1).

The contract lives in flowforgelab/pc-project-tracker
(contracts/handoff-v1.schema.json); see references/handoff.md.

  handoff.py show [FILE|-] [--payload]
      Print {"status", "handoff", "problems"} for the body.
  handoff.py set [FILE|-] key=value... [--payload] [--replace-invalid]
      Print the body with only the handoff block written or replaced.

--payload reads JSON from `gh issue view --json body` or a Linear issue
(`description`, or a GraphQL `data.issue.description` response). `set` changes
nothing outside the handoff block, keeps the body unchanged when only
`updated` would differ, and exits 2 without output when it cannot edit safely.
"""

from __future__ import annotations

import json
import re
import sys
from datetime import datetime, timezone

SUPPORTED_VERSION = 1
STEPS = ("planning", "implementation", "review", "pc-check", "merge", "other")
PR_STEPS = ("review", "pc-check", "merge")
ACTORS = ("agent", "owner", "external")
EXECUTIONS = ("any", "local-pc", "named", "none")
STATES = ("ready", "in-progress", "waiting", "blocked")
KEYS = ("version", "step", "next", "actor", "execution", "target", "state", "reason", "updated", "pr", "head")
REQUIRED = ("step", "next", "actor", "execution", "state", "updated")

HEADING = re.compile(r"^ {0,3}(#{1,6})[ \t]+(.*?)[ \t#]*$")
FENCE = re.compile(r"^ {0,3}(`{3,}|~{3,})[ \t]*([^`\s]*)[^`]*$")
LINE = re.compile(r"^([a-z][a-z-]*)[ \t]*:[ \t]*(.*?)[ \t]*$")
PR_URL = re.compile(r"^https://github\.com/[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+/pull/[1-9][0-9]*$")
SHA = re.compile(r"^[0-9a-f]{40}$")
RAW_LINE = re.compile(r"[^\r\n]*(?:\r\n|\r|\n)|[^\r\n]+$")
SECTION_TITLE = "current handoff"

VALID, MISSING, MALFORMED, DUPLICATE, UNSUPPORTED = "valid", "missing", "malformed", "duplicate", "unsupported_version"


class Refused(Exception):
    pass


class Block:
    def __init__(self, info, start, section):
        self.info = info
        self.start = start  # index of the opening fence line
        self.end = None  # index of the closing fence line; None when unclosed
        self.lines = []
        self.section = section  # index of the enclosing Current handoff heading line


def scan(lines):
    """Return Current handoff heading line indexes and every fenced block."""
    headings, blocks = [], []
    level = current = fence = None
    for i, raw in enumerate(lines):
        if fence is not None:
            marker, block = fence
            stripped = raw.strip()
            if stripped.startswith(marker) and set(stripped) <= {marker[0]}:
                block.end = i
                fence = None
            else:
                block.lines.append(raw)
            continue
        opened = FENCE.match(raw)
        if opened:
            block = Block(opened.group(2).lower(), i, current)
            blocks.append(block)
            fence = (opened.group(1), block)
            continue
        heading = HEADING.match(raw)
        if heading:
            if heading.group(2).strip().lower() == SECTION_TITLE:
                headings.append(i)
                current, level = i, len(heading.group(1))
            elif level is not None and len(heading.group(1)) <= level:
                current = level = None
    return headings, blocks


def split(body):
    return body.replace("\r\n", "\n").replace("\r", "\n").split("\n")


def locate(body):
    """Return (status, problems, block) for the body's handoff section."""
    headings, blocks = scan(split(body))
    found = [b for b in blocks if b.info == "handoff"]
    if not headings:
        if found:
            return MALFORMED, ["handoff block is not under a Current handoff heading"], None
        return MISSING, [], None
    if len(headings) > 1:
        return DUPLICATE, [f"{len(headings)} Current handoff sections"], None
    if len(found) > 1:
        return DUPLICATE, [f"{len(found)} handoff blocks"], None
    if not found or found[0].section is None:
        return MALFORMED, ["Current handoff section has no handoff block"], None
    return None, [], found[0]


def parse(body):
    status, problems, block = locate(body or "")
    if block is None:
        return {"status": status, "handoff": None, "problems": problems}
    status, record, problems = parse_block(block.lines)
    return {"status": status, "handoff": record if status == VALID else None, "problems": problems}


def utc(value):
    try:
        moment = datetime.fromisoformat(value.replace("Z", "+00:00") if value.endswith("Z") else value)
    except ValueError:
        return None
    if moment.tzinfo is None or moment.utcoffset() is None:
        return None
    return moment.astimezone(timezone.utc).replace(microsecond=0).strftime("%Y-%m-%dT%H:%M:%SZ")


def parse_block(lines):
    values, problems, duplicates = {}, [], []
    for number, raw in enumerate(lines, start=1):
        text = raw.strip()
        if not text or text.startswith("#"):
            continue
        match = LINE.match(text)
        if not match:
            problems.append(f"line {number} is not `key: value`")
            continue
        key, value = match.groups()
        if key not in KEYS:
            problems.append(f"unknown key `{key}`")
        elif key in values:
            duplicates.append(key)
        else:
            values[key] = value
    if duplicates:
        return DUPLICATE, None, [f"duplicate key `{k}`" for k in duplicates]

    version = values.get("version")
    if version is None:
        problems.insert(0, "missing `version`")
    elif not re.fullmatch(r"[0-9]+", version):
        problems.insert(0, f"version `{version}` is not a number")
    elif int(version) != SUPPORTED_VERSION:
        return UNSUPPORTED, None, [f"version {int(version)} is not supported"]

    record = {"version": SUPPORTED_VERSION}
    problems += [f"missing `{k}`" for k in REQUIRED if not values.get(k)]
    for key, allowed in (("step", STEPS), ("actor", ACTORS), ("execution", EXECUTIONS), ("state", STATES)):
        value = values.get(key)
        if value:
            if value in allowed:
                record[key] = value
            else:
                problems.append(f"`{key}` must be one of {', '.join(allowed)}")
    if values.get("next"):
        record["next"] = values["next"]
    if values.get("updated"):
        moment = utc(values["updated"])
        if moment is None:
            problems.append("`updated` must be an ISO 8601 time with a timezone")
        else:
            record["updated"] = moment
    for key in ("target", "pr", "head", "reason"):
        if key in values:
            if values[key]:
                record[key] = values[key]
            else:
                problems.append(f"`{key}` is empty")
    if "pr" in record and not PR_URL.match(record["pr"]):
        problems.append("`pr` must be a GitHub pull request URL")
    if "head" in record and not SHA.match(record["head"]):
        problems.append("`head` must be a full 40-character lowercase commit SHA")
    if ("pr" in record) != ("head" in record):
        problems.append("`pr` and `head` go together")
    if record.get("step") in PR_STEPS and not ("pr" in values and "head" in values):
        problems.append(f"step `{record['step']}` needs `pr` and `head`")
    if record.get("state") in ("waiting", "blocked") and "reason" not in values:
        problems.append(f"state `{record['state']}` needs a `reason`")
    if record.get("execution") == "named" and "target" not in values:
        problems.append("execution `named` needs a `target`")
    if "target" in values and values.get("execution") != "named":
        problems.append("`target` is only allowed with execution `named`")
    if problems:
        return MALFORMED, None, problems
    return VALID, record, []


def render(fields):
    """Validate key=value fields and return the block's lines."""
    values = {"version": str(SUPPORTED_VERSION)}
    for item in fields:
        key, sep, value = item.partition("=")
        if not sep or key not in KEYS:
            raise Refused(f"expected key=value with a key from: {', '.join(KEYS)}; got `{item}`")
        if "\n" in value or "\r" in value:
            raise Refused(f"`{key}` must be one line")
        values[key] = value.strip()
    values.setdefault("updated", datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"))
    if values.get("updated"):
        values["updated"] = utc(values["updated"]) or values["updated"]
    lines = [f"{k}: {values[k]}" for k in KEYS if k in values]
    status, record, problems = parse_block(lines)
    if status != VALID:
        raise Refused("; ".join(problems))
    return lines, record


def set_handoff(body, fields, replace_invalid=False):
    """Return (new_body, note). Raises Refused when the body cannot be edited safely."""
    new_lines, record = render(fields)
    nl = "\r\n" if "\r\n" in body else "\n"
    status, problems, block = locate(body)
    raw = RAW_LINE.findall(body)  # lines with their own endings, so the rest stays byte-exact
    section = "".join(line + nl for line in ["```handoff", *new_lines, "```"])
    if status == MISSING:
        if any(b.end is None for b in scan(split(body))[1]):
            raise Refused("the body ends inside an unclosed code fence, so an appended handoff would not be "
                          "readable. Fix the description by hand, then rerun.")
        text = body.rstrip("\r\n")
        prefix = text + nl + nl if text else ""
        return prefix + "## Current handoff" + nl + nl + section, "added"
    if status == MALFORMED and problems == ["Current handoff section has no handoff block"]:
        headings, blocks = scan(split(body))
        if not any(b.info == "handoff" for b in blocks):
            at = headings[0]
            heading = raw[at] if raw[at].endswith(("\n", "\r")) else raw[at] + nl
            return "".join(raw[:at]) + heading + nl + section + "".join(raw[at + 1:]), "added"
    if block is None:
        raise Refused(f"{status}: {'; '.join(problems)}. Fix the description by hand, then rerun.")
    old_status, old, old_problems = parse_block(block.lines)
    if old_status == UNSUPPORTED:
        raise Refused(f"{old_problems[0]}; this helper writes version 1 only.")
    if old_status == DUPLICATE:
        raise Refused(f"{'; '.join(old_problems)}. Fix the description by hand, then rerun.")
    if old_status != VALID and not replace_invalid:
        raise Refused(f"{old_status} handoff: {'; '.join(old_problems)}. "
                      "Rerun with --replace-invalid to replace only the handoff block.")
    if old_status == VALID and block.end is not None and \
            {k: v for k, v in old.items() if k != "updated"} == {k: v for k, v in record.items() if k != "updated"}:
        return body, "unchanged"
    fence = raw[block.start]
    eol = fence[len(fence.rstrip("\r\n")):] or nl
    # An unclosed fence runs to the end of the body (as the dashboard reads it), so close it.
    marker = FENCE.match(fence.rstrip("\r\n")).group(1)
    tail = "".join(raw[block.end:]) if block.end is not None else marker + eol
    opening = fence if fence.endswith(("\n", "\r")) else fence + eol  # body may end right after the opener
    edited = "".join(raw[:block.start]) + opening + "".join(line + eol for line in new_lines) + tail
    note = "replaced" if old_status == VALID else "replaced invalid block:\n" + "\n".join(block.lines)
    return edited, note


def read_body(path, payload):
    if path == "-":
        text = sys.stdin.buffer.read().decode("utf-8")
    else:
        with open(path, encoding="utf-8", newline="") as handle:
            text = handle.read()
    if not payload:
        return text
    data = json.loads(text)
    if isinstance(data.get("data"), dict):
        data = (data["data"].get("issue") or {})
    for key in ("body", "description"):
        if key in data:
            return data[key] or ""
    raise Refused("payload has no `body`, `description` or `data.issue.description`")


def main(argv):
    flags = {a for a in argv if a.startswith("--")}
    args = [a for a in argv if not a.startswith("--")]
    unknown = flags - {"--payload", "--replace-invalid"}
    if unknown or not args or args[0] not in ("show", "set") or len(args) < 2:
        print(__doc__.strip(), file=sys.stderr)
        return 64
    try:
        body = read_body(args[1], "--payload" in flags)
        if args[0] == "show":
            print(json.dumps(parse(body), indent=2, sort_keys=True))
            return 0
        new_body, note = set_handoff(body, args[2:], "--replace-invalid" in flags)
    except Refused as error:
        print(f"handoff: refused: {error}", file=sys.stderr)
        return 2
    sys.stdout.buffer.write(new_body.encode("utf-8"))
    print(f"handoff: {note}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
