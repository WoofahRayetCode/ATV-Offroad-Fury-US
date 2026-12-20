#!/usr/bin/env bash
# Headless smoke test of the packaged program at 4x: power-on to Training gameplay.
# Takes about one minute. All test files go to a temporary folder and are removed.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PC="$ROOT/ATV-Offroad-Fury-PC"
ISO="$ROOT/disc/ATV Offroad Fury (USA) (v3.01).iso"
[ -f "$ISO" ] || { echo "Missing disc image: $ISO" >&2; exit 1; }

TMP="$(mktemp -d)"
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) TMP="$(cd "$TMP" && pwd -W)" ;; esac
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/game" "$TMP/shots"

echo "Running 3,900 frames at 4x (about one minute)..."
cd "$PC"
set +e
PS2_SCALE=4 ./ps2run.exe --disc "$ISO" --game-dir "$TMP/game" --memcard "$TMP/game/verify.ps2" \
  --misses "$TMP/misses.txt" --frames 3900 \
  --press 300:start --press 600:cross --press 900:cross --press 1200:cross --press 1500:cross \
  --press 1800:cross --press 2100:cross --press 2400:cross --press 2700:cross --press 3000:cross \
  --press 3300:cross --press 3600:cross:300 \
  --frames-dir "$TMP/shots" --frame-every 300 > "$TMP/run.log" 2>&1
rc=$?
set -e
if [ "$rc" -ne 0 ]; then
  tail -40 "$TMP/run.log"
  echo "FAIL: ps2run exited with code $rc" >&2
  exit 1
fi

if [ -s "$TMP/misses.txt" ]; then
  echo "FAIL: untranslated code was reached:" >&2
  cat "$TMP/misses.txt" >&2
  exit 1
fi
FRAME="$TMP/shots/frame_03900.ppm"
[ -f "$FRAME" ] || { echo "FAIL: frame 3900 was not captured" >&2; exit 1; }
HDR="$(head -n 3 "$FRAME" | tr '\n' ' ')"
case "$HDR" in
  "P6 2556 1792 255 "*) ;;
  *) echo "FAIL: unexpected capture format: $HDR" >&2; exit 1 ;;
esac
grep -q '\[ee\] stopped after 3900 frames' "$TMP/run.log" || { echo "FAIL: run did not reach 3900 frames" >&2; exit 1; }

echo "PASS: 3,900 frames, 2556 x 1792 capture, exit 0, 0 missed code."
