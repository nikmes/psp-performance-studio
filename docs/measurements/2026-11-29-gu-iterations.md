# 2026-11-29 — GU scene per-iteration time and draw counts

> **Status:** Measured · **Sprint:** 9 · **Phase:** 3
> **Related:** [`../sprints/sprint-09-ge-frame-time.md`](../sprints/sprint-09-ge-frame-time.md), [`2026-11-29-gu-counters.md`](2026-11-29-gu-counters.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, 64 MB, ARK-5, port 10000, `/home/psp/psp-lanes/street` |
| Toolchain | `pspdev-street`, `psp-gcc 15.2.0` |
| Scene | `target/psp/gu-scene/`, 200 iterations × 10 draws, offscreen, no display or swap |
| Builds | `gu-scene-plain.prx` 158 642 B, `gu-scene-instr.prx` 160 058 B |
| Run | `scripts/gu-iterations.sh`, 3 runs per build, reset between runs |
| Provenance | **Measured** |

## Counts

Every one of the 200 records in every instrumented run reads **10 draws,
30 vertices, 1 texture image**. The plain build writes `4294967295` on every
line, which the importer reports as `uninstrumented 200` and excludes from
totals.

| Run | Window draws | Window vertices | Window teximages | Run teximages (`counters.txt`) |
|---|---|---|---|---|
| 1 | 2 000 | 6 000 | 200 | 201 |
| 2 | 2 000 | 6 000 | 200 | 201 |
| 3 | 2 000 | 6 000 | 200 | 201 |

The window total is 200 texture images because the setup image happens before
the loop; the run total is 201. The first version leaked the setup count into
iteration 0 (which showed 2), which is how the discard after setup was found.

## Per-iteration time

| Build | Run | p50 µs | p99 µs | max µs | sum of lines | `result.txt` | gap |
|---|---|---|---|---|---|---|---|
| Plain | 1 | 30 | 67 | 95 | 6 131 | 6 275 | 2.29 % |
| Plain | 2 | 31 | 73 | 101 | 6 246 | 6 381 | 2.12 % |
| Plain | 3 | 30 | 31 | 33 | 6 015 | 6 161 | 2.37 % |
| Instr | 1 | 35 | 70 | 90 | 7 119 | 7 331 | 2.89 % |
| Instr | 2 | 35 | 37 | 38 | 7 017 | 7 228 | 2.92 % |
| Instr | 3 | 35 | 77 | 99 | 7 120 | 7 335 | 2.93 % |

- **p50 is stable**: plain 30 / 31 / 30 µs, instrumented 35 / 35 / 35 µs.
- **The sum is 2.1–2.9 % below `result.txt`**: the timed window runs from before
  `sceGuStart` to after `sceGuSync`, and the loop's bookkeeping — counter take,
  record store, loop increment — sits between windows. The gap is named, not
  absorbed into the tolerance.
- **p99 is not stable**: sporadic outliers of 67–101 µs appear in four of six
  runs while p50 is unchanged. They are real records, not parsing artefacts;
  their cause (host file system or scheduler) is not established here, so the
  sprint reports p50 as the stable quantity and p99 as an observed range.

## Instrumentation cost

| Measure | Plain | Instrumented | Cost |
|---|---|---|---|
| Median run total | 6 275 µs | 7 331 µs | **+16.8 %** |
| Median p50 per iteration | 30 µs | 35 µs | +16.7 % |

This is higher than Sprint 6's +7.6 % on the same scene, and the additions
explain why the comparison is not the same pair of builds: Sprint 6 measured
run totals with no per-iteration work, while this build takes counters every
iteration (a cross-object call), maintains two counter sets (cumulative and
per-iteration) and buffers five integers per iteration. The difference is
attributed to those additions; no further breakdown was measured.

## Host pipeline

```
capture --frame-times instr-1/iterations.txt --output gu.psptrace
imported 200 iterations ... to gu.psptrace
verify: ok, 1 chunks agree with the stored index
replay --summary: records 200, events 200, drops 0, gaps 0
frames: iterations 200  malformed 0  uninstrumented 0
        p50_us=35 p99_us=48 total_draws=2000 slowest_index=148 slowest_us=90
```

Plain input: `uninstrumented 200`, `total_draws=0` — the marker is counted, not
averaged. A file with one bad line imports 4 good records and reports
`(1 malformed lines)`; the trace itself reports `malformed 0` because that
counter describes payload sizes, not source lines.

## Artifacts

`/home/psp/evidence/gu-iterations/2026-11-29-b/`: `plain-{1,2,3}/` and
`instr-{1,2,3}/` with `iterations.txt`, `result.txt` and (instrumented)
`counters.txt`. The earlier `2026-11-29/` batch holds the setup-leak version.

## Provenance

**Measured** on lane B. Counts are exact and compared with the run counters;
p50 is the median of three runs with identical values; the sum gap and the p99
outliers are reported rather than smoothed.
