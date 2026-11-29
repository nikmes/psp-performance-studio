#!/usr/bin/env bash
# spin-counts.sh - run the instrumented and plain spin builds N times each.
#
#   PSP_LANE_OWNER=studio-1 scripts/spin-counts.sh --lane b --seconds 5 --runs 3 --out /tmp/sc
#
# One lane lock covers the batch. Each run resets the console, because a loaded
# PRX keeps running and a second load would sample the first.
set -euo pipefail

lane=""; seconds=5; runs=3; out=""
while [ $# -gt 0 ]; do
  case "$1" in
    --lane) lane=$2; shift 2 ;;
    --seconds) seconds=$2; shift 2 ;;
    --runs) runs=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    *) echo "usage: $0 --lane a|b [--seconds N] [--runs N] --out DIR" >&2; exit 2 ;;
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
"$TOOL" --lane "$lane" lock --purpose "spin counts $runs runs $seconds s" >/tmp/spin-lock.log 2>&1 </dev/null
cleanup() { "$TOOL" --lane "$lane" unlock >/dev/null 2>&1 || true; }
trap cleanup EXIT INT TERM

D="$ROOT/spin"; mkdir -p "$D" "$out"

for build in plain instr; do
  prx="target/psp/spin/spin-$build.prx"
  [ -f "$prx" ] || { echo "missing $prx (build plain and instrumented first)" >&2; exit 2; }
  for run in $(seq 1 "$runs"); do
    timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true
    sleep 3
    rm -f "$D/started.txt" "$D/result.txt" "$D/counters.txt" "$D/uid.txt"
    echo $((seconds * 1000)) > "$D/duration_ms"
    cp "$prx" "$D/spin-run.prx"
    timeout 30 pspsh -p "$PORT" -e "./spin/spin-run.prx" >/tmp/spin-load.log 2>&1 || true

    waited=0
    while [ ! -f "$D/result.txt" ]; do
      sleep 0.25
      waited=$((waited + 1))
      if [ "$waited" -gt 240 ]; then echo "run $build/$run did not finish" >&2; break; fi
    done

    mkdir -p "$out/$build-$run"
    cp "$D/result.txt" "$out/$build-$run/" 2>/dev/null || true
    cp "$D/counters.txt" "$out/$build-$run/" 2>/dev/null || true
    cp "$D/uid.txt" "$out/$build-$run/" 2>/dev/null || true
    # TextSize and the segment range for S8-02; the module is still resident.
    timeout 10 pspsh -p "$PORT" -e "modinfo @Spin" > "$out/$build-$run/modinfo.txt" 2>&1 || true
    echo "$build/$run: $(cat "$D/result.txt" 2>/dev/null || echo missing)"
  done
done
