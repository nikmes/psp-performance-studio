#!/usr/bin/env bash
# intprobe-run.sh - run the systimer interrupt probe on one lane.
#
#   PSP_LANE_OWNER=studio-1 scripts/intprobe-run.sh --lane b --cycle 3000000 --seconds 3 --out /tmp/ip
#   PSP_LANE_OWNER=studio-1 scripts/intprobe-run.sh --lane b --cycle 1000 --seconds 3 --workload spin --out /tmp/ip
#
# --cycle is passed to sceSTimerSetHandler unchanged; its unit is not documented
# reliably, so start long and step down. --workload spin loads target/psp/spin
# first, leaving a known user-mode hot loop resident while the probe samples.
set -euo pipefail

lane=""; cycle=3000000; seconds=3; out=""; workload="none"; source="systimer"; interval=1000
while [ $# -gt 0 ]; do
  case "$1" in
    --lane) lane=$2; shift 2 ;;
    --cycle) cycle=$2; shift 2 ;;
    --seconds) seconds=$2; shift 2 ;;
    --workload) workload=$2; shift 2 ;;
    --source) source=$2; shift 2 ;;
    --interval) interval=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    *) echo "usage: $0 --lane a|b [--cycle N] [--seconds N] [--workload spin|none] [--source systimer|vblank|preempt] [--interval US] --out DIR" >&2; exit 2 ;;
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
"$TOOL" --lane "$lane" lock --purpose "intprobe cycle=$cycle ${seconds}s $workload" >/tmp/intprobe-lock.log 2>&1 </dev/null
cleanup() { "$TOOL" --lane "$lane" unlock >/dev/null 2>&1 || true; }
trap cleanup EXIT INT TERM

timeout 10 pspsh -p "$PORT" -e "echo ok" 2>/dev/null | grep -q ok ||
  { echo "lane $lane does not answer" >&2; exit 4; }

D="$ROOT/intprobe"; mkdir -p "$D" "$out"
cp target/psp/intprobe/intprobe.prx "$D/"
rm -f "$D/samples.bin" "$D/diag.txt" "$D/done.txt"
cat > "$D/request.txt" <<CONF
source=$source
cycle=$cycle
interval_us=$interval
duration_ms=$((seconds * 1000))
CONF

timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true
sleep 3

if [ "$workload" = "spin" ]; then
  S="$ROOT/spin"; mkdir -p "$S"; cp target/psp/spin/spin.prx "$S/"
  echo $(( (seconds + 5) * 1000 )) > "$S/duration_ms"
  rm -f "$S/started.txt" "$S/result.txt"
  timeout 20 pspsh -p "$PORT" -e "./spin/spin.prx" >/tmp/intprobe-spin.log 2>&1 || true
  sleep 1
  [ -f "$S/started.txt" ] || echo "warning: spin never started" >&2
fi

timeout 40 pspsh -p "$PORT" -e "./intprobe/intprobe.prx" >/tmp/intprobe.log 2>&1 || true

waited=0
while [ ! -f "$D/done.txt" ]; do
  sleep 0.2
  waited=$((waited + 1))
  [ "$waited" -gt 250 ] && { echo "intprobe did not finish" >&2; break; }
done

cp "$D/samples.bin" "$out/" 2>/dev/null || echo "no samples.bin" >&2
cp "$D/diag.txt" "$out/" 2>/dev/null || echo "no diag.txt" >&2
[ -f "$D/done.txt" ] && echo "diag:" && cat "$D/diag.txt"
