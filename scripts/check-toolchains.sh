#!/usr/bin/env bash
# Verify the host toolchains without modifying them.
set -u

failed=0
pass() { printf 'PASS  %s\n' "$1"; }
fail() { printf 'FAIL  %s\n' "$1"; failed=1; }

check_file() {
  local path="$1" label="$2"
  if [ -x "$path" ]; then
    pass "$label: $path"
  else
    fail "$label: missing $path"
  fi
}

check_tool() {
  local tool="$1" label="$2"
  if command -v "$tool" >/dev/null 2>&1; then
    pass "$label: $tool ($("$tool" --version 2>/dev/null | head -1))"
  else
    fail "$label: $tool not on PATH"
  fi
}

PSPDEV_ROOT="${PSPDEV:-$HOME/toolchains/pspdev}"
VITASDK_ROOT="${VITASDK:-$HOME/toolchains/vitasdk}"

echo "== Host tools =="
check_tool git "git"
check_tool cmake "cmake"
check_tool ninja "ninja"
check_tool mkdocs "docs"

echo
echo "== PSP toolchain =="
check_file "$PSPDEV_ROOT/bin/psp-gcc" "PSP compiler"
check_file "$PSPDEV_ROOT/bin/psp-g++" "PSP C++ compiler"
check_file "$PSPDEV_ROOT/bin/psp-ar" "PSP archiver"
if [ -x "$PSPDEV_ROOT/bin/psp-gcc" ]; then
  "$PSPDEV_ROOT/bin/psp-gcc" --version | head -1
fi

echo
echo "== Vita toolchain =="
check_file "$VITASDK_ROOT/bin/arm-vita-eabi-gcc" "Vita compiler"
check_file "$VITASDK_ROOT/bin/arm-vita-eabi-g++" "Vita C++ compiler"
check_file "$VITASDK_ROOT/bin/arm-vita-eabi-ar" "Vita archiver"
if [ -x "$VITASDK_ROOT/bin/arm-vita-eabi-gcc" ]; then
  "$VITASDK_ROOT/bin/arm-vita-eabi-gcc" --version | head -1
fi

echo
if [ "$failed" -ne 0 ]; then
  echo "One or more toolchains are missing."
  echo "PSP:  keep /home/psp/pspdev or install into /home/psp/toolchains/pspdev."
  echo "Vita: move or reinstall VitaSDK into /home/psp/toolchains/vitasdk."
  exit 1
fi

echo "All toolchains are available."
