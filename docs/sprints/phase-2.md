# Phase 2 — SDK instrumentation and CPU

> **Status:** In progress · **Indicative sprints:** 6–8 · **Phase definition:** [Phases](../phases.md)

Instrument the SDK and explain where Allegrex time goes.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 6 | GU/GUM counters behind a compile flag, sampling/instrumentation decision, symbol pipeline and first hotpath view | Planned |
| 7 | Caller/callee aggregation, per-thread view, code-size/I-cache footprint and unknown-symbol handling | Planned |
| 8 | Profiler-block probe, overhead validation, workload cross-checks and Phase 2 gate | Planned |

| Sprint | Focus | Status |
|---|---|---|
| 6 | [Profiler block and instrumentation](sprint-06-profiler-block.md) | **Done** |
| 7 | [Sampling and hotpaths](sprint-07-sampling-hotpaths.md) | **Ready** |

## Phase gate

SDK counters reproduce a known draw/vertex/command picture, hotpath rankings are stable, symbols resolve across the application and its modules, the profiler-block verdict is recorded, overhead is within the documented budget or clearly marked high-cost, and results match a known synthetic workload.

## Links

- [Sprint process](README.md)
- [Phase 1](phase-1.md)
- [Measurement methods](../specs/measurement-methods.md)
- [Benchmarking](../specs/benchmarking.md)
