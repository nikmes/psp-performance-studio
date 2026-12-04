# Sprint 16 — Cross-library comparison, baselines and the Phase 5 gate

> **Status:** Ready · **Phase:** 5 · **Dates:** after Sprint 15
> **Previous:** [Sprint 15 — Library adapters](sprint-15-library-adapters.md) · **Next:** Phase 6 — Windows UI v1

## Goal

Turn benchmark results into a comparison that names its window and its scene,
a baseline that can detect a regression, and a Phase 5 gate that closes on
evidence.

## Readiness

- The harness writes one result per run with model, CFW, toolchain, library,
  git commit and date.
- Native adapters for B01/B05/B10/B27 exist; the display-mode contract from
  Sprint 15 makes the library adapters comparable to them.
- `trace-analyzer frames` provides p50/p99 and total draws; no second
  percentile implementation exists.
- A known regression can be produced by rebuilding with counters enabled, which
  costs measurably more than the plain build — a deliberate slowdown with a
  known cause.

## How it will work

| Concern | Decision |
|---|---|
| Comparison input | result files only; the report never reads the console |
| Comparison table | per benchmark: adapter, p50, p99, draws, `window=`, `counts=`; a missing adapter is a row, not a gap |
| Ratio | p50 of one adapter over p50 of the other, printed with both numbers; the report says "lower is faster" and never "better library" |
| Window mismatch | if two adapters disagree on `window=`, the comparison prints `not comparable` for that row and says which field differed |
| Baseline | one file per benchmark under `docs/measurements/benchmarks/`, committed, naming the commit that produced it |
| Regression rule | a new p50 more than **10 %** above baseline on the same model/CFW/window fails; between 5 % and 10 % is a warning; below 5 % is noise |
| Detecting a real regression | run a counted build against the plain baseline: the counters cost more than 10 % on B05/B10, so the rule must fire |
| CI | `scripts/bench-regress.sh` reads two result directories and exits non-zero on failure; it needs no device |
| Gate document | labels every benchmark measured/absent, names the window for each, and states what was not compared and why |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S16-01 | Comparison report | host | M | S15-04 | Ready | `scripts/bench-compare.sh` prints the table from result files; rows with a window mismatch print `not comparable` and the differing fields; no winner is declared |
| S16-02 | Baselines | host | M | S16-01 | Ready | One baseline file per benchmark in `docs/measurements/benchmarks/`, naming model, CFW, window and commit |
| S16-03 | Regression detection | host | M | S16-02 | Ready | `scripts/bench-regress.sh` fails on a >10 % regression and warns between 5 and 10 %; a deliberately counted build triggers the failure |
| S16-04 | Phase 5 gate | all | S | S16-03 | Ready | Gate document lists each benchmark, its adapters, its window, its baseline and its label; the absence of openTRI and any missing adapter is stated |

## Out of scope

- Ranking libraries. The report compares numbers; explaining them is a human
  conclusion with evidence attached.
- Regression detection in CI without a device. The script runs host-side on
  stored results; producing new results still needs the console.
- The UI. Phase 6 consumes these files.

## Measurement plan

| Question | How |
|---|---|
| Is the comparison honest? | Window fields checked; mismatches are printed, not averaged |
| Does the baseline detect a regression? | Counted build against plain baseline, expected to exceed 10 % |
| Is a change real? | Same model, CFW, window and scene; otherwise `not comparable` |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Baselines age with toolchain changes | False regressions | Baseline files name the toolchain and commit; a different toolchain invalidates the row | Known |
| A 10 % threshold either hides or invents changes | Either failure | Warning band 5–10 %; the gate states the rule | Known |
| Missing adapters shrink the comparison | A table that looks complete | `adapter=absent` rows are printed | Resolved |

## Links

- Phase: [`phase-5.md`](phase-5.md)
- Previous sprint: [`sprint-15-library-adapters.md`](sprint-15-library-adapters.md)
