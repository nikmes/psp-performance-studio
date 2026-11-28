#!/usr/bin/env bash
# Local CI: the interim replacement for the hosted workflow while GitHub Actions
# billing is unresolved. Run from anywhere; it always operates on the repo root.
#
# Cross builds (psp/vita presets) are deliberately excluded: each needs exactly
# one SDK environment per shell, so they are verified separately with
# scripts/env-psp.sh or scripts/env-vita.sh.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_root"

step() { printf '\n=== %s ===\n' "$1"; }

step "host debug: configure, build, test"
cmake --preset host-debug
cmake --build --preset host-debug
ctest --preset host-debug --output-on-failure

step "host release: configure, build, test"
cmake --preset host-release
cmake --build --preset host-release
ctest --preset host-release --output-on-failure

step "cli smoke test"
"$repo_root/build/host-release/tools/cli/psp-studio-cli" --version

step "docs: strict build"
mkdocs build --strict

step "toolchains"
"$repo_root/scripts/check-toolchains.sh"

step "local CI passed"
