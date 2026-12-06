# Phase 8 — Optimization and ecosystem evolution

> **Status:** In progress — Sprint 28 done on lane B; cross-console run pending · **Indicative sprints:** 28+ · **Phase definition:** [Phases](../phases.md)

Turn verified measurements into shipped improvements in PSPSDK, raylib-psp and the wider ecosystem.

## Sprint sequence

Sprints are planned after the Phase 7 review. Indicative focus:

| Sprint | Focus | Status |
|---|---|---|
| 28 | [SDK instrumentation package](sprint-28-sdk-instrumentation.md): reusable `--wrap` GE counters and frame split, adopted in both consumers and measured on both consoles | **In progress** |
| 29 | Apply measured improvements to raylib-psp subsystems (rlgl, raymath/VFPU, textures, shapes, models, text, audio) | Planned |
| 30 | Expand raylib-psp game features: tilemaps, physics, scenes, animation, particles | Planned |
| 31 | Publish the verified optimization catalog and regression baselines | Planned |

## Phase gate

Each adopted technique has a before/after measurement on hardware, a correctness check and a regression baseline. The optimization catalog states what was adopted, what was rejected and why.

## Links

- [Sprint process](README.md)
- [Phase 7](phase-7.md)
- [Ecosystem aim](../ecosystem.md)
- [Graphics library research](../analysis/graphics-libraries.md)
- [Benchmarking](../specs/benchmarking.md)
