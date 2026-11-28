#!/usr/bin/env bash
# Source this file from bash/zsh: source scripts/env-vita.sh
# Do not execute it in a subshell; it must modify the current environment.

if [ -n "${PSPDEV:-}" ]; then
  echo "error: PSPDEV is active. Run 'unset PSPDEV' or start a clean shell before sourcing env-vita.sh." >&2
  return 1 2>/dev/null || exit 1
fi

export VITASDK="${VITASDK:-$HOME/toolchains/vitasdk}"

case ":$PATH:" in
  *":$VITASDK/bin:"*) ;;
  *) export PATH="$VITASDK/bin:$PATH" ;;
esac

echo "VITASDK=$VITASDK"
