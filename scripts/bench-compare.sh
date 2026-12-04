#!/usr/bin/env bash
# bench-compare.sh - print a comparison table from benchmark results.
#
#   scripts/bench-compare.sh --root /home/psp/evidence/benchmarks/2026-12-04
#
# Reads every <bench>-<adapter>/run-*/result.txt and prints the median p50 of
# preswap and frame per bench and adapter. Frame values are comparable across
# adapters only when both rows carry the same window=; preswap is per-adapter
# only, because native's window includes sceGuSync and the libraries' do not.
set -euo pipefail

root=""
while [ $# -gt 0 ]; do
  case "$1" in
    --root) root=$2; shift 2 ;;
    *) echo "usage: $0 --root DIR" >&2; exit 2 ;;
  esac
done
[ -n "$root" ] || { echo "--root is required" >&2; exit 2; }
[ -d "$root" ] || { echo "no such directory: $root" >&2; exit 2; }

tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT

for dir in "$root"/*/run-*/; do
  [ -f "$dir/result.txt" ] || continue
  bench=$(sed -n 's/^bench=//p' "$dir/result.txt")
  adapter=$(sed -n 's/^adapter=//p' "$dir/result.txt")
  window=$(sed -n 's/^window=//p' "$dir/result.txt")
  preswap=$(sed -n 's/^p50_preswap_us=//p' "$dir/result.txt")
  frame=$(sed -n 's/^p50_frame_us=//p' "$dir/result.txt")
  [ -n "$bench" ] && [ -n "$adapter" ] && [ -n "$preswap" ] && [ -n "$frame" ] || continue
  echo "$bench $adapter ${window:-?} $preswap $frame" >> "$tmp"
done

[ -s "$tmp" ] || { echo "no results under $root" >&2; exit 2; }

echo "median p50 per bench and adapter (us)"
printf '%-5s %-8s %-11s %10s %10s\n' bench adapter window preswap frame

sort -k1,1 -k2,2 "$tmp" | awk '
{
  key = $1 " " $2
  if (!(key in win)) { order[++n] = key; win[key] = $3; bench[key] = $1; adapter[key] = $2 }
  p[key, ++cp[key]] = $4
  f[key, ++cf[key]] = $5
}
function median(arr, count,   i, j, t) {
  for (i = 2; i <= count; ++i) {
    t = arr[i]; j = i - 1
    while (j > 0 && arr[j] > t) { arr[j+1] = arr[j]; --j }
    arr[j+1] = t
  }
  if (count % 2) return arr[(count + 1) / 2]
  return (arr[count / 2] + arr[count / 2 + 1]) / 2
}
END {
  for (i = 1; i <= n; ++i) {
    key = order[i]
    np = cp[key]; for (j = 1; j <= np; ++j) pv[j] = p[key, j]
    nf = cf[key]; for (j = 1; j <= nf; ++j) fv[j] = f[key, j]
    printf "%-5s %-8s %-11s %10.0f %10.0f\n", bench[key], adapter[key], win[key], median(pv, np), median(fv, nf)
  }
}'

echo
echo "note: preswap windows differ by adapter (native includes sceGuSync);"
echo "      frame rows are comparable only where window= matches."
