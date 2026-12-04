#!/usr/bin/env bash
# bench.sh - run one benchmark on one adapter, import its frames, write results.
#
#   PSP_LANE_OWNER=studio-1 scripts/bench.sh --bench B05 --adapter native \
#       --runs 3 --out /home/psp/evidence/benchmarks/2026-12-04
#
#   ... --instrument    use the counted build (validates counts, not timing)
#
# Adapters: native. Anything else prints adapter=absent: the raylib adapter
# needs a display and is deferred to Sprint 15.
set -euo pipefail

bench=""; adapter=""; runs=3; out=""; instrument=0
while [ $# -gt 0 ]; do
  case "$1" in
    --bench) bench=$2; shift 2 ;;
    --adapter) adapter=$2; shift 2 ;;
    --runs) runs=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    --instrument) instrument=1; shift ;;
    *) echo "usage: $0 --bench B01 [--adapter native] [--runs N] [--instrument] --out DIR" >&2; exit 2 ;;
  esac
done
[ -n "$bench" ] && [ -n "$adapter" ] && [ -n "$out" ] || { echo "bench, adapter and out are required" >&2; exit 2; }
[ -n "${PSP_LANE_OWNER:-}" ] || { echo "set PSP_LANE_OWNER first" >&2; exit 2; }

mkdir -p "$out"
if [ "$adapter" != "native" ]; then
  printf 'bench=%s\nadapter=absent\nreason=raylib requires a display; deferred to Sprint 15\n' \
    "$bench" > "$out/$bench-$adapter-absent.txt"
  echo "adapter=absent"
  exit 0
fi

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo"
source scripts/bench-env.sh
commit=$(git rev-parse --short HEAD 2>/dev/null || true)
[ -n "$commit" ] || { echo "bench: no git commit; refusing to write a result" >&2; exit 2; }
toolchain=$(psp-gcc --version 2>/dev/null | head -1 || echo unknown)

if [ "$instrument" = "1" ]; then
  prx="target/psp/bench/native/bench-native-instr.prx"
else
  prx="target/psp/bench/native/bench-native-plain.prx"
fi
[ -f "$prx" ] || { echo "bench: missing $prx (build it first)" >&2; exit 2; }

TOOL=/home/psp/raylib-psp/tools/psp-lane.sh
PORT=10000; ROOT=/home/psp/psp-lanes/street; BIN=/home/psp/toolchains/pspdev-street/bin
export PATH="$BIN:$PATH"

"$TOOL" --lane b status | grep -q "free" || { echo "lane b is busy" >&2; exit 4; }
"$TOOL" --lane b lock --purpose "bench $bench $runs runs" >/tmp/bench-lock.log 2>&1 </dev/null
cleanup() { "$TOOL" --lane b unlock >/dev/null 2>&1 || true; }
trap cleanup EXIT INT TERM

D="$ROOT/bench"; mkdir -p "$D"
frames="$D/$bench-native-frames.txt"

for run in $(seq 1 "$runs"); do
  timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true
  sleep 3
  rm -f "$D/result.txt" "$D/error.txt" "$frames"
  printf 'bench=%s\n' "$bench" > "$D/request.txt"
  cp "$prx" "$D/run.prx"
  timeout 60 pspsh -p "$PORT" -e "./bench/run.prx" >/tmp/bench-load.log 2>&1 || true

  waited=0
  while [ ! -f "$frames" ]; do
    sleep 0.1
    waited=$((waited + 1))
    if [ "$waited" -gt 300 ]; then echo "run $run produced no frames file" >&2; break; fi
  done

  mkdir -p "$out/$bench-$adapter/run-$run"
  cp "$frames" "$out/$bench-$adapter/run-$run/" 2>/dev/null || true
  cp "$D/result.txt" "$out/$bench-$adapter/run-$run/device.txt" 2>/dev/null || true

  ./build/host-debug/tools/cli/psp-studio-cli capture --frame-times "$frames" \
      --output "/tmp/$bench-$run.psptrace" >/dev/null
  summary=$(./build/host-debug/tools/trace-analyzer/trace-analyzer frames "/tmp/$bench-$run.psptrace" | tail -1)
  {
    echo "bench=$bench"
    echo "adapter=$adapter"
    echo "run=$run"
    echo "instrumented=$instrument"
    echo "$summary"
    echo "model=$BENCH_MODEL"
    echo "cfw=$BENCH_CFW"
    echo "toolchain=$toolchain"
    echo "library=pspsdk"
    echo "git_commit=$commit"
    echo "date=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  } > "$out/$bench-$adapter/run-$run/result.txt"
  echo "run $run: $summary"
done
