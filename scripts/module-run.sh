#!/usr/bin/env bash
# module-run.sh - run one PRX that writes host0: files, N times, after a reset.
#
#   PSP_LANE_OWNER=studio-1 scripts/module-run.sh --lane b \
#       --prx target/psp/memmap/memmap.prx --dir memmap \
#       --files memory.txt --runs 2 --out /tmp/mm
#
# --files is a comma-separated list; the run waits for the first one and copies
# every file that exists afterwards.
set -euo pipefail

lane=""; prx=""; dir=""; files=""; runs=1; out=""
while [ $# -gt 0 ]; do
  case "$1" in
    --lane) lane=$2; shift 2 ;;
    --prx) prx=$2; shift 2 ;;
    --dir) dir=$2; shift 2 ;;
    --files) files=$2; shift 2 ;;
    --runs) runs=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    *) echo "usage: $0 --lane a|b --prx FILE --dir DIR --files a,b [--runs N] --out DIR" >&2; exit 2 ;;
  esac
done
[ -n "$lane" ] && [ -n "$prx" ] && [ -n "$dir" ] && [ -n "$files" ] && [ -n "$out" ] ||
  { echo "lane, prx, dir, files and out are required" >&2; exit 2; }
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
"$TOOL" --lane "$lane" lock --purpose "module-run $dir $runs" >/tmp/module-lock.log 2>&1 </dev/null
cleanup() { "$TOOL" --lane "$lane" unlock >/dev/null 2>&1 || true; }
trap cleanup EXIT INT TERM

D="$ROOT/$dir"; mkdir -p "$D" "$out"
first="${files%%,*}"

for run in $(seq 1 "$runs"); do
  timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true
  sleep 3
  IFS=',' read -r -a list <<< "$files"
  for name in "${list[@]}"; do rm -f "$D/$name"; done
  cp "$prx" "$D/run.prx"
  timeout 30 pspsh -p "$PORT" -e "./$dir/run.prx" >/tmp/module-load.log 2>&1 || true

  waited=0
  while [ ! -f "$D/$first" ]; do
    sleep 0.1
    waited=$((waited + 1))
    if [ "$waited" -gt 100 ]; then echo "run $run produced no $first" >&2; break; fi
  done

  mkdir -p "$out/run-$run"
  for name in "${list[@]}"; do
    cp "$D/$name" "$out/run-$run/" 2>/dev/null || true
  done
  echo "run $run: $(head -1 "$D/$first" 2>/dev/null)"
done
