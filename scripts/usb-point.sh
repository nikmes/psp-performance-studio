#!/usr/bin/env bash
# usb-point.sh - run one usbmark point on one console and save the raw result.
#
#   scripts/usb-point.sh --port 10000 --root /home/psp/psp-lanes/street \
#       --direction read --block 65536 --total 4194304 --verify 0 --out /tmp/p.txt
#
# The bridge must already be running for that port, and the probe must be built
# (see target/psp/usbmark/Makefile).
#
# Each module run makes PSPLink reset its own shell. A command sent while that
# reset is in flight is swallowed silently, so every point waits for the shell
# to answer before sending it, and a point with no result is retried.
set -euo pipefail

port=""
root=""
direction="read"
block=65536
total=4194304
warmup_ms=1000
verify=0
timeout_s=30
retries=3
out=""

usage() {
  sed -n '2,9p' "$0" | sed 's/^# \{0,1\}//'
  exit 2
}

while [ $# -gt 0 ]; do
  case "$1" in
    --port) port=$2; shift 2 ;;
    --root) root=$2; shift 2 ;;
    --direction) direction=$2; shift 2 ;;
    --block) block=$2; shift 2 ;;
    --total) total=$2; shift 2 ;;
    --warmup-ms) warmup_ms=$2; shift 2 ;;
    --verify) verify=$2; shift 2 ;;
    --timeout) timeout_s=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    *) usage ;;
  esac
done

[ -n "$port" ] && [ -n "$root" ] || usage
[ -d "$root/usbmark" ] || { echo "missing $root/usbmark" >&2; exit 1; }
[ -f "$root/usbmark/usbmark.prx" ] || { echo "missing probe in $root/usbmark" >&2; exit 1; }

wait_ready() {
  local tries=$1
  for _ in $(seq 1 "$tries"); do
    if timeout 5 pspsh -p "$port" -e "echo ready" 2>/dev/null | grep -q ready; then
      return 0
    fi
    sleep 0.3
  done
  return 1
}

run_once() {
  local result_file="$root/usbmark/result.txt"
  local fifo pspsh_pid

  rm -f "$result_file"
  cat > "$root/usbmark/request.txt" <<EOF
direction=$direction
block_bytes=$block
total_bytes=$total
duration_ms=$((timeout_s * 1000))
warmup_ms=$warmup_ms
verify=$verify
data_path=host0:/usbmark/data.bin
result_path=host0:/usbmark/result.txt
EOF

  fifo=$(mktemp -u /tmp/usb-point-fifo.XXXXXX)
  mkfifo "$fifo"
  timeout "$timeout_s" pspsh -p "$port" < "$fifo" > /tmp/usb-point-pspsh.log 2>&1 &
  pspsh_pid=$!
  exec 3> "$fifo"
  printf './usbmark/usbmark.prx\n' >&3

  for _ in $(seq 1 150); do
    [ -f "$result_file" ] && break
    sleep 0.1
  done

  printf 'close\n' >&3
  exec 3>&-
  wait "$pspsh_pid" 2>/dev/null || true
  rm -f "$fifo"

  [ -f "$result_file" ]
}

attempt=1
while [ "$attempt" -le "$retries" ]; do
  if run_once; then
    cp "$root/usbmark/result.txt" "${out:-/dev/stdout}"
    wait_ready 20 || true
    exit 0
  fi
  echo "no result (attempt $attempt/$retries); waiting for the shell" >&2
  wait_ready 20 || true
  attempt=$((attempt + 1))
done

echo "point failed after $retries attempts" >&2
tail -5 /tmp/usb-point-pspsh.log >&2
exit 1
