#!/usr/bin/env bash
# vita-fetch-session.sh - copy the agent's session files from the Vita over FTP.
#
#   scripts/vita-fetch-session.sh --dir /tmp/vita-session
#       [--host 192.168.0.109] [--port 1337] [--remote ux0:/data/pspstudio/session]
#
# Fetches hello-ack.bin, caps.bin, identity.txt and, when the agent failed,
# session-error.txt. Stale local copies are removed first, so a failed launch
# cannot be read as a fresh answer. Exits 1 when neither an answer nor an error
# file exists on the device.
set -euo pipefail

host="${VITA_HOST:-192.168.0.109}"
port="${VITA_FTP_PORT:-1337}"
remote="ux0:/data/pspstudio/session"
dir=""

usage() {
  echo "usage: $0 --dir DIR [--host H] [--port P] [--remote PATH]" >&2
  exit 2
}

while [ $# -gt 0 ]; do
  case "$1" in
    --host) host=$2; shift 2 ;;
    --port) port=$2; shift 2 ;;
    --dir) dir=$2; shift 2 ;;
    --remote) remote=$2; shift 2 ;;
    *) usage ;;
  esac
done

[ -n "$dir" ] || usage
command -v curl >/dev/null || { echo "vita-fetch-session: curl is required" >&2; exit 2; }

mkdir -p "$dir"
for name in hello-ack.bin caps.bin identity.txt session-error.txt; do
  rm -f "$dir/$name"
done

echo "remote=ftp://$host:$port/$remote"

rc=0
for name in hello-ack.bin caps.bin identity.txt session-error.txt; do
  message=""
  failed=0
  message=$(curl -sS --fail -o "$dir/$name" "ftp://$host:$port/$remote/$name" 2>&1) || failed=$?
  if [ "$failed" -eq 0 ]; then
    echo "fetched $name ($(wc -c < "$dir/$name") bytes)"
  elif [ "$failed" -eq 78 ]; then
    rm -f "$dir/$name"
    echo "missing $name"
  else
    rm -f "$dir/$name"
    echo "vita-fetch-session: $name: $message" >&2
    rc=2
  fi
done

if [ "$rc" -ne 0 ]; then
  exit "$rc"
fi
if [ ! -f "$dir/hello-ack.bin" ] && [ ! -f "$dir/session-error.txt" ]; then
  echo "vita-fetch-session: neither an answer nor session-error.txt; was the agent launched?" >&2
  exit 1
fi
