# Sprint 16 — Cross-library comparison, baselines and the Phase 5 gate

> **Status:** Done · **Phase:** 5 · **Dates:** 2026-12-04
> **Previous:** [Sprint 15 — Library adapters](sprint-15-library-adapters.md) · **Next:** Phase 6 — UI v1 (model and reference front end)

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
| Baseline | one file per benchmark **and adapter** under `docs/measurements/benchmarks/`, committed, naming model, CFW, window and commit |
| Which number a baseline holds | the **preswap p50** (submission / GE-wait for that adapter), because the frame is vsync-bound: a 10 % change in a 16.7 ms frame is 1.7 ms and invisible below that. The frame p50 is stored beside it for context |
| Regression rule | a new **preswap** p50 more than **10 %** above baseline on the same model/CFW/window fails; 5–10 % is a warning; below 5 % is noise |
| Cross-adapter comparison | on `frame` only, and only when both rows carry the same `window=`; preswap columns are printed but labelled "not cross-comparable" |
| Detecting a real regression | **double B10's draw count** (`DRAWS=200`): the same scene, twice the work, a known cause. `OPT=O0` was tried first and rejected by measurement — submission moved only 121 → 125 µs (+3 %), because the window is dominated by GU calls, not arithmetic |
| CI | `scripts/bench-regress.sh` reads two result directories and exits non-zero on failure; it needs no device |
| Gate document | labels every benchmark measured/absent, names the window for each, and states what was not compared and why |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S16-01 | Comparison report | host | M | S15-04 | **Done** | `scripts/bench-compare.sh` prints the table from result files; rows with a window mismatch print `not comparable` and the differing fields; no winner is declared |
| S16-02 | Baselines | host | M | S16-01 | **Done** | One baseline file per benchmark and adapter in `docs/measurements/benchmarks/`, naming model, CFW, window, commit, preswap p50 and frame p50 |
| S16-03 | Regression detection | host | M | S16-02 | **Done** | `scripts/bench-regress.sh` compares preswap p50, fails above 10 %, warns 5–10 %; the doubled-draw build triggers a 57 % failure and is recorded as the deliberate regression |
| S16-04 | Phase 5 gate | all | S | S16-03 | **Done** | Gate document lists each benchmark, its adapters, its window, its baseline and its label; the absence of openTRI and any missing adapter is stated |

## Out of scope

- Ranking libraries. The report compares numbers; explaining them is a human
  conclusion with evidence attached.
- Regression detection in CI without a device. The script runs host-side on
  stored results; producing new results still needs the console.
- The UI. Phase 6 consumes these files.

## Results

Measured 2026-12-04 — [`../measurements/2026-12-04-phase-5-gate.md`](../measurements/2026-12-04-phase-5-gate.md):

```
bench adapter  window    preswap      frame
B01   native   frame         452      16682
B01   raylib   frame          77      16717
B05   native   frame         141      16682
B05   raylib   frame         640      16716
B10   native   frame         121      16682
B10   raylib   frame         412      16715
```

- Baselines for eight bench/adapter rows are committed under
  `docs/measurements/benchmarks/`.
- The deliberate regression (B10, 200 draws) reads **191 µs against 121 µs =
  +57 %, FAIL**, exit 1. `OPT=O0` was rejected as a regression probe: +3 %.
- Frame values are within 35 µs across adapters; the vsync-bound window cannot
  separate the libraries, and the gate says so.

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
