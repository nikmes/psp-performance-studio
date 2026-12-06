#!/usr/bin/env bash
# Checks that the raylib-psp checkout matches the recorded pin.
# Skips when the checkout is absent (CI on another machine).
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
manifest="$repo_root/manifests/raylib-psp.txt"

[ -f "$manifest" ] || { echo "missing $manifest" >&2; exit 2; }

field() { awk -F': ' -v key="$1" '$1 == key {print $2; exit}' "$manifest"; }
path="$(field Path)"
commit="$(field Commit)"

[ -n "$path" ] && [ -n "$commit" ] || { echo "manifest lacks Path or Commit" >&2; exit 2; }

if [ ! -d "$path/.git" ]; then
    echo "raylib-psp checkout absent at $path; pin check skipped"
    exit 0
fi

actual="$(git -C "$path" rev-parse --short HEAD)"
if [ "$actual" != "$commit" ]; then
    echo "raylib-psp pin mismatch: manifest $commit, checkout $actual" >&2
    exit 1
fi
echo "raylib-psp pin ok ($commit)"
