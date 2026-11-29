#!/usr/bin/env bash
# gu-iterations.sh - run the plain and instrumented gu-scene builds N times each
# and collect per-iteration records.
#
#   PSP_LANE_OWNER=studio-1 scripts/gu-iterations.sh --lane b --runs 3 --out /tmp/gi
#
# gu-scene renders offscreen and records iterations, not displayed frames.
set -euo pipefail

lane=""; runs=3; out=""
while [ $# -gt 0 ]; do
  case "$1" in
    --lane) lane=$2; shift 2 ;;
    --runs) runs=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    *) echo "usage: $0 --lane a|b [--runs N] --out DIR" >&2; exit 2 ;;
  esac
done
[ -n "$lane" ] && [ -n "$out" ] || { echo "lane and out are required" >&2; exit 2; }
[ -n "${PSP_LANE_OWNER:-}" ] || { echo "set PSP_LANE_OWNER first" >&2; exit 2; }

TOOL=/home/psp/raylib-psp/tools/psp-lane.sh
case "$lane" in
  a) PORT=11000; ROOT=/home/psp/psp-lanes/p1000; BIN=/home/psp/pspdev/bin ;;
  b) PORT=10000; ROOT=/home/psp/psp-lanes/street; BIN=/home/psp/toolchains/pspdev-street/bin ;;
  *) echo "lane must be a or b" >&2; exit 2 ;;
esac
export PATH="$BIN:$PATH"

"$TOOL" --lane "$lane" status | grep -q "free" || { echo "lane $lane is busy" >&2; exit 4; }
"$TOOL" --lane "$lane" lock --purpose "gu-scene iterations $runs runs" >/tmp/gu-lock.log 2>&1 </dev/null
cleanup() { "$TOOL" --lane "$lane" unlock >/dev/null 2>&1 || true; }
trap cleanup EXIT INT TERM

D="$ROOT/gu-scene"; mkdir -p "$D" "$out"

for build in plain instr; do
  prx="target/psp/gu-scene/gu-scene-$build.prx"
  [ -f "$prx" ] || { echo "missing $prx (build both variants first)" >&2; exit 2; }
  for run in $(seq 1 "$runs"); do
    timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true
    sleep 3
    rm -f "$D/result.txt" "$D/iterations.txt" "$D/counters.txt"
    cp "$prx" "$D/gu-scene-run.prx"
    timeout 30 pspsh -p "$PORT" -e "./gu-scene/gu-scene-run.prx" >/tmp/gu-load.log 2>&1 || true

    waited=0
    while [ ! -f "$D/iterations.txt" ]; do
      sleep 0.1
      waited=$((waited + 1))
      if [ "$waited" -gt 100 ]; then echo "run $build/$run produced no iterations.txt" >&2; break; fi
    done

    mkdir -p "$out/$build-$run"
    cp "$D/result.txt" "$D/iterations.txt" "$D/counters.txt" "$out/$build-$run/" 2>/dev/null || true
    echo "$build/$run: $(cat "$D/result.txt" 2>/dev/null || echo missing)"
  done
done
