#!/bin/bash
# Review gate. Bash 3.2 compatible.
# Load-bearing merge checks on every PR: a `council` success status on the PR
# head backed by the council record comment on the PR (and for `Risk: high`,
# cross-family review verified via record-check.py), `Needs PC` verification,
# green checks/workflows, and absence of `needs-greg` or `CHANGES_REQUESTED`.
# Two kinds of PR need no council: an exact generated sync (sync-proof.py) and
# Dependabot. Nothing on GitHub reviews for the gate: it reads no review text
# and no review thread.
# Green checks include CI that has not reported yet: a pull_request workflow run
# on the head that has not completed is pending, and one that failed or was
# cancelled fails. When zero non-gate pull_request runs exist yet on a fresh
# push, status waits up to ci_wait seconds once in case CI is still starting;
# once a non-gate pull_request run exists, no extra ci_wait sleep runs.
# After a draft goes ready (FLO-4822), a workflow whose pull_request types
# include ready_for_review, in the head's or the base's copy, holds the head
# until it has a run created at or after the last ready time; that run then
# decides as above. The window alone cannot cover this: it counts from the
# head's first run, long before ready. Only a workflow that already ran on
# this head before ready holds, so a head that a filter, [skip ci] or a push
# after ready keeps it from running on cannot hang; one that did not gets the
# window, counted from the later of the ready time and the head's first run,
# and judged again on status's second pass.
# Usage: review-gate.sh [--repo owner/name] <pr> [check|watch|merge <head-sha>|record|threads|resolve thread-id...|pc|pc-sync]
# --repo acts on that repo's PR; without it, the repo is the folder's origin.

usage='usage: review-gate.sh [--repo owner/name] <pr> [check|watch|merge <head-sha>|record|threads|resolve thread-id...|pc|pc-sync]'
target=""
has_target=0
case ${1:-} in
  --repo)
    has_target=1
    target=${2:-}
    if [ $# -ge 2 ]; then shift 2; else shift; fi
    ;;
  --repo=*)
    has_target=1
    target=${1#--repo=}
    shift
    ;;
esac
if [ "$has_target" = 1 ]; then
  case $target in
    */*/*|*[!A-Za-z0-9_./-]*|.*|*/.*) target="" ;;
    ?*/?*) ;;
    *) target="" ;;
  esac
  if [ -z "$target" ]; then
    echo "$usage" >&2
    exit 1
  fi
fi

pr=${1:?$usage}
mode=${2:-check}
case $mode in
  check|watch|merge|record|threads|resolve|pc|pc-sync|status) ;;
  *)
    echo "$usage" >&2
    exit 1
    ;;
esac

# merge only merges the head the caller verified (gate, PC check). If the
# head moves, it stops so the caller re-runs the gate and the PC check.
want=""
if [ "$mode" = "merge" ]; then
  want=${3:-}
  case $want in
    ????????????????????????????????????????) ;;
    *)
      echo "usage: review-gate.sh <pr> merge <full head sha>" >&2
      exit 1
      ;;
  esac
  case $want in
    *[!0-9a-f]*)
      echo "usage: review-gate.sh <pr> merge <full head sha>" >&2
      exit 1
      ;;
  esac
fi

if [ -n "$target" ]; then
  repo=$target
else
  origin=$(git remote get-url origin) || {
    echo gh-error
    exit 1
  }
  repo=$(GH_REPO= gh repo view "$origin" --json nameWithOwner --jq .nameWithOwner) || {
    echo gh-error
    exit 1
  }
fi
# Numeric PR commands, explicit API queries and the gate dispatch must all
# use the same repo. An inherited GH_REPO never overrides it.
export GH_REPO="$repo"
owner=${repo%/*}
name=${repo#*/}

# PC results: the newest person-posted "PC check: pass|fail|blocked" whose
# "Head:" line names the given full head SHA. A blocked recheck invalidates
# older evidence to none. Bots, other heads and unrelated comments do not
# change the result; a new head has none until its PC check runs.
pc_result() {
  pc_bodies=$(gh api "repos/$repo/issues/$pr/comments" --paginate \
    --jq '.[] | select(.user.type == "User") | .body | @json') || return 1
  printf '%s\n' "$pc_bodies" | jq -rs --arg h "$1" '
    [.[] | split("\n") | map(rtrimstr("\r"))
     | select(index(["Head: " + $h]))
     | if index(["PC check: pass"]) then "pass"
       elif index(["PC check: fail"]) then "fail"
       elif index(["PC check: blocked"]) then "none" else empty end]
    | last // "none"'
}

# Council record (FLO-4977). `council pass` publishes the council's record as
# a PR comment, then posts the `council` status whose description ends
# " record sha256:<16 hex>": the first 16 hex of the sha256 of the record's
# one JSON line, as it stands in the comment. Only an account that can push
# can post that status, so the digest proves who wrote the record; the
# comment's author is not checked. A record counts when a comment holds a line
# with that digest whose council passed on the PR head. The text is read as
# data by Python (isolated, reading UTF-8 bytes) and never reaches the shell.
record_py='import hashlib, json, sys
head, want = sys.argv[1], sys.argv[2]
def found():
    for raw in sys.stdin.buffer:
        try:
            body = json.loads(raw)
        except ValueError:
            continue
        if not isinstance(body, str):
            continue
        for line in body.split("\n"):
            line = line[:-1] if line.endswith("\r") else line
            if not line.startswith("{\"council_record\":1,"):
                continue
            if hashlib.sha256(line.encode("utf-8")).hexdigest()[:16] != want:
                continue
            try:
                data = json.loads(line)
            except ValueError:
                continue
            record = data.get("record") if isinstance(data, dict) else None
            passed = record.get("passed") if isinstance(record, dict) else None
            if isinstance(passed, dict) and passed.get("head") == head:
                return line
    return None
try:
    line = found()
except Exception:
    sys.exit(2)
if line is None:
    sys.exit(1)
print(line)'

# council_status <head>: "<state>|<digest>|<description>" of the head's newest
# `council` status, "none||" without one; digest is empty when the description
# carries none (a status posted before records).
council_status() {
  gh api "repos/$repo/commits/$1/status" --jq '[.statuses[] | select(.context == "council")][0]
    | if . == null then "none||" else
        (.description // "") as $d
        | "\(.state)|\(if ($d | test(" record sha256:[0-9a-f]{16}$")) then $d[-16:] else "" end)|\($d)"
      end'
}

# council_record <head> <digest>: print the record line the digest vouches for.
# 0 found, 1 no such record, 2 the comments could not be read.
council_record() {
  [ -n "$2" ] || return 1
  record_bodies=$(gh api "repos/$repo/issues/$pr/comments" --paginate --jq '.[] | .body | @json') || return 2
  printf '%s\n' "$record_bodies" | python3 -I -c "$record_py" "$1" "$2"
  case $? in
    0) return 0 ;;
    1) return 1 ;;
    *) return 2 ;;
  esac
}

# record-check.py beside the gate enforces the load-bearing Risk: high
# cross-family rule (`one-family`) on the default branch's seat table.
# record_checks <record line>: set reason and return 1 when held, 2 on error;
# 0 when clean.
record_checks() {
  checker="$(dirname "${BASH_SOURCE[0]}")/record-check.py"
  [ -f "$checker" ] || return 2
  record_said=$(printf '%s\n' "$1" | python3 -I -B "$checker" "$repo" "$pr")
  case $? in
    0) return 0 ;;
    1)
      case $record_said in
        one-family*)
          reason=$record_said
          return 1
          ;;
      esac
      ;;
  esac
  return 2
}

# record: print the council record the head's `council` status vouches for,
# the one the gate counts; `none` and exit 1 without one.
if [ "$mode" = "record" ]; then
  head=$(gh pr view "$pr" --json headRefOid --jq .headRefOid) || {
    echo gh-error
    exit 1
  }
  status=$(council_status "$head") || {
    echo gh-error
    exit 1
  }
  digest=${status#*|}
  digest=${digest%%|*}
  if [ "${status%%|*}" != "success" ] || [ -z "$digest" ]; then
    echo none
    exit 1
  fi
  council_record "$head" "$digest"
  case $? in
    0) exit 0 ;;
    1)
      echo none
      exit 1
      ;;
    *)
      echo gh-error
      exit 1
      ;;
  esac
fi

# pc: print the PC result for the current head: pass, fail, or none.
if [ "$mode" = "pc" ]; then
  head=$(gh pr view "$pr" --json headRefOid --jq .headRefOid) || {
    echo gh-error
    exit 1
  }
  pc_result "$head" || {
    echo gh-error
    exit 1
  }
  exit 0
fi

# pc-sync: for a PR whose PC check is required, set needs-pc from the
# current-head result. Only a pass removes it; fail and none keep or restore
# it. Prints the result. A pass removes only needs-pc; it is not a merge.
if [ "$mode" = "pc-sync" ]; then
  view=$(gh pr view "$pr" --json headRefOid,labels \
    --jq '.headRefOid + " " + ([.labels[].name] | index("needs-pc") | tostring)') || {
    echo gh-error
    exit 1
  }
  head=${view%% *}
  result=$(pc_result "$head") || {
    echo gh-error
    exit 1
  }
  case $result in
    pass)
      if [ "${view#* }" != "null" ]; then
        gh pr edit "$pr" --remove-label needs-pc >/dev/null || {
          echo gh-error
          exit 1
        }
      fi
      now=$(gh pr view "$pr" --json headRefOid --jq .headRefOid) || now=""
      if [ "$now" = "$head" ]; then
        echo pass
        exit 0
      fi
      # A push landed after the pass was read: that pass is for an old head.
      ;;
    fail|none) ;;
    *)
      echo gh-error
      exit 1
      ;;
  esac
  if ! gh pr edit "$pr" --add-label needs-pc >/dev/null 2>&1; then
    gh label create needs-pc --color 1D76DB --description "Waits for a PC check" --force >/dev/null &&
      gh pr edit "$pr" --add-label needs-pc >/dev/null || {
        echo gh-error
        exit 1
      }
  fi
  if [ "$result" = "pass" ]; then
    echo "head-moved $now"
    exit 1
  fi
  echo "$result"
  exit 0
fi

thread_query='query($owner:String!,$name:String!,$number:Int!){repository(owner:$owner,name:$name){pullRequest(number:$number){reviewThreads(first:100){pageInfo{hasNextPage} nodes{id isResolved comments(first:1){nodes{author{login} body}}}}}}}'

if [ "$mode" = "threads" ]; then
  gh api graphql -f owner="$owner" -f name="$name" -F number="$pr" -f query="$thread_query" --jq '
    .data.repository.pullRequest.reviewThreads.nodes[]
    | select(.isResolved == false)
    | [
        .id,
        (.comments.nodes[0].author.login // "-"),
        ((.comments.nodes[0].body // "") | gsub("[\n\r\t]"; " ") | .[0:160])
      ]
    | join("\t")
  ' || {
    echo gh-error
    exit 1
  }
  more=$(gh api graphql -f owner="$owner" -f name="$name" -F number="$pr" -f query="$thread_query" --jq '.data.repository.pullRequest.reviewThreads.pageInfo.hasNextPage') || {
    echo gh-error
    exit 1
  }
  if [ "$more" = "true" ]; then
    echo "threads-unpaged" >&2
    exit 1
  fi
  exit 0
fi

if [ "$mode" = "resolve" ]; then
  shift 2
  if [ $# -eq 0 ]; then
    echo "usage: review-gate.sh <pr> resolve <thread-id>..." >&2
    exit 1
  fi
  rc=0
  done_any=0
  while [ $# -gt 0 ]; do
    id=$1
    shift
    case $id in
      *[!A-Za-z0-9_+/=-]*)
        echo "bad thread id: $id" >&2
        rc=1
        break
        ;;
      PRRT_*)
        ;;
      *)
        echo "bad thread id: $id" >&2
        rc=1
        break
        ;;
    esac
    resolved=$(gh api graphql -f query='mutation($id:ID!){resolveReviewThread(input:{threadId:$id}){thread{isResolved}}}' -f id="$id" --jq '.data.resolveReviewThread.thread.isResolved') || {
      echo "resolve failed: $id" >&2
      rc=1
      break
    }
    if [ "$resolved" != "true" ]; then
      echo "not resolved: $id" >&2
      rc=1
      break
    fi
    echo "resolved $id"
    done_any=1
  done
  # Resolving a thread fires no Actions event, so request one gate run after
  # the last successful resolve. A default branch whose workflow predates the
  # pr input still accepts a batch run. Dispatch never changes the exit status.
  if [ "$done_any" = 1 ]; then
    if gh workflow run review-gate.yml -f pr="$pr" >/dev/null 2>&1; then
      echo "gate run requested"
    elif out=$(gh workflow run review-gate.yml 2>&1); then
      echo "gate run requested (all open PRs)"
    else
      printf 'gate dispatch failed; the gate refreshes on the next PR event or the daily run: %s\n' "$out" >&2
    fi
  fi
  exit $rc
fi

snap_head=""
reason=gh-error
ci_wait=60
ci_unseen=0
ci_waited=0
# The last ready time and the workflow files at the head and the base.
ready_query='query($owner:String!,$name:String!,$number:Int!,$head:GitObjectID!){repository(owner:$owner,name:$name){pullRequest(number:$number){timelineItems(itemTypes:[READY_FOR_REVIEW_EVENT],last:1){nodes{... on ReadyForReviewEvent{createdAt}}} baseRef{target{... on Commit{file(path:".github/workflows"){object{...W}}}}}} object(oid:$head){... on Commit{file(path:".github/workflows"){object{...W}}}}}} fragment W on Tree{entries{name type object{... on Blob{text}}}}'
# {"at": last ready time or "", "held": [paths]}: the workflows, other than
# the gate, that name ready_for_review outside comments, in either copy. No
# ready event (opened ready) holds nothing; missing evidence is unreadable.
ready_jq='.data.repository as $r
  | ($r.pullRequest.timelineItems.nodes // [null]) as $events
  | [($r.object.file.object.entries // [])[], ($r.pullRequest.baseRef.target.file.object.entries // [])[]]
  | map(select(.type == "blob" and (.name | test("\\.ya?ml$")) and .name != "review-gate.yml")) as $files
  | if $r.object == null or $r.pullRequest.baseRef.target == null
       or ($r.object.file != null and ($r.object.file.object.entries | type) != "array")
       or ($r.pullRequest.baseRef.target.file != null and ($r.pullRequest.baseRef.target.file.object.entries | type) != "array")
       or any($events[]; . == null or .createdAt == null) or any($files[]; .object.text == null)
    then "unreadable"
    else {at: ($events[0].createdAt // ""),
          held: (if $events == [] then [] else
                 [$files[] | select(.object.text | gsub("#[^\n]*"; "") | test("\\bready_for_review\\b"))
                  | ".github/workflows/" + .name] | unique end)} | tojson end'

check_pr() {
  reason=gh-error
  snap_head=""
  ci_unseen=0
  snapshot=$(gh pr view "$pr" --json state,isDraft,headRefOid,reviewDecision,labels,updatedAt,author,body,baseRefName --jq '
    [
      .state,
      (.isDraft | tostring),
      .headRefOid,
      (if .reviewDecision == null or .reviewDecision == "" then "NONE" else .reviewDecision end),
      (([.labels[].name] | join(","))),
      (
        if ([.labels[].name] | index("needs-pc")) != null
           or ([ (.body // "") | split("\n")[] | rtrimstr("\r")
                 | select(test("^[\\s>*_-]*needs[ -]pc[*_]*:[\\s*_`]*(yes|manual)"; "i")) ]
               | length > 0)
        then "pc" else "-" end
      ),
      (.updatedAt // ""),
      (.author.login // ""),
      (.baseRefName // "")
    ] | join("|")
  ') || return 1

  rest=$snapshot
  snap_state=${rest%%|*}
  rest=${rest#*|}
  snap_draft=${rest%%|*}
  rest=${rest#*|}
  snap_head=${rest%%|*}
  rest=${rest#*|}
  snap_decision=${rest%%|*}
  rest=${rest#*|}
  snap_labels=${rest%%|*}
  rest=${rest#*|}
  snap_pc=${rest%%|*}
  rest=${rest#*|}
  snap_updated=${rest%%|*}
  rest=${rest#*|}
  snap_author=${rest%%|*}
  snap_base=${rest#*|}

  if [ "$snap_state" != "OPEN" ]; then
    reason=$snap_state
    return 1
  fi
  # needs-greg holds every mode. needs-pc holds only the merge: review and
  # the fix loop go on while it stays, so a PC failure can be fixed.
  case ",$snap_labels," in
    *,needs-greg,*)
      reason="label $snap_labels"
      return 1
      ;;
  esac
  if [ "$snap_draft" = "true" ]; then
    reason=draft
    return 1
  fi

  # A required PC check (needs-pc label or "Needs PC: yes/manual" in the body) is
  # judged by the current head's result, never by the label alone.
  if [ "$snap_pc" = "pc" ]; then
    snap_pc_result=$(pc_result "$snap_head") || return 1
    case $snap_pc_result in
      fail)
        reason=pc-failed
        return 1
        ;;
      pass|none) ;;
      *)
        return 1
        ;;
    esac
    if [ "$mode" = "merge" ] && [ "$snap_pc_result" != "pass" ]; then
      reason=pc-required
      return 1
    fi
  fi
  if [ "$mode" = "merge" ]; then
    case ",$snap_labels," in
      *,needs-pc,*)
        reason="label needs-pc"
        return 1
        ;;
    esac
  fi

  # gh pr checks exits 8 while checks are pending and 1 when one failed,
  # so trust the output, not the exit code. Only "no checks reported"
  # counts as zero checks; any other error fails closed.
  check_line=$(gh pr checks "$pr" --json name,bucket --jq '[([.[] | select(.name != "review-gate" and .name != "evaluate") | select(.bucket == "fail" or .bucket == "cancel")] | length | tostring), ([.[] | select(.name != "review-gate" and .name != "evaluate") | select(.bucket == "pending")] | length | tostring)] | join(" ")' 2>&1)
  case $check_line in
    *"no checks reported"*)
      check_line="0 0"
      ;;
  esac
  case $check_line in
    [0-9]*\ [0-9]*)
      ;;
    *)
      printf 'Unable to read PR checks: %s\n' "$check_line" >&2
      reason=gh-error
      return 1
      ;;
  esac
  check_fail=${check_line%% *}
  check_pend=${check_line##* }
  if [ "$check_fail" != "0" ]; then
    reason=checks-failed
    return 1
  fi

  # A run's jobs create their checks only when they start, so CI that has not
  # reported is read from the head's workflow runs. Only the newest
  # pull_request run of each workflow counts, as gh pr checks keeps only the
  # newest check, and never the gate's own: a gate run cannot wait on itself,
  # and runs from comments and reviews (Claude) put their checks in the list
  # above. A run that ended other than success, skipped, neutral or a failure
  # (action_required: a fork PR awaiting approval) is still pending. Within
  # ci_wait seconds of the head's first run, or, before any run exists, of the
  # PR's last update (a push updates it), more CI may yet appear.
  # FLO-4844: for a workflow the ready hold covers, a run it skipped at or
  # after the ready time is not CI having run, even when it is the newest. A
  # draft push's run created just after the ready run sees the PR as a draft,
  # skips every job and, with cancel-in-progress, cancels the ready run; it is
  # pending until that workflow has a run at or after the ready time that
  # concluded success (a later run, or the ready run rerun). A run that
  # concluded success with its jobs skipped (a path filter) counts.
  ready=$(gh api graphql -f owner="${repo%%/*}" -f name="${repo#*/}" -F number="$pr" \
    -f head="$snap_head" -f query="$ready_query" --jq "$ready_jq") || return 1
  case $ready in
    '{'*) ;;
    *) return 1 ;;
  esac
  runs=$(gh api --paginate "repos/$repo/actions/runs?head_sha=$snap_head&per_page=100") || return 1
  ci_line=$(printf '%s\n' "$runs" | jq -rs --argjson wait "$ci_wait" --argjson waited "$ci_waited" --arg updated "$snap_updated" --argjson ready "$ready" '
    def failed: . == "failure" or . == "cancelled" or . == "timed_out" or . == "startup_failure";
    def ended: failed or . == "success" or . == "skipped" or . == "neutral";
    [.[].workflow_runs[]] as $all
    | [$all[] | select(.event == "pull_request" and .path != ".github/workflows/review-gate.yml")] as $pr
    | ($pr | group_by(.path) | map(max_by([.created_at, (.run_number // 0)]))) as $ci
    | [$ready.held[] as $p | select(any($pr[]; .path == $p and .created_at >= $ready.at) | not)
        | any($pr[]; .path == $p and .created_at < $ready.at)] as $waiting
    | ([$waiting[] | select(.)] | length) as $unready
    | [(([$ci[] | select(.status != "completed" or (.conclusion | ended | not)
           or (.conclusion == "skipped" and (.path as $p | any($ready.held[]; . == $p)
               and (any($pr[]; .path == $p and .created_at >= $ready.at and .conclusion == "success") | not))))]
         | length) + $unready),
       ([$ci[] | select(.status == "completed" and (.conclusion | failed))] | length),
       ((if $all == [] then $updated | fromdateiso8601
         else [$all[].created_at | fromdateiso8601] | min end) as $first
        | if any($waiting[]; . | not) then [0, ($wait - (now - ([$first, ($ready.at | fromdateiso8601)] | max)) | ceil)] | max
          elif $waited == 1 or ($pr | length) > 0 then 0
          else [0, ($wait - (now - $first) | ceil)] | max end)]
    | map(tostring) | join(" ")') || return 1
  case $ci_line in
    [0-9]*\ [0-9]*\ [0-9]*) ;;
    *) return 1 ;;
  esac
  ci_unseen=${ci_line##* }
  ci_line=${ci_line% *}
  # A run that failed before any job reported has no failed check.
  if [ "${ci_line#* }" != "0" ]; then
    reason=checks-failed
    return 1
  fi
  check_pend=$((check_pend + ${ci_line%% *}))
  # Only the window holds the head: status sleeps it out once.
  if [ "$ci_unseen" != "0" ] && [ "$check_pend" = "0" ]; then
    check_pend=1
  else
    ci_unseen=0
  fi


  if [ "$snap_decision" = "CHANGES_REQUESTED" ]; then
    reason=changes-requested
    return 1
  fi

  # Exact generated syncs need no council; all holds and checks still apply.
  proof="$(dirname "${BASH_SOURCE[0]}")/sync-proof.py"
  if [ -f "$proof" ] && python3 "$proof" "$repo" "$pr" "$snap_head"; then
    if [ "$check_pend" != "0" ]; then reason=checks-pending; return 1; fi
    if [ "$snap_pc" = "pc" ] && [ "$snap_pc_result" != "pass" ]; then
      reason=pc-required; return 1
    fi
    reason=clean
    return 0
  fi

  # A council held by the building session is the review: its success status
  # on this head. A status that cannot be read, is not success, or sits on
  # another commit is no council. A Dependabot PR has no building session and
  # needs none; gh prints an App author as app/<slug>, a login no person can
  # hold. All holds and checks above still apply to both.
  # FLO-4853: sync-repos posts a proven sync's council status naming the PR
  # and base it proved; it counts only for this PR on its current base.
  # FLO-4977: a building session's council counts only with its record on
  # the PR, the one its status's digest names, passed on this head. A proven
  # sync's status has no council behind it and needs no record.
  if [ "$snap_author" != "app/dependabot" ]; then
    council=$(council_status "$snap_head" 2>/dev/null) || council="none||"
    council_digest=${council#*|}
    council_desc=${council_digest#*|}
    council_digest=${council_digest%%|*}
    council_sync=0
    case $council_desc in
      "Proven exact sync from agent-skills"*)
        if [ "$council_desc" = "Proven exact sync from agent-skills (sync-proof.py) for PR #$pr into $snap_base" ]; then
          council_sync=1
        else
          council=none
        fi
        ;;
    esac
    council=${council%%|*}
    if [ "$council" != "success" ]; then
      reason=council-missing
      return 1
    fi
    if [ "$council_sync" = 0 ]; then
      council_line=$(council_record "$snap_head" "$council_digest")
      case $? in
        0) ;;
        1)
          reason=council-record-missing
          return 1
          ;;
        *)
          reason=gh-error
          return 1
          ;;
      esac
      # Enforce only load-bearing Risk: high cross-family review (R5).
      record_checks "$council_line"
      case $? in
        0) ;;
        1) return 1 ;;
        *)
          reason=gh-error
          return 1
          ;;
      esac
    fi
  fi
  if [ "$check_pend" != "0" ]; then
    reason=checks-pending
    return 1
  fi
  if [ "$mode" = "status" ] && [ "$snap_pc" = "pc" ] && [ "$snap_pc_result" != "pass" ]; then
    reason=pc-required
    return 1
  fi
  reason=clean
  return 0
}

finish_one() {
  if [ "$reason" = "clean" ]; then
    echo "clean $snap_head"
    return 0
  fi
  echo "$reason"
  case $reason in
    changes-requested|checks-failed|pc-failed)
      return 2
      ;;
    label*|pc-required|CLOSED|MERGED)
      return 3
      ;;
    *)
      return 1
      ;;
  esac
}

if [ "$mode" = "status" ]; then
  check_pr || true
  # No event follows a head that never gets CI, so wait out the window here.
  if [ "$reason" = "checks-pending" ] && [ "$ci_unseen" != "0" ]; then
    sleep "$ci_unseen"
    ci_waited=1
    check_pr || true
  fi
  case $reason in
    clean) state=success ;;
    changes-requested|checks-failed|pc-failed|label*) state=failure ;;
    *) state=pending ;;
  esac
  printf '%s|%s|%s\n' "$state" "$snap_head" "$reason"
  exit 0
fi

if [ "$mode" = "check" ]; then
  check_pr || true
  finish_one
  exit $?
fi

watch_wait=5
while true; do
  check_pr || true
  if [ "$mode" = "merge" ] && [ -n "$snap_head" ] && [ "$snap_head" != "$want" ]; then
    echo "head-moved $snap_head"
    exit 1
  fi
  if [ "$reason" = "clean" ]; then
    if [ "$mode" = "watch" ]; then
      echo "clean $snap_head"
      exit 0
    fi
    merge_out=$(gh pr merge "$pr" --squash --match-head-commit "$snap_head" 2>&1)
    merge_status=$?
    now=$(gh pr view "$pr" --json state --jq .state || true)
    if [ "$merge_status" -eq 0 ] && [ "$now" != "MERGED" ]; then
      sleep 5
      now=$(gh pr view "$pr" --json state --jq .state || true)
    fi
    if [ "$now" = "MERGED" ]; then
      echo "merged $snap_head"
      exit 0
    fi
    case $merge_out in
      *[Mm]atch*|*[Hh]ead*)
        echo "head moved; retrying"
        ;;
      *)
        echo "merge failed: $merge_out"
        exit 1
        ;;
    esac
  else
    case $reason in
      changes-requested|checks-failed|pc-failed)
        echo "$reason"
        exit 2
        ;;
      label*|pc-required|CLOSED|MERGED)
        echo "$reason"
        exit 3
        ;;
    esac
    # None arrives by waiting: the session marks the PR ready, holds a council,
    # runs `council pass` again to publish its record, or adds another family on
    # a Risk: high change.
    case $reason in
      draft|council-missing|council-record-missing|one-family*)
        echo "$reason"
        exit 1
        ;;
    esac
    echo "waiting $reason"
  fi
  sleep "$watch_wait"
  if [ "$watch_wait" -lt 20 ]; then
    watch_wait=$((watch_wait + 5))
  fi
done
