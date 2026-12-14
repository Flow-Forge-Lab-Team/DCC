#!/usr/bin/env bash
# Filesystem checks for scripts/package-cache. Needs only Bash; no Unreal.
set -euo pipefail
cache=$(cd "$(dirname "$0")/.." && pwd)/scripts/package-cache
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=$tmp/base
mkdir -p "$base"
base=$(cd "$base" && pwd -P)
sha=0123456789abcdef0123456789abcdef01234567
other=fedcba9876543210fedcba9876543210fedcba98
app=Undercast/Saved/StagedBuilds/Mac/Undercast.app
fail() { echo "package-cache test failed: $*" >&2; exit 1; }
hit() { [ "$("$cache" find "$base" "$1")" = "$2" ] || fail "expected $1 -> $2"; }
miss() { if "$cache" find "$base" "$1" > /dev/null; then fail "$2 should miss"; fi; }

package() { # <name>: a complete staged app
  local a=$base/$1/$app
  mkdir -p "$a/Contents/MacOS" "$a/Contents/UE/Undercast/Content/Paks"
  touch "$a/Contents/Info.plist"
  printf '#!/bin/sh\n' > "$a/Contents/MacOS/Undercast"
  chmod +x "$a/Contents/MacOS/Undercast"
  echo pak > "$a/Contents/UE/Undercast/Content/Paks/Undercast-Mac.pak"
}

miss "$sha" "an empty base"
package mac.AAAAAAAA
miss "$sha" "a package without a marker"
"$cache" mark "$base/mac.AAAAAAAA" "$sha"
hit "$sha" "$base/mac.AAAAAAAA/$app"
miss "$other" "a different revision"
miss "${sha:0:12}" "a short revision"

# The newest marked package wins.
package mac.BBBBBBBB
"$cache" mark "$base/mac.BBBBBBBB" "$sha"
touch -t 202001010000 "$base/mac.AAAAAAAA/try-revision"
hit "$sha" "$base/mac.BBBBBBBB/$app"
rm -rf "$base/mac.BBBBBBBB"

# An incomplete app is a miss and cannot be marked.
chmod -x "$base/mac.AAAAAAAA/$app/Contents/MacOS/Undercast"
miss "$sha" "a non-executable app"
chmod +x "$base/mac.AAAAAAAA/$app/Contents/MacOS/Undercast"
mv "$base/mac.AAAAAAAA/$app/Contents/UE" "$tmp/ue"
miss "$sha" "an app without its content"
package mac.CCCCCCCC
rm "$base/mac.CCCCCCCC/$app/Contents/MacOS/Undercast"
if "$cache" mark "$base/mac.CCCCCCCC" "$sha" 2> /dev/null; then fail "marked a failed build"; fi
[ ! -e "$base/mac.CCCCCCCC/try-revision" ] || fail "a failed build left a marker"
mv "$tmp/ue" "$base/mac.AAAAAAAA/$app/Contents/UE"
hit "$sha" "$base/mac.AAAAAAAA/$app"
if "$cache" mark "$base/mac.AAAAAAAA" "main" 2> /dev/null; then fail "marked a branch name"; fi

# Malformed markers never match and are only read, never run.
marker=$base/mac.AAAAAAAA/try-revision
for junk in "$sha extra" "../../$sha" '$(touch '"$tmp"'/ran)' "$(printf '%s\n%s' "$sha" "$tmp")"; do
  printf '%s\n' "$junk" > "$marker"
  miss "$sha" "marker '$junk'"
done
[ ! -e "$tmp/ran" ] || fail "a marker ran a command"

# A package reached through a symlink, outside the layout or not owned is ignored.
printf '%s\n' "$sha" > "$marker"
mv "$base/mac.AAAAAAAA" "$tmp/outside"
ln -s "$tmp/outside" "$base/mac.AAAAAAAA"
miss "$sha" "a symlinked session"
rm "$base/mac.AAAAAAAA"
mkdir -p "$base/mac.DDDDDDDD/Undercast/Saved/StagedBuilds/Mac"
ln -s "$tmp/outside/$app" "$base/mac.DDDDDDDD/$app"
printf '%s\n' "$sha" > "$base/mac.DDDDDDDD/try-revision"
miss "$sha" "a symlinked app"
rm -rf "$base/mac.DDDDDDDD"
mv "$tmp/outside" "$base/other.AAAAAAAA"
miss "$sha" "a folder outside the mac.XXXXXXXX layout"
mv "$base/other.AAAAAAAA" "$base/mac.AAAAAAAA"
printf '%s\n' "$sha" > "$tmp/marker"
rm "$marker"
ln -s "$tmp/marker" "$marker"
miss "$sha" "a symlinked marker"
rm "$marker"
printf '%s\n' "$sha" > "$marker"
hit "$sha" "$base/mac.AAAAAAAA/$app"
if "$cache" find "$tmp/none" "$sha" > /dev/null; then fail "a missing base should miss"; fi

echo "Package cache test passed"
