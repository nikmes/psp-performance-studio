#!/usr/bin/env bash
# Serve the PSP Performance Studio documentation on 0.0.0.0:9001.
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BIND_ADDR="0.0.0.0:9001"
cd "$ROOT_DIR"

if [[ ! -f mkdocs.yml ]]; then
  echo "error: mkdocs.yml not found in $ROOT_DIR" >&2
  exit 1
fi

if command -v mkdocs >/dev/null 2>&1; then
  MKDOCS="$(command -v mkdocs)"
elif [[ -x "$HOME/mkdocs-venv/bin/mkdocs" ]]; then
  MKDOCS="$HOME/mkdocs-venv/bin/mkdocs"
elif [[ -x "$ROOT_DIR/.venv/bin/mkdocs" ]]; then
  MKDOCS="$ROOT_DIR/.venv/bin/mkdocs"
else
  echo "error: mkdocs was not found." >&2
  echo "Install the documentation tooling with:" >&2
  echo "  pip install -r requirements-docs.txt" >&2
  exit 1
fi

if command -v ss >/dev/null 2>&1 && ss -ltn 2>/dev/null | awk '{print $4}' | grep -qE '[:.]9001$'; then
  echo "error: port 9001 is already in use." >&2
  exit 1
fi

echo "Serving PSP Performance Studio documentation"
echo "  bind: $BIND_ADDR"
echo "  local: http://127.0.0.1:9001/"
echo "  LAN:   http://<this-host-ip>:9001/"
echo

stopping=0
trap 'stopping=1' INT TERM

while (( stopping == 0 )); do
  if "$MKDOCS" serve -a "$BIND_ADDR"; then
    status=0
  else
    status=$?
  fi

  if (( stopping == 1 )); then
    break
  fi

  echo "mkdocs exited with status $status; restarting in 2 seconds..." >&2
  sleep 2
done

echo "Documentation server stopped."
