# Phase 5 — Graphics lab and benchmarks

> **Status:** In progress · **Indicative sprints:** 14–16 · **Phase definition:** [Phases](../phases.md)

Turn measurements into reproducible cross-library evidence. The harness and the first two adapters start in Phase 0–1 as a parallel track.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 14 | [Harness and native adapter](sprint-14-benchmark-harness.md) | **Done** |
| 15 | [raylib, PSPGL and OSLib adapters; display-mode contract](sprint-15-library-adapters.md) | **Ready** |
| 16 | [Cross-library comparison and the gate](sprint-16-comparison-and-gate.md) | **Ready** |

## Phase gate

The same benchmark reproduces within tolerance on the same device and firmware, a deliberate regression is detected, a cross-library difference is explained with GE/CPU evidence, every result names its environment, and CI can run analysis without hardware.

## Links

- [Sprint process](README.md)
- [Phase 4](phase-4.md)
- [Benchmarking spec](../specs/benchmarking.md)
- [Testing strategy](../testing-strategy.md)
