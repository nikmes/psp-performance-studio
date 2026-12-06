#!/usr/bin/env bash
# vita-session-request.sh - write hello.bin and upload it to the Vita.
#
#   scripts/vita-session-request.sh --dir /tmp/vita-session [--nonce N]
#       [--host 192.168.0.109] [--port 1337] [--remote ux0:/data/pspstudio/session]
#       [--cli build/host-release/tools/cli/psp-studio-cli]
#
# The agent reads hello.bin when it starts. Launch it afterwards
# (printf 'launch PSPS00001\n' | nc <host> 1338) and fetch with
# scripts/vita-fetch-session.sh.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
host="${VITA_HOST:-192.168.0.109}"
port="${VITA_FTP_PORT:-1337}"
remote="ux0:/data/pspstudio/session"
dir=""
nonce=0
cli="${PSP_STUDIO_CLI:-}"

usage() {
  echo "usage: $0 --dir DIR [--nonce N] [--host H] [--port P] [--remote PATH] [--cli PATH]" >&2
  exit 2
}

while [ $# -gt 0 ]; do
  case "$1" in
    --host) host=$2; shift 2 ;;
    --port) port=$2; shift 2 ;;
    --dir) dir=$2; shift 2 ;;
    --nonce) nonce=$2; shift 2 ;;
    --remote) remote=$2; shift 2 ;;
    --cli) cli=$2; shift 2 ;;
    *) usage ;;
  esac
done

[ -n "$dir" ] || usage

if [ -z "$cli" ]; then
  for candidate in "$repo_root/build/host-release/tools/cli/psp-studio-cli" \
                   "$repo_root/build/host-debug/tools/cli/psp-studio-cli"; do
    if [ -x "$candidate" ]; then
      cli=$candidate
      break
    fi
  done
fi
[ -n "$cli" ] || { echo "vita-session-request: no CLI found; build it or pass --cli" >&2; exit 2; }
command -v curl >/dev/null || { echo "vita-session-request: curl is required" >&2; exit 2; }

"$cli" identity-request --dir "$dir" --nonce "$nonce"
curl -sS --ftp-create-dirs -T "$dir/hello.bin" "ftp://$host:$port/$remote/hello.bin" \
  -o /dev/null
echo "uploaded hello.bin to ftp://$host:$port/$remote/"
