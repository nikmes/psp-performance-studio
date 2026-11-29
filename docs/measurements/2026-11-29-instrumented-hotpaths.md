# 2026-11-29 — Instrumented hotpaths and their cost

> **Status:** Measured · **Sprint:** 7 · **Phase:** 2
> **Related:** [`../sprints/sprint-07-sampling-hotpaths.md`](../sprints/sprint-07-sampling-hotpaths.md), [ADR-0019](../decisions/0019-sampling-deferred.md), [`2026-11-29-interrupt-context.md`](2026-11-29-interrupt-context.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, 64 MB, ARK-5, port 10000, `/home/psp/psp-lanes/street` |
| Toolchain | `pspdev-street`, `psp-gcc 15.2.0` |
| Workload | `target/psp/spin/`, thread `spin-main`, priority `0x18` |
| Builds | `spin-instr.prx` 154 314 B (`hot_loop` + `light_loop` counted), `spin-plain.prx` 153 658 B (`-DSPIN_PLAIN`, no counters) |
| Run | `scripts/spin-counts.sh`, 5 s per run, 3 runs per build, reset between runs |
| Provenance | **Measured** |

Each round calls `hot_loop` once (20 000 LCG steps) and `light_loop` four
times (1 000 shift/xor/add steps).

## Counts are exact

Instrumented run, `rounds=7172`:

| Run | `hot_loop` calls | `light_loop` calls | light/hot | Malformed |
|---|---|---|---|---|
| 1 | 7 172 | 28 688 | 4.0 | 0 |
| 2 | 7 172 | 28 688 | 4.0 | 0 |
| 3 | 7 172 | 28 688 | 4.0 | 0 |

`hot_loop` calls equal `rounds`; `light_loop` calls equal four times that. The
counters describe the loop bodies, not an estimate of them.

## Cost, ranked

`trace-analyzer counts` over run 1:

```
counts: 2 functions, 0 malformed lines
1  hot_loop  calls=7172  ticks_us=4347399  us_per_call=606.19
2  light_loop  calls=28688  ticks_us=624776  us_per_call=21.78
```

Per-call time is stable across the three runs: `hot_loop` 606.21 / 606.16 /
606.19 µs, `light_loop` 21.78 / 21.78 / 21.79 µs. The ratio is about **27.8×
per call**, and the cheaper function is called four times as often — a ranking
by call count would put it first and be wrong.

Accounted time is 4 972 175 µs of 5 002 276 µs elapsed (**99.4 %**); the
remainder is loop and counter bookkeeping outside the two measured bodies.

## Overhead

| Build | Run 1 | Run 2 | Run 3 | Median rounds | ms per round |
|---|---|---|---|---|---|
| Plain | 7 233 | 7 233 | 7 233 | **7 233** | 0.6913 |
| Instrumented | 7 172 | 7 172 | 7 172 | **7 172** | 0.6972 |

**Instrumentation cost: +0.85 %** — 61 fewer rounds in 5 000 ms, zero spread
between runs. The cost is two clock syscalls per call; on this workload each
call does real work, so the price is under 1 %. On a call-heavy loop with
microsecond bodies the same two syscalls cost 7.6 % (GU counters, draw and
texture calls in the low microseconds) — the cost follows the work per call,
not the instrumentation.

## A loop the compiler deleted

The first version of `light_loop` was `x += i` over 1 000 iterations. It
measured **0.2 cycles per iteration**, which is not a loop: GCC folds the sum
into `x + n(n-1)/2`. The function now uses a shift/xor recurrence with no
closed form, which measures about 21.8 µs per call — and the ranking is
unchanged because counts never depended on it.

This is the same class of error as a probe that reads a constant: the
instrument worked, the code had gone.

## Known-answer validation

| Check | Expected | Measured | Verdict |
|---|---|---|---|
| `hot_loop` call count | `rounds` | 7 172 = 7 172 | exact |
| `light_loop` call count | 4 × `rounds` | 28 688 | exact |
| Ranking top | `hot_loop` | `hot_loop`, 3/3 runs | exact |
| Per-call ratio stability | same across runs | ± 0.05 µs | stable |
| Malformed lines | 0 | 0 | exact |

## Artifacts

`/home/psp/evidence/spin/2026-11-29-b/`: `plain-{1,2,3}/result.txt`,
`instr-{1,2,3}/{result.txt,counters.txt,uid.txt}`. An earlier batch under
`2026-11-29/` holds the folded-loop version and is kept as the reason for the
change.

## Provenance

**Measured.** Counts are exact by construction and verified against `rounds`;
the overhead is the median of three runs per build with identical per-run
values; the ranking is three identical runs.
