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

step "package: CPack TGZ, required contents and checksum"
"$repo_root/scripts/package.sh" "$repo_root/build/host-release"
archive=$(ls -1t "$repo_root"/build/host-release/psp-performance-studio-*.tar.gz | head -n 1)
listing=$(tar -tzf "$archive")
for entry in include/pspstudio/capi/pspstudio.h lib/libpspstudio_capi.a \
             lib/libpspstudio_core.a bin/psp-studio-ui; do
  if ! printf '%s\n' "$listing" | grep -q "/$entry$"; then
    echo "missing from archive: $entry" >&2
    exit 1
  fi
done
(cd "$(dirname "$archive")" && sha256sum -c "$(basename "$archive").sha256")

step "ui parity: model against the CLI on committed fixtures"
UI="$repo_root/build/host-debug/tools/ui-parity/ui-parity"
CLI="$repo_root/build/host-debug/tools/trace-analyzer/trace-analyzer"
CAP="$repo_root/build/host-debug/tools/cli/psp-studio-cli"
"$UI" --cli "$CLI" --capture "$CAP" frames "$repo_root/tests/fixtures/ui/frames.txt" >/dev/null
"$UI" --cli "$CLI" counts "$repo_root/tests/fixtures/ui/counters.txt" >/dev/null
"$UI" --cli "$CLI" memory "$repo_root/tests/fixtures/ui/memory.txt" >/dev/null

step "ui smoke: parity, self-test and an offscreen snapshot"
UI_APP="$repo_root/build/host-debug/platform/linux/psp-studio-ui"
if [ -x "$UI_APP" ]; then
  parity=$(QT_QPA_PLATFORM=offscreen "$UI_APP" --open "$repo_root/tests/fixtures/ui/frames.txt" --parity)
  echo "$parity" | grep -q '^iterations=3$'
  echo "$parity" | grep -q '^p50_us=35$'
  QT_QPA_PLATFORM=offscreen "$UI_APP" --open "$repo_root/tests/fixtures/ui/frames.txt" --self-test >/dev/null
  "$CAP" capture --frame-times "$repo_root/tests/fixtures/ui/frames.txt" \
      --output /tmp/ui-timeline.psptrace >/dev/null
  timeline_parity=$(QT_QPA_PLATFORM=offscreen "$UI_APP" \
      --open "$repo_root/tests/fixtures/ui/frames.txt" --timeline /tmp/ui-timeline.psptrace --parity)
  echo "$timeline_parity" | grep -q '^windows=3$'
  QT_QPA_PLATFORM=offscreen "$UI_APP" --open "$repo_root/tests/fixtures/ui/frames.txt" \
      --timeline /tmp/ui-timeline.psptrace --self-test >/dev/null
  memory_parity=$(QT_QPA_PLATFORM=offscreen "$UI_APP" \
      --open "$repo_root/tests/fixtures/ui/frames.txt" \
      --memory "$repo_root/tests/fixtures/ui/memory.txt" \
      --usb "$repo_root/tests/fixtures/ui/usb.txt" --parity)
  echo "$memory_parity" | grep -q '^memory_free_before=786432$'
  QT_QPA_PLATFORM=offscreen "$UI_APP" --open "$repo_root/tests/fixtures/ui/frames.txt" \
      --memory "$repo_root/tests/fixtures/ui/memory.txt" \
      --usb "$repo_root/tests/fixtures/ui/usb.txt" \
      --benchmarks "$repo_root/tests/fixtures/bench" \
      --baseline "$repo_root/tests/fixtures/baseline" \
      --modules "$repo_root/tests/fixtures/ui/modules.bin" \
      --system "$repo_root/tests/fixtures/ui/system.txt" \
      --log "$repo_root/tests/fixtures/ui/log.txt" --self-test >/dev/null
  final_parity=$(QT_QPA_PLATFORM=offscreen "$UI_APP" \
      --open "$repo_root/tests/fixtures/ui/frames.txt" \
      --benchmarks "$repo_root/tests/fixtures/bench" \
      --baseline "$repo_root/tests/fixtures/baseline" \
      --modules "$repo_root/tests/fixtures/ui/modules.bin" \
      --system "$repo_root/tests/fixtures/ui/system.txt" \
      --log "$repo_root/tests/fixtures/ui/log.txt" --parity)
  echo "$final_parity" | grep -q '^bench_rows=1$'
  echo "$final_parity" | grep -q '^modules=2$'
  echo "$final_parity" | grep -q '^log_lines=3$'
  QT_QPA_PLATFORM=offscreen "$UI_APP" --open "$repo_root/tests/fixtures/ui/frames.txt" \
      --snapshot /tmp/psp-studio-ui-smoke.png 2>/dev/null
  test -s /tmp/psp-studio-ui-smoke.png
  mkdir -p /tmp/psp-studio-ui-live-empty
  live_out=$(QT_QPA_PLATFORM=offscreen "$UI_APP" --connect /tmp/psp-studio-ui-live-empty \
      --trace /tmp/psp-studio-ui-live.psptrace --seconds 1)
  echo "$live_out" | grep -q '^live_frames=0$'
  "$repo_root/build/host-debug/tools/trace-analyzer/trace-analyzer" verify \
      /tmp/psp-studio-ui-live.psptrace >/dev/null
else
  echo "SKIP ui app (Qt not available)"
fi

step "docs: strict build"
mkdocs build --strict

step "raylib-psp pin"
"$repo_root/scripts/check-raylib-pin.sh"

step "toolchains"
"$repo_root/scripts/check-toolchains.sh"

step "local CI passed"
