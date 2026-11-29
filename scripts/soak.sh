#!/usr/bin/env bash
# soak.sh - long capture on one lane, with the lock taken and released.
#
#   PSP_LANE_OWNER=studio-1 scripts/soak.sh --lane b --minutes 10 --out /tmp/soak-b.psptrace
#
# Locks the lane, runs the agent for the requested duration, captures with
# `capture --watch`, samples the host's RSS, then reports records, samples,
# markers and trace size. Unlocks on every exit path.
set -euo pipefail

lane=""; minutes=""; out=""
retain="20M"
while [ $# -gt 0 ]; do
  case "$1" in
    --lane) lane=$2; shift 2 ;;
    --minutes) minutes=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    --retain) retain=$2; shift 2 ;;
    *) echo "usage: $0 --lane a|b --minutes N --out FILE [--retain 20M]" >&2; exit 2 ;;
  esac
done
[ -n "$lane" ] && [ -n "$minutes" ] && [ -n "$out" ] || { echo "missing arguments" >&2; exit 2; }
[ -n "${PSP_LANE_OWNER:-}" ] || { echo "set PSP_LANE_OWNER first" >&2; exit 2; }

TOOL=/home/psp/raylib-psp/tools/psp-lane.sh
case "$lane" in
  a) PORT=11000; ROOT=/home/psp/psp-lanes/p1000; BIN=/home/psp/pspdev/bin ;;
  b) PORT=10000; ROOT=/home/psp/psp-lanes/street; BIN=/home/psp/toolchains/pspdev-street/bin ;;
  *) echo "lane must be a or b" >&2; exit 2 ;;
esac
export PATH="$BIN:$PATH"

"$TOOL" --lane "$lane" status | grep -q "free" || { echo "lane $lane is busy" >&2; exit 4; }
"$TOOL" --lane "$lane" lock --purpose "soak $minutes min" >/tmp/soak-lock.log 2>&1 </dev/null

WATCH=""; AGENT=""
cleanup() {
  [ -n "$WATCH" ] && kill "$WATCH" 2>/dev/null || true
  [ -n "$AGENT" ] && kill "$AGENT" 2>/dev/null || true
  "$TOOL" --lane "$lane" unlock >/dev/null 2>&1 || true
}
trap cleanup EXIT INT TERM

# A dead bridge must fail in seconds, not after the whole soak waits for an
# agent that was never launched.
# Clear modules left by an earlier failed run: a stale one occupies partition 1
# and makes the next load fail with 0x800200D9, which looks like a size problem.
timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true
sleep 3

if ! timeout 10 pspsh -p "$PORT" -e "echo ok" 2>/dev/null | grep -q ok; then
  echo "lane $lane does not answer on port $PORT (run: $TOOL --lane $lane up)" >&2
  exit 4
fi

D="$ROOT/telemetry"
mkdir -p "$D/out"
cp target/psp/telemetry/telemetry.prx "$D/telemetry.prx"
rm -rf "$D"/out/s* "$D"/out/*.bad
find "$D/out" -name 'f-*.bin' -delete 2>/dev/null || true

dur_ms=$((minutes * 60 * 1000))
nonce=$(( (RANDOM << 15 | RANDOM) & 0x7FFFFFFF ))
cat > "$D/control.txt" <<CONF
command=config
rate_hz=60
batch_samples=60
duration_ms=$dur_ms
write_delay_us=0
hello_nonce=$nonce
CONF

./build/host-debug/tools/cli/psp-studio-cli capture --watch "$D/out" --output "$out" \
  --duration $((minutes * 60 + 30))s --retain-size "$retain" > /tmp/soak-watch.log 2>&1 &
WATCH=$!

fifo=$(mktemp -u /tmp/soak-ag.XXXX); mkfifo "$fifo"
timeout $((minutes * 60 + 120)) pspsh -p "$PORT" < "$fifo" > /tmp/soak-agent.log 2>&1 &
AGENT=$!
exec 3> "$fifo"
printf './telemetry/telemetry.prx\n' >&3

peak_rss=0
for _ in $(seq 1 $((minutes * 60))); do
  grep -q "RESULT\|fail" /tmp/soak-agent.log 2>/dev/null && break
  rss=$(ps -o rss= -p "$WATCH" 2>/dev/null | tr -d ' ' || true)
  [ -n "$rss" ] && [ "$rss" -gt "$peak_rss" ] && peak_rss=$rss
  sleep 1
done

printf 'close\n' >&3; exec 3>&-; wait "$AGENT" 2>/dev/null || true; rm -f "$fifo"
wait "$WATCH" 2>/dev/null || true

echo "--- agent ---"; grep -E "RESULT|fail" /tmp/soak-agent.log | head -1
echo "--- capture ---"; cat /tmp/soak-watch.log
echo "--- trace ---"; ls -l "$out" | awk '{print $5" bytes"}'
echo "peak_rss_kb=$peak_rss"
./build/host-debug/tools/cli/psp-studio-cli replay "$out" | grep -E "partial|chunks|records|samples|drops|streams|markers|sessions|quarantined|duration"
