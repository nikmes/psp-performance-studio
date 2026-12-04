#!/usr/bin/env bash
# bench-regress.sh - compare result runs against stored baselines.
#
#   scripts/bench-regress.sh --baseline docs/measurements/benchmarks \
#                            --results /home/psp/evidence/benchmarks/regress-o0
#
# The compared number is the preswap p50: the frame is vsync-bound, where a 10 %
# change is 1.7 ms and invisible below it. A row is comparable only when the
# model, CFW and window match the baseline; otherwise it is reported as
# incomparable and does not fail the run.
#
# Exit: 0 all pass or warn, 1 at least one regression above 10 %.
set -euo pipefail

baseline=""; results=""
while [ $# -gt 0 ]; do
  case "$1" in
    --baseline) baseline=$2; shift 2 ;;
    --results) results=$2; shift 2 ;;
    *) echo "usage: $0 --baseline DIR --results DIR" >&2; exit 2 ;;
  esac
done
[ -n "$baseline" ] && [ -n "$results" ] || { echo "--baseline and --results are required" >&2; exit 2; }

value_of() { sed -n "s/^$2=//p" "$1" | head -1; }

median() {
  [ $# -gt 0 ] || { echo 0; return; }
  printf '%s\n' "$@" | sort -n | awk '
    { a[NR] = $1 }
    END {
      if (NR % 2) print a[(NR + 1) / 2]
      else printf "%.0f\n", (a[NR / 2] + a[NR / 2 + 1]) / 2
    }'
}

failed=0
warned=0
printf '%-5s %-8s %10s %10s %8s  %s\n' bench adapter baseline new delta verdict

for base in "$baseline"/*.txt; do
  [ -f "$base" ] || continue
  bench=$(value_of "$base" bench)
  adapter=$(value_of "$base" adapter)
  base_p=$(value_of "$base" p50_preswap_us)
  base_window=$(value_of "$base" window)
  base_model=$(value_of "$base" model)
  base_cfw=$(value_of "$base" cfw)
  [ -n "$bench" ] && [ -n "$adapter" ] && [ -n "$base_p" ] || continue

  values=()
  incomparable=0
  for dir in "$results/$bench-$adapter"/run-*/; do
    [ -f "$dir/result.txt" ] || continue
    window=$(value_of "$dir/result.txt" window)
    model=$(value_of "$dir/result.txt" model)
    cfw=$(value_of "$dir/result.txt" cfw)
    p=$(value_of "$dir/result.txt" p50_preswap_us)
    if [ "$window" != "$base_window" ] || [ "$model" != "$base_model" ] || [ "$cfw" != "$base_cfw" ]; then
      incomparable=1
      continue
    fi
    [ -n "$p" ] && values+=("$p")
  done

  if [ ${#values[@]} -eq 0 ]; then
    if [ "$incomparable" = "1" ]; then verdict="incomparable"; else verdict="missing"; fi
    printf '%-5s %-8s %10s %10s %8s  %s\n' "$bench" "$adapter" "$base_p" "-" "-" "$verdict"
    continue
  fi
  if [ "$base_p" -eq 0 ]; then
    printf '%-5s %-8s %10s %10s %8s  %s\n' "$bench" "$adapter" "$base_p" "-" "-" "baseline zero"
    continue
  fi

  new_p=$(median "${values[@]}")
  delta=$(( (new_p - base_p) * 100 / base_p ))
  if [ "$delta" -gt 10 ]; then
    verdict="FAIL"; failed=$((failed + 1))
  elif [ "$delta" -gt 5 ]; then
    verdict="warn"; warned=$((warned + 1))
  else
    verdict="pass"
  fi
  printf '%-5s %-8s %10s %10s %7s%%  %s\n' "$bench" "$adapter" "$base_p" "$new_p" "$delta" "$verdict"
done

echo
echo "compared on preswap p50; >10% fails, 5-10% warns, incomparable rows are listed"
[ "$failed" -eq 0 ] || exit 1
exit 0
