#!/usr/bin/env bash
# gu-capture.sh - run one gu-scene build with or without list capture.
#
#   PSP_LANE_OWNER=studio-1 scripts/gu-capture.sh --lane b --prx target/psp/gu-scene/gu-scene-instr.prx \
#       --threshold 0 --max-lists 2 --runs 3 --out /tmp/cap
#
# --threshold off removes the request file, which turns capture off.
set -euo pipefail

lane=""; prx=""; threshold="off"; max_lists=2; runs=1; out=""
while [ $# -gt 0 ]; do
  case "$1" in
    --lane) lane=$2; shift 2 ;;
    --prx) prx=$2; shift 2 ;;
    --threshold) threshold=$2; shift 2 ;;
    --max-lists) max_lists=$2; shift 2 ;;
    --runs) runs=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    *) echo "usage: $0 --lane a|b --prx FILE [--threshold N|off] [--max-lists N] [--runs N] --out DIR" >&2; exit 2 ;;
  esac
done
[ -n "$lane" ] && [ -n "$prx" ] && [ -n "$out" ] || { echo "lane, prx and out are required" >&2; exit 2; }
[ -f "$prx" ] || { echo "no such prx: $prx" >&2; exit 2; }
[ -n "${PSP_LANE_OWNER:-}" ] || { echo "set PSP_LANE_OWNER first" >&2; exit 2; }

TOOL=/home/psp/raylib-psp/tools/psp-lane.sh
case "$lane" in
  a) PORT=11000; ROOT=/home/psp/psp-lanes/p1000; BIN=/home/psp/pspdev/bin ;;
  b) PORT=10000; ROOT=/home/psp/psp-lanes/street; BIN=/home/psp/toolchains/pspdev-street/bin ;;
  *) echo "lane must be a or b" >&2; exit 2 ;;
esac
export PATH="$BIN:$PATH"

"$TOOL" --lane "$lane" status | grep -q "free" || { echo "lane $lane is busy" >&2; exit 4; }
"$TOOL" --lane "$lane" lock --purpose "gu capture $runs runs threshold=$threshold" >/tmp/gu-capture-lock.log 2>&1 </dev/null
cleanup() { "$TOOL" --lane "$lane" unlock >/dev/null 2>&1 || true; }
trap cleanup EXIT INT TERM

D="$ROOT/gu-scene"; mkdir -p "$D" "$out"

for run in $(seq 1 "$runs"); do
  timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true
  sleep 3
  rm -f "$D/result.txt" "$D/iterations.txt" "$D/counters.txt" "$D/lists.bin" "$D/capture_request"
  if [ "$threshold" != "off" ]; then
    printf 'threshold_us=%s\nmax_lists=%s\n' "$threshold" "$max_lists" > "$D/capture_request"
  fi
  cp "$prx" "$D/gu-scene-run.prx"
  timeout 30 pspsh -p "$PORT" -e "./gu-scene/gu-scene-run.prx" >/tmp/gu-capture-load.log 2>&1 || true

  waited=0
  while [ ! -f "$D/iterations.txt" ]; do
    sleep 0.1
    waited=$((waited + 1))
    if [ "$waited" -gt 100 ]; then echo "run $run produced no iterations.txt" >&2; break; fi
  done

  mkdir -p "$out/run-$run"
  cp "$D/result.txt" "$D/iterations.txt" "$D/counters.txt" "$D/lists.bin" "$out/run-$run/" 2>/dev/null || true
  echo "run $run: $(head -1 "$D/iterations.txt" 2>/dev/null)"
done
