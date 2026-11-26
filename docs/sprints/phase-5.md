# Phase 5 — Graphics lab and benchmarks

> **Status:** Planned · **Indicative sprints:** 14–16 · **Phase definition:** [Phases](../phases.md)

Turn measurements into reproducible cross-library evidence. The harness and the first two adapters start in Phase 0–1 as a parallel track.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 14 | Harness, native GU and raylib-psp adapters, B01–B30 subset and environment capture | Planned |
| 15 | PSPGL, OSLib MODv2 and openTRI adapters; equivalent-workload and best-native modes | Planned |
| 16 | Cross-library comparison, baselines, CI gates and Phase 5 gate | Planned |

## Phase gate

The same benchmark reproduces within tolerance on the same device and firmware, a deliberate regression is detected, a cross-library difference is explained with GE/CPU evidence, every result names its environment, and CI can run analysis without hardware.

## Links

- [Sprint process](README.md)
- [Phase 4](phase-4.md)
- [Benchmarking spec](../specs/benchmarking.md)
- [Testing strategy](../testing-strategy.md)
