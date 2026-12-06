#!/usr/bin/env bash
# Builds the release archive with CPack and writes a SHA-256 file beside it.
# Usage: scripts/package.sh [build-dir]   (default: build/host-release)
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${1:-$repo_root/build/host-release}"

cd "$build_dir"
cpack --config CPackConfig.cmake

archive="$(ls -1t psp-performance-studio-*.tar.gz | head -n 1)"
sha256sum "$archive" > "$archive.sha256"
echo "archive:  $build_dir/$archive"
echo "checksum: $build_dir/$archive.sha256"
