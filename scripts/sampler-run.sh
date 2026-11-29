#!/usr/bin/env bash
# sampler-run.sh - run the kernel sampler on one lane and fetch its samples.
#
#   PSP_LANE_OWNER=studio-1 scripts/sampler-run.sh --lane b --rate 1000 --seconds 5 --out /tmp/s.bin
set -euo pipefail

lane=""; rate=1000; seconds=5; out=""
while [ $# -gt 0 ]; do
  case "$1" in
    --lane) lane=$2; shift 2 ;;
    --rate) rate=$2; shift 2 ;;
    --seconds) seconds=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    *) echo "usage: $0 --lane a|b [--rate HZ] [--seconds N] [--out FILE]" >&2; exit 2 ;;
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
"$TOOL" --lane "$lane" lock --purpose "sampler $rate Hz ${seconds}s" >/tmp/sampler-lock.log 2>&1 </dev/null
cleanup() { "$TOOL" --lane "$lane" unlock >/dev/null 2>&1 || true; }
trap cleanup EXIT INT TERM

timeout 10 pspsh -p "$PORT" -e "echo ok" 2>/dev/null | grep -q ok ||
  { echo "lane $lane does not answer" >&2; exit 4; }

D="$ROOT/sampler"; mkdir -p "$D"
cp target/psp/sampler/sampler.prx "$D/"
rm -f "$D/samples.bin" "$D/done.txt"
cat > "$D/request.txt" <<CONF
rate_hz=$rate
duration_ms=$((seconds * 1000))
CONF

timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true; sleep 3
timeout 40 pspsh -p "$PORT" -e "./sampler/sampler.prx" >/tmp/sampler.log 2>&1 || true

waited=0
while [ ! -f "$D/done.txt" ]; do
  sleep 0.2
  waited=$((waited + 1))
  [ "$waited" -gt 200 ] && { echo "sampler did not finish" >&2; break; }
done

[ -f "$D/samples.bin" ] || { echo "no samples.bin" >&2; exit 1; }
cp "$D/samples.bin" "$out"
echo "samples -> $out ($(stat -c %s "$out") bytes)"
