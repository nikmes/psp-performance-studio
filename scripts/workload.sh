#!/usr/bin/env bash
# workload.sh - run a real application alongside the telemetry agent.
#
#   PSP_LANE_OWNER=studio-1 scripts/workload.sh --lane b \
#       --prx /home/psp/raylib-psp/psp-tests/ge_probe/ge_probe.prx \
#       --seconds 120 --out /tmp/workload.psptrace
#
#   ... --fault-after 60   reset mid-capture instead of stopping cleanly
#
# The workload is loaded with `pspsh -e`, which returns immediately and leaves
# the module resident; the agent then runs beside it. Both must fit the lane's
# 298 KiB load block.
set -euo pipefail

lane=""; prx=""; seconds=""; out=""; fault_after=0
while [ $# -gt 0 ]; do
  case "$1" in
    --lane) lane=$2; shift 2 ;;
    --prx) prx=$2; shift 2 ;;
    --seconds) seconds=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    --fault-after) fault_after=$2; shift 2 ;;
    *) echo "usage: $0 --lane a|b --prx FILE --seconds N --out FILE [--fault-after N]" >&2; exit 2 ;;
  esac
done
[ -n "$lane" ] && [ -n "$prx" ] && [ -n "$seconds" ] && [ -n "$out" ] || { echo "missing arguments" >&2; exit 2; }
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
"$TOOL" --lane "$lane" lock --purpose "workload $seconds s" >/tmp/workload-lock.log 2>&1 </dev/null

WATCH=""; AGENTFIFO=""
cleanup() {
  [ -n "$WATCH" ] && kill "$WATCH" 2>/dev/null || true
  [ -n "$AGENTFIFO" ] && rm -f "$AGENTFIFO"
  "$TOOL" --lane "$lane" unlock >/dev/null 2>&1 || true
}
trap cleanup EXIT INT TERM

timeout 10 pspsh -p "$PORT" -e "echo ok" 2>/dev/null | grep -q ok ||
  { echo "lane $lane does not answer (run: $TOOL --lane $lane up)" >&2; exit 4; }

# A stale module from a previous session occupies partition 1 and makes the
# workload fail with 0x800200D9, which looks like a size problem and is not.
timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true
sleep 3

D="$ROOT/telemetry"; W="$ROOT/workload"
mkdir -p "$D/out" "$W"
cp target/psp/telemetry/telemetry.prx "$D/telemetry.prx"
cp "$prx" "$W/"
workload_name=$(basename "$prx")
rm -rf "$D"/out/s* "$D"/out/*.bad
find "$D/out" -name 'f-*.bin' -delete 2>/dev/null || true

nonce=$(( (RANDOM << 15 | RANDOM) & 0x7FFFFFFF ))
cat > "$D/control.txt" <<CONF
command=config
rate_hz=60
batch_samples=60
duration_ms=$(( seconds * 1000 ))
write_delay_us=0
hello_nonce=$nonce
CONF

./build/host-debug/tools/cli/psp-studio-cli capture --watch "$D/out" --output "$out" \
  --duration $(( fault_after > 0 ? fault_after + 20 : seconds + 30 ))s --retain-size 50M > /tmp/workload-watch.log 2>&1 &
WATCH=$!

echo "loading workload $workload_name"
timeout 20 pspsh -p "$PORT" -e "./workload/$workload_name" >/tmp/workload-app.log 2>&1 || true
sleep 2
echo "modules containing '$workload_name': $(timeout 10 pspsh -p "$PORT" -e "modlist" 2>/dev/null | grep -ci "$(basename "$workload_name" .prx)")"

AGENTFIFO=$(mktemp -u /tmp/workload-ag.XXXX); mkfifo "$AGENTFIFO"
timeout $((seconds + 90)) pspsh -p "$PORT" < "$AGENTFIFO" > /tmp/workload-agent.log 2>&1 &
AGENT=$!
exec 3> "$AGENTFIFO"
printf './telemetry/telemetry.prx\n' >&3

if [ "$fault_after" -gt 0 ]; then
  sleep "$fault_after"
  echo "--- forced fault: reset at ${fault_after}s ---"
  timeout 15 pspsh -p "$PORT" -e "reset" 2>&1 | head -1 || true
else
  for _ in $(seq 1 $((seconds + 20))); do
    grep -q "RESULT\|fail" /tmp/workload-agent.log 2>/dev/null && break
    sleep 1
  done
fi

exec 3>&- 2>/dev/null || true
wait "$AGENT" 2>/dev/null || true
rm -f "$AGENTFIFO"; AGENTFIFO=""
wait "$WATCH" 2>/dev/null || true

echo "--- agent ---"; grep -E "RESULT|fail" /tmp/workload-agent.log | head -1 || true
echo "--- app ---"; tail -3 /tmp/workload-app.log || true
echo "--- capture ---"; cat /tmp/workload-watch.log
./build/host-debug/tools/cli/psp-studio-cli replay "$out" | grep -E "partial|records|samples|drops|streams|markers|sessions|quarantined|duration"
