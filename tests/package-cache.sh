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
  for f in pak ucas utoc; do echo "$f" > "$a/Contents/UE/Undercast/Content/Paks/Undercast-Mac.$f"; done
}

miss "$sha" "an empty base"
package mac.AAAAAAAA
miss "$sha" "a package without a marker"
"$cache" mark "$base" "$base/mac.AAAAAAAA/$app" "$sha"
hit "$sha" "$base/mac.AAAAAAAA/$app"
miss "$other" "a different revision"
miss "${sha:0:12}" "a short revision"

# The newest marked package wins.
package mac.BBBBBBBB
"$cache" mark "$base" "$base/mac.BBBBBBBB/$app" "$sha"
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
if "$cache" mark "$base" "$base/mac.CCCCCCCC/$app" "$sha" 2> /dev/null; then fail "marked a failed build"; fi
[ ! -e "$base/mac.CCCCCCCC/try-revision" ] || fail "a failed build left a marker"
mv "$tmp/ue" "$base/mac.AAAAAAAA/$app/Contents/UE"
paks=$base/mac.AAAAAAAA/$app/Contents/UE/Undercast/Content/Paks
mv "$paks/Undercast-Mac.ucas" "$tmp/ucas"
miss "$sha" "an app without its IoStore container"
mv "$tmp/ucas" "$paks/Undercast-Mac.ucas"
hit "$sha" "$base/mac.AAAAAAAA/$app"
if "$cache" mark "$base" "$base/mac.AAAAAAAA/$app" "main" 2> /dev/null; then fail "marked a branch name"; fi
# Only an app in the expected layout under the base can be marked.
mkdir -p "$tmp/elsewhere"
cp -R "$base/mac.AAAAAAAA" "$tmp/elsewhere/mac.EEEEEEEE"
rm "$tmp/elsewhere/mac.EEEEEEEE/try-revision"
for wrong in "$tmp/elsewhere/mac.EEEEEEEE/$app" "$base/mac.AAAAAAAA/$app/../../Mac/Undercast.app" "mac.AAAAAAAA/$app"; do
  if (cd "$base" && "$cache" mark "$base" "$wrong" "$other" 2> /dev/null); then fail "marked $wrong"; fi
done
[ ! -e "$tmp/elsewhere/mac.EEEEEEEE/try-revision" ] || fail "marked outside the base"
miss "$other" "an app marked from the wrong place"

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

# CE-PC-1: Multi-line marker with blank second line and trailing payload must miss.
printf '%s\n\nARBITRARY_TRAILING_PAYLOAD\n' "$sha" > "$marker"
miss "$sha" "a multi-line marker with blank line"
printf '%s\n\n' "$sha" > "$marker"
miss "$sha" "a marker with extra blank line"
printf '%s ' "$sha" > "$marker"
miss "$sha" "a marker with trailing space"
printf '%s\n' "$sha" > "$marker"
hit "$sha" "$base/mac.AAAAAAAA/$app"

# CE-PC-2: Symlinks inside Undercast.app (binary, plist, paks, dirs) must miss and fail mark.
rm "$base/mac.AAAAAAAA/$app/Contents/MacOS/Undercast"
ln -s /bin/sh "$base/mac.AAAAAAAA/$app/Contents/MacOS/Undercast"
miss "$sha" "a symlinked executable inside the app"
if "$cache" mark "$base" "$base/mac.AAAAAAAA/$app" "$sha" 2> /dev/null; then fail "marked symlinked executable"; fi
rm "$base/mac.AAAAAAAA/$app/Contents/MacOS/Undercast"
printf '#!/bin/sh\n' > "$base/mac.AAAAAAAA/$app/Contents/MacOS/Undercast"
chmod +x "$base/mac.AAAAAAAA/$app/Contents/MacOS/Undercast"
rm "$base/mac.AAAAAAAA/$app/Contents/UE/Undercast/Content/Paks/Undercast-Mac.pak"
echo fake > "$tmp/fake.pak"
ln -s "$tmp/fake.pak" "$base/mac.AAAAAAAA/$app/Contents/UE/Undercast/Content/Paks/Undercast-Mac.pak"
miss "$sha" "a symlinked pak inside the app"
rm "$base/mac.AAAAAAAA/$app/Contents/UE/Undercast/Content/Paks/Undercast-Mac.pak"
echo pak > "$base/mac.AAAAAAAA/$app/Contents/UE/Undercast/Content/Paks/Undercast-Mac.pak"
hit "$sha" "$base/mac.AAAAAAAA/$app"

# CE-PC-3: Wrong-depth path (app == session without $app_path) must fail mark.
mkdir -p "$base/mac.FFFFFFFF/Contents/MacOS" "$base/mac.FFFFFFFF/Contents/UE/Undercast/Content/Paks"
touch "$base/mac.FFFFFFFF/Contents/Info.plist"
printf '#!/bin/sh\n' > "$base/mac.FFFFFFFF/Contents/MacOS/Undercast"
chmod +x "$base/mac.FFFFFFFF/Contents/MacOS/Undercast"
for f in pak ucas utoc; do echo "$f" > "$base/mac.FFFFFFFF/Contents/UE/Undercast/Content/Paks/Undercast-Mac.$f"; done
if "$cache" mark "$base" "$base/mac.FFFFFFFF" "$sha" 2> /dev/null; then fail "marked wrong-depth app path"; fi
[ ! -e "$base/mac.FFFFFFFF/try-revision" ] || fail "wrong-depth mark wrote a marker"
rm -rf "$base/mac.FFFFFFFF"

# Property fuzz: malformed SHAs are always rejected by both find (even if present in marker) and mark.
for badsha in "" "0123456789ABCDEF0123456789ABCDEF01234567" "${sha}a" "${sha:0:39}" \
              "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz" "$sha;id" "../$sha"; do
  printf '%s\n' "$badsha" > "$marker"
  miss "$badsha" "malformed sha '$badsha'"
  if "$cache" mark "$base" "$base/mac.AAAAAAAA/$app" "$badsha" 2> /dev/null; then
    fail "marked malformed sha '$badsha'"
  fi
done
printf '%s\n' "$sha" > "$marker"
hit "$sha" "$base/mac.AAAAAAAA/$app"

# FLO-5240 regression property: every scripted packaged Mac launch passes -LLM.
repo=$(cd "$(dirname "$0")/.." && pwd)
while IFS= read -r line; do
  case "$line" in
    *-LLM*) ;;
    *) fail "scripted Mac launch missing -LLM: $line" ;;
  esac
done < <(grep -E '("\$app/Contents/MacOS/Undercast"|open "\$app")' "$repo/scripts/mac" "$repo/scripts/try" | grep -v 'test -x')

echo "Package cache test passed"
