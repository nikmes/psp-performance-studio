# Sprint 7 — Instrumented hotpaths

> **Status:** Done · **Phase:** 2 · **Dates:** 2026-11-29
> **Previous:** [Sprint 6 — Profiler block and instrumentation](sprint-06-profiler-block.md) · **Next:** [Sprint 8 — Aggregation, code size and the Phase 2 gate](sprint-08-aggregation-and-gate.md)

## Goal

Produce a per-function ranking on real hardware from **instrumentation**, with a
known answer to validate it against, and record why PC sampling cannot provide
that ranking on this firmware.

## Re-scope

This sprint was written around PC sampling. S7-01 tested every mechanism the
SDK exposes and found that no handler runs in the exception path, so no user PC
is readable at interrupt time. [ADR-0019](../decisions/0019-sampling-deferred.md)
defers sampling and adopts instrumentation; the sampling work survives as a
recorded negative result, and the remaining tasks move to counters.

The first round of sampling evidence was also invalid: `target/psp/spin/` loaded
but never ran a thread, so "beside the workload" meant "beside an idle kernel".
The workload is fixed and the conclusion was re-measured against it. See
[`../measurements/2026-11-29-interrupt-context.md`](../measurements/2026-11-29-interrupt-context.md).

## Readiness

- Link-time `--wrap` counters are proven on `gu-scene`: exact counts
  (2 000 draws / 6 000 vertices) at **+7.6 %** cost.
- `core/symbols` resolves ELF32 symbols with an explicit `unknown` bucket.
- `target/psp/spin/` now starts a real user thread (`spin-main`), writes
  `uid.txt`, `started.txt` and `result.txt`, and takes its duration from
  `host0:/spin/duration_ms`.
- `target/psp/intprobe/` exists as the instrument for any future sampling
  attempt; its four sources are documented.
- `capture --samples` and `trace-analyzer hotpaths` implement the PSPSAMP1 path
  and stay in the tree, unused until a sampling source exists.

## How instrumentation works

| Concern | Decision |
|---|---|
| Counter mechanism | Explicit counters in the workload for functions a linker wrapper cannot reach (same translation unit), `--wrap` where the call crosses a library boundary |
| Granularity | per function: call count and accumulated time via `sceKernelGetSystemTimeLow` around the body, both stored in fixed globals |
| Clock cost | the timestamp is two syscalls per call; measured, and the control arm reports it, rather than assumed cheap |
| Output | `host0:/spin/counters.txt`, one `name calls ticks` line per function, written at the end of the run |
| Rank input | the host reads counters directly; no trace round-trip, because the ranking question is about counters, not time series |
| Sentinel safety | sampling code rejects `0` and `0x7F800001` before classifying; a sentinel below the user boundary once produced a false "100 % user" run |
| Sampling | deferred; `intprobe` is not part of this sprint's acceptance |

## Decisions

| Decision | Adopted | Why |
|---|---|---|
| Profiling method for Phase 2 | instrumentation | the only mechanism that sees user code on ARK-5 |
| Ranking input | counters file, parsed by the CLI | direct, and it can be tested without a device |
| Ranking order | ticks descending, ties by name | a function called four times as often can still be cheaper; name ties keep runs comparable |
| Validation workload | `spin` with two loops of known ratio | one hot function alone cannot test a ranking's ordering |
| Overhead reporting | median of three, with spread | a single run cannot separate a real cost from a noisy console |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S7-01 | Probe interrupt sources for a user PC | psp | L | S6-02 | **Closed — negative** | Four sources tested against a verified running workload; no source yielded a user PC; recorded in [`../measurements/2026-11-29-interrupt-context.md`](../measurements/2026-11-29-interrupt-context.md) and [ADR-0019](../decisions/0019-sampling-deferred.md) |
| S7-02 | Instrument `spin` with two known loops | psp | M | S7-01 | **Done** | `counters.txt` reports `hot_loop` and `light_loop` counts that match the loop arithmetic exactly; `result.txt` still reports `rounds`; a `-DSPIN_PLAIN` build reports no counters |
| S7-03 | Rank counters on the host | host | M | S7-02 | **Done** | `trace-analyzer counts <file>` ranks by cost (ticks), shows calls and ticks per call, counts malformed lines explicitly, and orders equal costs by name |
| S7-04 | Measure instrumentation cost | psp | M | S7-02 | **Done** | Plain vs instrumented, three runs each, medians and spreads; cost as a percentage with the clock-call count stated |
| S7-05 | Validate against a known profile | psp | M | S7-03 | **Done** | `hot_loop` ranks first in three runs; its ratio to `light_loop` is within the expected band; any deviation is investigated and explained before close |
| S7-06 | Groom Sprint 8 | psp | S | S7-05 | **Done** | Sprint 8 Ready: caller/callee aggregation, code size and I-cache, Phase 2 gate |

## Results

Measured on lane B, 2026-11-29 — [`../measurements/2026-11-29-instrumented-hotpaths.md`](../measurements/2026-11-29-instrumented-hotpaths.md):

| Result | Value |
|---|---|
| Counts versus the loop arithmetic | exact: `hot_loop` = rounds, `light_loop` = 4 × rounds, 0 malformed |
| Ranking | `hot_loop` first, 606 µs/call versus `light_loop` 21.8 µs/call — the cheaper function has 4× the calls |
| Overhead | **+0.85 %** (7 233 vs 7 172 rounds in 5 s, three identical runs each) |
| Compiler hazard | `x += i` was folded away and measured 0.2 cycles/iteration; replaced with a shift/xor recurrence |

## Implementation order

1. **S7-02 first** — without counters there is nothing to rank.
2. **S7-03** host-side, no device, while S7-02 is being measured.
3. **S7-04 and S7-05** share one device session per build.
4. **S7-06** closes.

## Measurement plan

| Question | How |
|---|---|
| Do the counters match the code? | Compare reported counts with the arithmetic of the loop bodies and `rounds` |
| What does instrumenting cost? | Plain vs instrumented build, three runs each, reset between runs |
| Is the ranking stable? | Three runs; same order; ratio reported with spread |
| Is attribution honest? | Unknown lines and unresolved names appear as rows, never dropped |

## Blocker

**Closed.** The blocker was "no interrupt source can sample user code". It is
answered: none can, on ARK-5 through PSPSDK, and the work continues without one.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Clock syscalls dominate short functions | Cost is attributed to the probe, not the code | Report ticks per call and the two-syscall cost; keep timing optional | Open |
| Counters change inlining | Ranking differs from the plain build | `noinline` on measured functions; state it | Open |
| Instrumented build is slower, so I/O timing shifts | Cost percentage misread as application slowdown | Publish plain and instrumented medians side by side | Open |
| Counter file truncated by an exit fault | Lost ranking | written at the end of a clean run; a crashed run has no data, reported as such | Open |
| Sampling revisited without evidence | Repeat of S7-01 | `intprobe` stays; any retry must show a user EPC first | Known |

## Definition of Done

- [x] `scripts/ci-local.sh` passes.
- [x] S7-02..S7-05 measured on lane B with the workload verified running.
- [x] Measurement file under `docs/measurements/` with provenance.
- [x] ADR-0019 and Sprint 7 agree with what was measured.
- [x] `mkdocs build --strict` passes.

## Links

- Phase: [`phase-2.md`](phase-2.md)
- Decisions: [`../decisions/0019-sampling-deferred.md`](../decisions/0019-sampling-deferred.md)
- Previous evidence: [`../measurements/2026-11-29-sampling-mechanism.md`](../measurements/2026-11-29-sampling-mechanism.md)
