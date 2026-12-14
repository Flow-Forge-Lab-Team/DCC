#!/usr/bin/env bash
# Rebuild the three Underworks props and their lineup from this folder alone,
# then compare the result with manifest.json. Needs only Blender 5.2.1.
#   BLENDER=/path/to/Blender bash restore.sh <empty-out-dir> [--views]
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
out="${1:?usage: restore.sh <empty-out-dir> [--views]}"
bl="${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}"
mkdir -p "$out"
[ -z "$(ls -A "$out")" ] || { echo "$out is not empty" >&2; exit 2; }
run() { "$bl" -b --factory-startup --python-exit-code 1 -P "$here/$1" -- "${@:2}" > "$out/$1.log" 2>&1 || { tail -20 "$out/$1.log"; exit 1; }; }
run props.py "$out"
run render.py "$out" lineup
[ "${2:-}" = --views ] && run render.py "$out" views input
"$bl" -b --factory-startup --python-exit-code 1 -P "$here/check.py" -- "$out" 2>/dev/null | grep -E 'MISMATCH|Restore|Note|^ '
