#!/usr/bin/env bash
# bench.sh - run one benchmark on one adapter, import its three timings, write results.
#
#   PSP_LANE_OWNER=studio-1 scripts/bench.sh --bench B10 --adapter native --vsync \
#       --runs 3 --out /home/psp/evidence/benchmarks/2026-12-04
#
# The device writes three frame files per run (frame, preswap, swap). The window
# rule from Sprint 15 is applied to the library adapter: if preswap is below 25%
# of frame, the batch is deferred to the swap and the comparable window is the
# whole frame; otherwise submission is comparable.
set -euo pipefail

bench=""; adapter=""; runs=3; out=""; instrument=0; vsync=0; prx_override=""; lane="b"
while [ $# -gt 0 ]; do
  case "$1" in
    --bench) bench=$2; shift 2 ;;
    --adapter) adapter=$2; shift 2 ;;
    --lane) lane=$2; shift 2 ;;
    --runs) runs=$2; shift 2 ;;
    --out) out=$2; shift 2 ;;
    --instrument) instrument=1; shift ;;
    --vsync) vsync=1; shift ;;
    --prx) prx_override=$2; shift 2 ;;
    *) echo "usage: $0 --bench B10 [--adapter native|raylib] [--lane a|b] [--runs N] [--instrument] [--vsync] --out DIR" >&2; exit 2 ;;
  esac
done
[ -n "$bench" ] && [ -n "$adapter" ] && [ -n "$out" ] || { echo "bench, adapter and out are required" >&2; exit 2; }
[ -n "${PSP_LANE_OWNER:-}" ] || { echo "set PSP_LANE_OWNER first" >&2; exit 2; }

mkdir -p "$out"
case "$adapter" in
  native)
    if [ "$instrument" = "1" ]; then prx=target/psp/bench/native/bench-native-instr.prx
    else prx=target/psp/bench/native/bench-native-plain.prx; fi ;;
  raylib)
    prx=target/psp/bench/raylib/bench-raylib.prx ;;
  *)
    printf 'bench=%s\nadapter=absent\nreason=no adapter named %s\n' "$bench" "$adapter" \
      > "$out/$bench-$adapter-absent.txt"
    echo "adapter=absent"; exit 0 ;;
esac

[ -n "$prx_override" ] && prx="$prx_override"
repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo"
if [ "$lane" = "a" ]; then
  export BENCH_MODEL="${BENCH_MODEL:-PSP-1000 (1000), 32 MB}"
  export BENCH_CFW="${BENCH_CFW:-ARK-4}"
fi
source scripts/bench-env.sh
if [ -n "${BENCH_IDENTITY_DIR:-}" ]; then
  identity_text="$BENCH_IDENTITY_DIR/identity.txt"
  [ -f "$identity_text" ] || { echo "bench: no identity.txt in $BENCH_IDENTITY_DIR" >&2; exit 2; }
  BENCH_DEVICE_TYPE=${BENCH_DEVICE_TYPE:-$(sed -n 's/^device_type=//p' "$identity_text" | head -n1)}
  BENCH_FIRMWARE=${BENCH_FIRMWARE:-$(sed -n 's/^firmware=//p' "$identity_text" | head -n1)}
  if [ -z "$bench_model_set" ]; then
    BENCH_MODEL=$(sed -n 's/^model=//p' "$identity_text" | head -n1)
  fi
fi
commit=$(git rev-parse --short HEAD 2>/dev/null || true)
[ -n "$commit" ] || { echo "bench: no git commit; refusing to write a result" >&2; exit 2; }
toolchain=$(psp-gcc --version 2>/dev/null | head -1 || echo unknown)
[ -f "$prx" ] || { echo "bench: missing $prx (build it first)" >&2; exit 2; }

TOOL=/home/psp/raylib-psp/tools/psp-lane.sh
case "$lane" in
  a) PORT=11000; ROOT=/home/psp/psp-lanes/p1000; BIN=/home/psp/pspdev/bin ;;
  b) PORT=10000; ROOT=/home/psp/psp-lanes/street; BIN=/home/psp/toolchains/pspdev-street/bin ;;
  *) echo "lane must be a or b" >&2; exit 2 ;;
esac
export PATH="$BIN:$PATH"

"$TOOL" --lane "$lane" status | grep -q "free" || { echo "lane $lane is busy" >&2; exit 4; }
"$TOOL" --lane "$lane" lock --purpose "bench $bench $adapter $runs" >/tmp/bench-lock.log 2>&1 </dev/null
cleanup() { "$TOOL" --lane "$lane" unlock >/dev/null 2>&1 || true; }
trap cleanup EXIT INT TERM

D="$ROOT/bench"; mkdir -p "$D"
prxname="bench-$adapter.prx"

p50_of() { # file -> p50 from trace-analyzer frames
  local file=$1
  [ -f "$file" ] || { echo "n/a"; return; }
  "$repo/build/host-debug/tools/cli/psp-studio-cli" capture --frame-times "$file" \
    --output "/tmp/bench-$(basename "$file").psptrace" >/dev/null
  "$repo/build/host-debug/tools/trace-analyzer/trace-analyzer" frames \
    "/tmp/bench-$(basename "$file").psptrace" | tail -1 | sed -E 's/.*p50_us=([0-9]+).*/\1/'
}

for run in $(seq 1 "$runs"); do
  timeout 15 pspsh -p "$PORT" -e "reset" >/dev/null 2>&1 || true
  sleep 3
  rm -f "$D/result.txt" "$D/error.txt" "$D/$bench-$adapter-frame.txt" \
        "$D/$bench-$adapter-preswap.txt" "$D/$bench-$adapter-swap.txt"
  {
    echo "bench=$bench"
    case "$adapter" in
      native) echo "display=on"; [ "$vsync" = "1" ] && echo "vsync=on" ;;
    esac
  } > "$D/request.txt"
  cp "$prx" "$D/$prxname"
  timeout 90 pspsh -p "$PORT" -e "./bench/$prxname" >/tmp/bench-load.log 2>&1 || true

  waited=0
  while [ ! -f "$D/result.txt" ]; do
    sleep 0.1
    waited=$((waited + 1))
    if [ "$waited" -gt 600 ]; then echo "run $run produced no result.txt" >&2; break; fi
  done

  frame=$(p50_of "$D/$bench-$adapter-frame.txt")
  preswap=$(p50_of "$D/$bench-$adapter-preswap.txt")
  swap=$(p50_of "$D/$bench-$adapter-swap.txt")

  window="submission"
  if [ "$preswap" != "n/a" ] && [ "$frame" != "n/a" ] && [ "$frame" -gt 0 ]; then
    if [ "$swap" != "n/a" ] && [ "$swap" -le 1000 ]; then
      window="frame_novsync"   # the swap returned without waiting for the screen
    elif [ $((preswap * 100 / frame)) -lt 25 ]; then
      window="frame"
    fi
  fi

  mkdir -p "$out/$bench-$adapter/run-$run"
  cp "$D/$bench-$adapter-frame.txt" "$D/$bench-$adapter-preswap.txt" \
     "$D/$bench-$adapter-swap.txt" "$out/$bench-$adapter/run-$run/" 2>/dev/null || true
  {
    echo "bench=$bench"
    echo "adapter=$adapter"
    echo "run=$run"
    echo "instrumented=$instrument"
    echo "display=on"
    if [ "$adapter" = "raylib" ]; then
      echo "vsync=on"   # raylib's EndDrawing waits on eglSwapInterval; the swap time confirms it
    else
      echo "vsync=$([ "$vsync" = "1" ] && echo on || echo off)"
    fi
    echo "window=$window"
    echo "p50_frame_us=$frame"
    echo "p50_preswap_us=$preswap"
    echo "p50_swap_us=$swap"
    echo "device_type=${BENCH_DEVICE_TYPE:-1}"
    echo "model=$BENCH_MODEL"
    [ -n "${BENCH_FIRMWARE:-}" ] && echo "firmware=$BENCH_FIRMWARE"
    echo "cfw=$BENCH_CFW"
    echo "toolchain=$toolchain"
    echo "library=$([ "$adapter" = "raylib" ] && echo raylib || echo pspsdk)"
    echo "counts=$([ "$adapter" = "raylib" ] && echo partial || echo exact)"
    count_source=$(sed -n 's/^count_source=//p' "$D/result.txt" 2>/dev/null | head -n 1)
    [ -n "$count_source" ] && echo "count_source=$count_source"
    echo "git_commit=$commit"
    if [ "$instrument" = "1" ]; then
      echo "instr_lib_sha256=$(sha256sum target/psp/sdk/libpspstudio_instr.a | cut -d' ' -f1)"
      echo "sdk_commit=$(awk '$1 == "pspsdk" {print $2}' \
        "$(dirname "$(dirname "$(psp-config --pspsdk-path)")")/build.txt")"
    fi
    echo "date=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  } > "$out/$bench-$adapter/run-$run/result.txt"

  echo "run $run: frame=$frame preswap=$preswap swap=$swap window=$window"
done
