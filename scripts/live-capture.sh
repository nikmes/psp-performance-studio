#!/usr/bin/env bash
# live-capture.sh - drive a live telemetry session over the adopted channel.
#
#   scripts/live-capture.sh --port 10000 --root /home/psp/psp-lanes/street \
#       --duration 20 --rate 60 --batch 60 --out /tmp/live-frames.bin
#
# The agent writes one file per frame under <root>/telemetry/out and polls
# <root>/telemetry/control.txt at 10 Hz. This script configures it, watches
# frames arrive, stops it from the host and measures stop latency.
set -euo pipefail

port=""
root=""
duration=60
run_for=20
rate=60
batch=60
write_delay=0
nonce=
out="/tmp/live-frames.bin"
prx="target/psp/telemetry/telemetry.prx"

while [ $# -gt 0 ]; do
  case "$1" in
    --port) port=$2; shift 2 ;;
    --root) root=$2; shift 2 ;;
    --duration) duration=$2; run_for=$2; shift 2 ;;
    --run-for) run_for=$2; shift 2 ;;
    --rate) rate=$2; shift 2 ;;
    --batch) batch=$2; shift 2 ;;
    --write-delay) write_delay=$2; shift 2 ;;
    --nonce) nonce=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    --prx) prx=$2; shift 2 ;;
    *) echo "usage: $0 --port N --root DIR [--duration S] [--rate HZ] [--batch N] [--out FILE]" >&2; exit 2 ;;
  esac
done

[ -n "$port" ] && [ -n "$root" ] || { echo "port and root are required" >&2; exit 2; }
[ -n "$nonce" ] || nonce=$(date +%s)
dir="$root/telemetry"
mkdir -p "$dir/out"
find "$dir/out" -name 'f-*.bin' -delete 2>/dev/null || true
cp "$prx" "$dir/telemetry.prx"

cat > "$dir/control.txt" <<CONF
command=config
rate_hz=$rate
batch_samples=$batch
duration_ms=$((duration * 1000))
write_delay_us=$write_delay
hello_nonce=$nonce
CONF

fifo=$(mktemp -u /tmp/live-fifo.XXXXXX)
log=$(mktemp /tmp/live-log.XXXXXX)
mkfifo "$fifo"
timeout $((duration + 60)) pspsh -p "$port" < "$fifo" > "$log" 2>&1 &
pid=$!
exec 3> "$fifo"
printf './telemetry/telemetry.prx\n' >&3

# Wait for the first frame, then report arrival rate while it runs.
waited=0
while [ -z "$(ls "$dir/out" 2>/dev/null | head -1)" ]; do
  sleep 0.02
  waited=$((waited + 1))
  [ "$waited" -gt 2500 ] && { echo "no frames after 50 s" >&2; break; }
done

t_start=$(date +%s%N)
sleep "$run_for"
frames_at_stop=$(find "$dir/out" -name 'f-*.bin' | wc -l)
elapsed_ms=$(( ($(date +%s%N) - t_start) / 1000000 ))

# Stop from the host and measure how long the agent takes to obey.
cat > "$dir/control.txt" <<CONF
command=stop
rate_hz=$rate
batch_samples=$batch
write_delay_us=$write_delay
hello_nonce=$nonce
CONF
t_stop=$(date +%s%N)
waited=0
while ! grep -q "RESULT" "$log" 2>/dev/null; do
  sleep 0.01
  waited=$((waited + 1))
  [ "$waited" -gt 1000 ] && break
done
stop_ms=$(( ($(date +%s%N) - t_stop) / 1000000 ))

printf 'close\n' >&3
exec 3>&-
wait "$pid" 2>/dev/null || true
rm -f "$fifo"

find "$dir/out" -name 'f-*.bin' | sort | xargs -r cat > "$out" 2>/dev/null || true
frames=$(find "$dir/out" -name 'f-*.bin' | wc -l)

echo "live: nonce=$nonce frames=$frames frames_at_stop=$frames_at_stop elapsed_ms=$elapsed_ms stop_ms=$stop_ms out=$out"
grep -E "RESULT|fail" "$log" | head -2
rm -f "$log"
