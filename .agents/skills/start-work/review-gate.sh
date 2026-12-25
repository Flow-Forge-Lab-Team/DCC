#!/bin/bash
# Review gate. Bash 3.2 compatible.
# Load-bearing merge checks on every PR: a `council` success status on the PR
# head backed by the council record comment on the PR (and for `Risk: high`,
# cross-family review verified via record-check.py), `Needs PC` verification,
# green checks/workflows, and absence of `needs-greg` or `CHANGES_REQUESTED`.
# Everything runs locally with gh; no step waits on GitHub Actions (FLO-5575).
# Two kinds of PR need no council: an exact generated sync (sync-proof.py) and
# Dependabot. Nothing on GitHub reviews for the gate: it reads no review text
# and no review thread.
# Green checks include CI that has not reported yet: a pull_request workflow run
# on the head that has not completed is pending, and one that failed or was
# cancelled fails. A head with no non-gate pull_request run has no CI to wait
# for: check and status neither sleep nor read ready_for_review holds; any
# reported check still fails or holds it.
# After a draft goes ready (FLO-4822), a workflow that already ran on this
# head and whose pull_request types include ready_for_review, in the head's or
# the base's copy, holds the head until it has a run created at or after the
# last ready time; that run then decides as above. A held workflow that has
# not run on this head gets ci_wait seconds, counted from the later of the
# ready time and the head's first run, and status judges it again once.
# land (merge is the same) verifies the head locally, then publishes
# `skill-copies` and `review-gate` success on it and squash-merges it pinned:
# all checks above with a PC pass required, skill copies against the PR tree,
# and test-proof.py when the default branch has .test-proof.json, run on the
# head merged into origin/<default> as CI did. It runs once and never waits.
# Usage: review-gate.sh [--repo owner/name] <pr> [check|status|watch|land <head-sha>|merge <head-sha>|record|threads|resolve thread-id...|pc|pc-sync]
# --repo acts on that repo's PR; without it, the repo is the folder's origin.
# land needs a checkout of that repo as the working folder.

usage='usage: review-gate.sh [--repo owner/name] <pr> [check|status|watch|land <head-sha>|merge <head-sha>|record|threads|resolve thread-id...|pc|pc-sync]'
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
  check|watch|merge|land|record|threads|resolve|pc|pc-sync|status) ;;
  *)
    echo "$usage" >&2
    exit 1
    ;;
esac

# land only merges the head the caller verified (gate, PC check). If the
# head moves, it stops so the caller re-runs the gate and the PC check.
want=""
strict=0
if [ "$mode" = "merge" ] || [ "$mode" = "land" ]; then
  strict=1
  want=${3:-}
  case $want in
    ????????????????????????????????????????) ;;
    *)
      echo "usage: review-gate.sh <pr> $mode <full head sha>" >&2
      exit 1
      ;;
  esac
  case $want in
    *[!0-9a-f]*)
      echo "usage: review-gate.sh <pr> $mode <full head sha>" >&2
      exit 1
      ;;
  esac
fi

python=""
for candidate in python3 python; do
  case $("$candidate" --version 2>/dev/null) in
    "Python 3"*)
      python=$candidate
      break
      ;;
  esac
done
if [ -z "$python" ]; then
  echo "review-gate.sh: no working Python 3: tried python3 and python" >&2
  exit 1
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
  printf '%s\n' "$record_bodies" | "$python" -I -c "$record_py" "$1" "$2"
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
  record_line=$1
  shift
  record_said=$(printf '%s\n' "$record_line" | "$python" -I -B "$checker" "$repo" "$pr" "$@")
  case $? in
    0) return 0 ;;
    1)
      case $record_said in
        one-family*|carry-failed*)
          reason=$record_said
          return 1
          ;;
      esac
      ;;
  esac
  return 2
}

carry_checks() {
  [ -n "$council_line" ] || return 0
  reason=gh-error
  git fetch -q --no-tags origin "+refs/heads/$snap_base:refs/remotes/origin/$snap_base" || return 1
  record_checks "$council_line" "$default" "$snap_base"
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
  done
  # The gate reads no review thread, so a resolve needs no gate run.
  exit $rc
fi

snap_head=""
reason=gh-error
ci_wait=60
ci_unseen=0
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
  proven_sync=0
  council_line=""
  reason=gh-error
  snap_head=""
  ci_unseen=0
  snapshot=$(gh pr view "$pr" --json state,isDraft,headRefOid,reviewDecision,labels,author,body,baseRefName --jq '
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
    if [ "$strict" = 1 ] && [ "$snap_pc_result" != "pass" ]; then
      reason=pc-required
      return 1
    fi
  fi
  if [ "$strict" = 1 ]; then
    case ",$snap_labels," in
      *,needs-pc,*)
        reason="label needs-pc"
        return 1
        ;;
    esac
  fi

  # gh pr checks exits 8 while checks are pending and 1 when one failed,
  # so trust the output, not the exit code. Only "no checks reported"
  # counts as zero checks; any other error fails closed. land judges skill
  # copies itself and then publishes them, so it skips their old status.
  own='.name != "review-gate" and .name != "evaluate"'
  if [ "$strict" = 1 ]; then own="$own and .name != \"skill-copies\""; fi
  check_line=$(gh pr checks "$pr" --json name,bucket --jq "[([.[] | select($own) | select(.bucket == \"fail\" or .bucket == \"cancel\")] | length | tostring), ([.[] | select($own) | select(.bucket == \"pending\")] | length | tostring)] | join(\" \")" 2>&1)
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
  # (action_required: a fork PR awaiting approval) is still pending. A head
  # with no such run has no CI to wait for (FLO-5575): no ready hold and no
  # window, so nothing here sleeps or waits on Actions.
  # FLO-4844: for a workflow the ready hold covers, a run it skipped at or
  # after the ready time is not CI having run, even when it is the newest. A
  # draft push's run created just after the ready run sees the PR as a draft,
  # skips every job and, with cancel-in-progress, cancels the ready run; it is
  # pending until that workflow has a run at or after the ready time that
  # concluded success (a later run, or the ready run rerun). A run that
  # concluded success with its jobs skipped (a path filter) counts.
  runs=$(gh api --paginate "repos/$repo/actions/runs?head_sha=$snap_head&per_page=100") || return 1
  pr_runs=$(printf '%s\n' "$runs" | jq -rs '[.[].workflow_runs[] | select(.event == "pull_request" and .path != ".github/workflows/review-gate.yml")] | length') || return 1
  case $pr_runs in
    ''|*[!0-9]*) return 1 ;;
  esac
  if [ "$pr_runs" = 0 ]; then
    ci_line="0 0 0"
  else
    ready=$(gh api graphql -f owner="${repo%%/*}" -f name="${repo#*/}" -F number="$pr" \
      -f head="$snap_head" -f query="$ready_query" --jq "$ready_jq") || return 1
    case $ready in
      '{'*) ;;
      *) return 1 ;;
    esac
    ci_line=$(printf '%s\n' "$runs" | jq -rs --argjson wait "$ci_wait" --argjson ready "$ready" '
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
         (if any($waiting[]; . | not)
          then ([$all[].created_at | fromdateiso8601] | min) as $first
            | [0, ($wait - (now - ([$first, ($ready.at | fromdateiso8601)] | max)) | ceil)] | max
          else 0 end)]
      | map(tostring) | join(" ")') || return 1
  fi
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
  if [ -f "$proof" ] && "$python" "$proof" "$repo" "$pr" "$snap_head"; then
    if [ "$check_pend" != "0" ]; then reason=checks-pending; return 1; fi
    if [ "$snap_pc" = "pc" ] && [ "$snap_pc_result" != "pass" ]; then
      reason=pc-required; return 1
    fi
    proven_sync=1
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
          proven_sync=1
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
    changes-requested|checks-failed|pc-failed|test-proof-failed|fast-check-failed|comments-failed|skill-copies-failed|carry-failed*)
      return 2
      ;;
    label*|pc-required|fast-check-unconfined|shared-units|main-broken|CLOSED|MERGED)
      return 3
      ;;
    *)
      return 1
      ;;
  esac
}

land_tree() {
  tools="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)" || return 1
  [ -f "$tools/test-proof.py" ] && [ -f "$tools/fast-check.py" ] && [ -f "$tools/check-comments" ] || return 1
  if ! git cat-file -e "$want^{commit}" 2>/dev/null; then
    git fetch -q --no-tags origin "$want" || return 1
  fi
  land_tmp=$(mktemp -d "${TMPDIR:-/tmp}/review-gate-land.XXXXXX") || return 1
  if ! gh pr view "$pr" --json body --jq '.body // ""' >"$land_tmp/body.md"; then
    rm -rf "$land_tmp"
    return 1
  fi
  if ! git -c core.hooksPath=/dev/null worktree add --detach --quiet "$land_tmp/tree" "refs/remotes/origin/$1" >/dev/null 2>&1; then
    rm -rf "$land_tmp"
    return 1
  fi
  reason=clean
  if ! git -C "$land_tmp/tree" -c core.hooksPath=/dev/null -c commit.gpgsign=false \
      -c user.name=review-gate -c user.email=review-gate@localhost \
      merge --no-ff --no-edit -q "$want" >/dev/null 2>&1; then
    reason=merge-conflict
  else
    if [ "$proven_sync" = 0 ]; then
      (cd "$land_tmp/tree" && "$python" -I -B "$tools/check-comments" --base HEAD^1) >&2
      case $? in
        0) ;;
        1) reason=comments-failed ;;
        *) reason=gh-error ;;
      esac
    fi
    confined=""
    if [ "$snap_author" = "app/dependabot" ]; then confined=--require-confined; fi
    if [ "$reason" = "clean" ] && [ "$fast_check" = 1 ]; then
      (cd "$land_tmp/tree" && "$python" "$tools/fast-check.py" --base HEAD^1 --branch "$1" $confined) >&2
      case $? in
        0) ;;
        3) reason=fast-check-unconfined ;;
        *) reason=fast-check-failed ;;
      esac
    fi
    if [ "$reason" = "clean" ] && [ "$prove" = 1 ] &&
        ! (cd "$land_tmp/tree" && "$python" "$tools/test-proof.py" --base HEAD^1 --body "$land_tmp/body.md") >&2; then
      reason=test-proof-failed
    fi
  fi
  git worktree remove --force "$land_tmp/tree" >/dev/null 2>&1
  rm -rf "$land_tmp"
  [ "$reason" = "clean" ]
}

default_file() {
  git ls-tree --full-tree --name-only "refs/remotes/origin/$default" -- "$1" || {
    echo "cannot look up $1 on origin/$default" >&2
    return 1
  }
}

main_works() {
  [ "$proven_sync" = 0 ] || return 0
  "$python" -B "$(dirname "${BASH_SOURCE[0]}")/main-check.py" --repo "$repo" --pr "$pr" \
    --base "refs/remotes/origin/$default" --head "$want" >&2
  case $? in
    0) return 0 ;;
    3) reason=main-broken ;;
    *) reason=gh-error ;;
  esac
  return 1
}

units_check() {
  reason=gh-error
  git fetch -q --no-tags origin "+refs/heads/$default:refs/remotes/origin/$default" || return 1
  if [ "$proven_sync" = 0 ]; then
    if ! git cat-file -e "$want^{commit}" 2>/dev/null; then
      git fetch -q --no-tags origin "$want" || return 1
    fi
  fi
  main_works || return 1
  reason=gh-error
  if [ "$proven_sync" = 0 ]; then
    "$python" -B "$(dirname "${BASH_SOURCE[0]}")/shared-units.py" "refs/remotes/origin/$default" "$want" >&2
    case $? in
      0) ;;
      3)
        reason=shared-units
        return 1
        ;;
      *) return 1 ;;
    esac
  fi
  reason=clean
}

take_turn() {
  reason=gh-error
  turns="$HOME/.review-gate"
  mkdir -p "$turns" || return 1
  exec 9>>"$turns/$(printf %s "$repo" | tr '/A-Z' '_a-z').lock" || return 1
  "$python" -c 'import os
if os.name == "posix":
    import fcntl
    fcntl.flock(9, fcntl.LOCK_EX)' || return 1
  units_check
}

land_checks() {
  reason=gh-error
  if [ "$has_target" = 1 ]; then
    here=$(git remote get-url origin 2>/dev/null) &&
      here=$(GH_REPO= gh repo view "$here" --json nameWithOwner --jq .nameWithOwner) || here=""
    if [ "$here" != "$repo" ]; then
      reason=wrong-checkout
      return 1
    fi
  fi
  default=$(gh api "repos/$repo" --jq .default_branch) || return 1
  git check-ref-format "refs/heads/$default" || return 1
  units_check || return 1
  reason=gh-error
  carry_checks || return 1
  prove=0
  fast_check=0
  proof_config=$(default_file .test-proof.json) || return 1
  fast_config=$(default_file .fast-check.json) || return 1
  if [ -n "$proof_config" ]; then
    prove=1
  fi
  if [ -z "$fast_config" ]; then
    echo "no fast check configured: origin/$default has no .fast-check.json" >&2
  elif [ "$proven_sync" = 0 ]; then
    fast_check=1
  fi
  if [ "$prove" = 1 ] || [ "$proven_sync" = 0 ]; then
    land_tree "$default" || return 1
  fi
  reason=gh-error
  status_py="$(dirname "${BASH_SOURCE[0]}")/github-status.py"
  [ -f "$status_py" ] || return 1
  "$python" "$status_py" --repo "$repo" --pr "$pr" --skill-copies "$want" >&2
  case $? in
    0) ;;
    1)
      reason=skill-copies-failed
      return 1
      ;;
    *) return 1 ;;
  esac
  reason=clean
  return 0
}

if [ "$mode" = "status" ]; then
  check_pr || true
  # No event follows a head that never gets CI, so wait out the window here.
  if [ "$reason" = "checks-pending" ] && [ "$ci_unseen" != "0" ]; then
    sleep "$ci_unseen"
    check_pr || true
  fi
  case $reason in
    clean) state=success ;;
    changes-requested|checks-failed|pc-failed|carry-failed*|label*) state=failure ;;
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

# land (and merge): one pass that never waits. The gate runs before and
# after the slow local checks, so a label, review or push that lands while
# they run stops it; the merge is pinned to the verified head.
if [ "$strict" = 1 ]; then
  for step in gate local gate units; do
    if [ "$step" = "gate" ]; then
      check_pr || true
    elif [ "$step" = "units" ]; then
      take_turn || true
    else
      land_checks || true
    fi
    if [ -n "$snap_head" ] && [ "$snap_head" != "$want" ]; then
      echo "head-moved $snap_head"
      exit 1
    fi
    if [ "$reason" != "clean" ]; then
      finish_one
      exit $?
    fi
  done
  if ! gh api -X POST "repos/$repo/statuses/$want" -f context=review-gate -f state=success \
      -f description="Verified locally by review-gate.sh land" >/dev/null; then
    echo gh-error
    exit 1
  fi
  merge_out=$(gh pr merge "$pr" --squash --match-head-commit "$want" 2>&1) || true
  now=$(gh pr view "$pr" --json state,headRefOid --jq 'if .state and .headRefOid then "\(.state) \(.headRefOid)" else empty end') || now=""
  for delay in 2 3 5; do
    case $now in
      "OPEN $want"|"")
        sleep "$delay"
        now=$(gh pr view "$pr" --json state,headRefOid --jq 'if .state and .headRefOid then "\(.state) \(.headRefOid)" else empty end') || now=""
        ;;
      *)
        break
        ;;
    esac
  done
  if [ "$now" = "MERGED $want" ]; then
    echo "merged $want"
    exit 0
  fi
  echo "merge failed: $merge_out"
  exit 1
fi

watch_wait=5
while true; do
  check_pr || true
  if [ "$reason" = "clean" ]; then
    echo "clean $snap_head"
    exit 0
  else
    case $reason in
      changes-requested|checks-failed|pc-failed|carry-failed*)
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
