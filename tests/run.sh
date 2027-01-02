#!/bin/sh
# Checks the logic of Stub without a display, then opens the real app on a
# pretended one and looks at what it wrote.
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
app=$(dirname "$here")
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
zinc=${ZINC:-zinc}
[ -x "$app/build/package/stub" ] || { echo "Run build.sh first." >&2; exit 1; }
(cd "$here/logic" && "$zinc" build --offline . -O3 -o "$out/logic") >/dev/null &
(cd "$here/fuzz" && "$zinc" build --offline . -O1 -o "$out/fuzz") >/dev/null
wait $!
STUB_TEST="$out/notes" STUB_PART=write "$out/logic"
STUB_TEST="$out/notes" STUB_PART=read "$out/logic"
# More of them, and others: STUB_RUNS=5000 STUB_SEED=9000 sh tests/run.sh
SDL_VIDEO_DRIVER=dummy STUB_TEST="$out/random" "$out/fuzz"

export SDL_VIDEO_DRIVER=dummy STUB_HOME="$out/home" STUB_FONTS="$app/fonts" STUB_STILL=1
code=0
timeout -s TERM 3 "$app/build/package/stub" || code=$?
[ "$code" = 124 ] || { echo "Stub ended by itself with $code" >&2; exit 1; }
grep -q 'Start here' "$STUB_HOME"/*.note
grep -q '^stub 1' "$STUB_HOME/stub.conf"
echo "opens and keeps its notes"
