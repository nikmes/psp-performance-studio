# Phase 5 — Graphics lab and benchmarks

> **Status:** Done — Sprint 17 follow-up open · **Indicative sprints:** 14–17 · **Phase definition:** [Phases](../phases.md)

Turn measurements into reproducible cross-library evidence. The harness and the first two adapters start in Phase 0–1 as a parallel track.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 14 | [Harness and native adapter](sprint-14-benchmark-harness.md) | **Done** |
| 15 | [raylib, PSPGL and OSLib adapters; display-mode contract](sprint-15-library-adapters.md) | **Ready** |
| 16 | [Cross-library comparison and the gate](sprint-16-comparison-and-gate.md) | **Done** |
| 17 | [Is a vsync-free window reachable?](sprint-17-vsync-free-window.md) | **Ready** |

## Phase gate

The same benchmark reproduces within tolerance on the same device and firmware, a deliberate regression is detected, a cross-library difference is explained with GE/CPU evidence, every result names its environment, and CI can run analysis without hardware.

## Gate evidence

[`../measurements/2026-12-04-phase-5-gate.md`](../measurements/2026-12-04-phase-5-gate.md) — passed with one recorded limitation: the vsync-bound frame cannot attribute a cross-library difference beyond one vblank.

## Links

- [Sprint process](README.md)
- [Phase 4](phase-4.md)
- [Benchmarking spec](../specs/benchmarking.md)
- [Testing strategy](../testing-strategy.md)
