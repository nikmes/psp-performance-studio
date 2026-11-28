#!/usr/bin/env bash
# channel-probe.sh - run the three host0: channel strategies and report them.
#
#   scripts/channel-probe.sh --port 10000 --root /home/psp/psp-lanes/street --out /tmp/channel.csv
#
# Measures, per strategy: latency from the agent's own start marker to the
# first frame the host can read, and the agent's time in open/close versus
# write. Module load time is excluded by the start marker.
set -euo pipefail

port=""
root=""
out="/dev/stdout"
prx="target/psp/channelprobe/channelprobe.prx"

while [ $# -gt 0 ]; do
  case "$1" in
    --port) port=$2; shift 2 ;;
    --root) root=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    --prx) prx=$2; shift 2 ;;
    *) echo "usage: $0 --port N --root DIR [--out CSV] [--prx PATH]" >&2; exit 2 ;;
  esac
done

[ -n "$port" ] && [ -n "$root" ] || { echo "port and root are required" >&2; exit 2; }
dir="$root/channel"
mkdir -p "$dir"
cp "$prx" "$dir/channelprobe.prx"

[ -f "$out" ] || echo "strategy,first_readable_ms,opens,failures,open_us,write_us" > "$out"

run_strategy() {
  local strategy=$1
  rm -f "$dir/frame-"*.bin "$dir/slot-"*.bin "$dir/stream-a.bin" \
        "$dir/done.txt" "$dir/start.txt"
  cat > "$dir/request.txt" <<CONF
strategy=$strategy
frames=32
frame_bytes=65536
interval_ms=10
CONF

  local fifo log pid
  fifo=$(mktemp -u /tmp/channel-fifo.XXXXXX)
  log=$(mktemp /tmp/channel-log.XXXXXX)
  mkfifo "$fifo"
  timeout 60 pspsh -p "$port" < "$fifo" > "$log" 2>&1 &
  pid=$!
  exec 3> "$fifo"
  printf './channel/channelprobe.prx\n' >&3

  local waited=0
  while [ ! -f "$dir/start.txt" ]; do
    sleep 0.005
    waited=$((waited + 1))
    [ "$waited" -gt 4000 ] && { echo "no start marker" >&2; break; }
  done

  local t0 t1 first_ms
  t0=$(date +%s%N)
  while :; do
    if ls "$dir" 2>/dev/null | grep -qE '^(frame-|slot-|stream-a)'; then break; fi
    sleep 0.002
    [ $(( ($(date +%s%N) - t0) / 1000000 )) -gt 5000 ] && break
  done
  t1=$(date +%s%N)
  first_ms=$(( (t1 - t0) / 1000000 ))

  waited=0
  while [ ! -f "$dir/done.txt" ]; do
    sleep 0.01
    waited=$((waited + 1))
    [ "$waited" -gt 3000 ] && break
  done

  printf 'close\n' >&3
  exec 3>&-
  wait "$pid" 2>/dev/null || true
  rm -f "$fifo"

  local opens failures open_us write_us
  opens=$(grep -o 'opens=[0-9]*' "$log" | tail -1 | cut -d= -f2 || true)
  failures=$(grep -o 'failures=[0-9]*' "$log" | tail -1 | cut -d= -f2 || true)
  open_us=$(grep -o 'open_us=[0-9]*' "$log" | tail -1 | cut -d= -f2 || true)
  write_us=$(grep -o 'write_us=[0-9]*' "$log" | tail -1 | cut -d= -f2 || true)
  if [ -z "${opens:-}" ]; then
    echo "  $strategy: no RESULT (launch swallowed?)" >&2
    rm -f "$log"
    return 1
  fi
  echo "$strategy,${first_ms},${opens:-0},${failures:-0},${open_us:-0},${write_us:-0}" >> "$out"
  echo "  $strategy: first readable ${first_ms} ms, opens ${opens:-?}, open ${open_us:-?} us, write ${write_us:-?} us" >&2
  rm -f "$log"
}

for strategy in a b c; do
  for attempt in 1 2 3; do
    if run_strategy "$strategy"; then break; fi
    echo "  retrying $strategy ($attempt/3)" >&2
    sleep 1
  done
done
