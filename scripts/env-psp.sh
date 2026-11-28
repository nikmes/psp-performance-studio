#!/usr/bin/env bash
# Source this file from bash/zsh: source scripts/env-psp.sh
# Lane B (this project) uses its own toolchain; use scripts/env-lane-b.sh or:
#   PSPDEV=/home/psp/toolchains/pspdev-street source scripts/env-psp.sh
# Do not execute it in a subshell; it must modify the current environment.

if [ -n "${VITASDK:-}" ]; then
  echo "error: VITASDK is active. Run 'unset VITASDK' or start a clean shell before sourcing env-psp.sh." >&2
  return 1 2>/dev/null || exit 1
fi

export PSPDEV="${PSPDEV:-$HOME/toolchains/pspdev}"

case ":$PATH:" in
  *":$PSPDEV/bin:"*) ;;
  *) export PATH="$PSPDEV/bin:$PATH" ;;
esac

echo "PSPDEV=$PSPDEV"
