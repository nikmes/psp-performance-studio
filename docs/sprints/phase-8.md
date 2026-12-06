# Phase 8 — Optimization and ecosystem evolution

> **Status:** Closed — 28 and 30 done, 29 superseded, 31 gate done · **Indicative sprints:** 28+ · **Phase definition:** [Phases](../phases.md)

Turn verified measurements into shipped improvements in PSPSDK, raylib-psp and the wider ecosystem.

## Sprint sequence

Sprints are planned after the Phase 7 review. Indicative focus:

| Sprint | Focus | Status |
|---|---|---|
| 28 | [SDK instrumentation package](sprint-28-sdk-instrumentation.md): reusable `--wrap` GE counters and frame split, adopted in both consumers and measured on both consoles | **Done** |
| 29 | [VFPU math and loader copy in raylib-psp](sprint-29-raylib-vfpu.md): execute the open P11-S5 tasks with frame-level A/B on both consoles | **Superseded — done upstream** |
| 30 | [Final pin verification and optimization catalog](sprint-30-final-pin-and-catalog.md): rebuild and run at `57192548`, catalog and pin guard | **Done** |
| 31 | [Phase 8 gate](sprint-31-phase-8-gate.md): all criteria with met/deviation/blocked rows | **Done** |

## Sprint 29 scope (groomed 2026-12-06; on hold)

Held until raylib-psp finalizes Phase 11 and the checkout is stable; see
[Sprint 29](sprint-29-raylib-vfpu.md) for the re-open conditions.

Sprint 29 applies measured improvements to raylib-psp, pinned at checkout
`/home/psp/raylib-psp`, commit `d7230789f26ca5d8b6e8cea05b60f3488d2d9513`
(clean tree at grooming time).

- Candidate subsystems, in the order the analysis file ranks them: `rlgl`
  (state/batching), `raymath` (VFPU paths), `rtextures` (swizzle/CLUT),
  `rshapes`, `rtext`, `rmodels`, `raudio`.
- Each change needs a before/after measurement on both consoles, a correctness
  check and a regression baseline; no change is accepted on a single run.
- One variable per experiment: one subsystem change at a time, control and
  control-again, as in Sprint 17.
- The checkout is not part of this repository; changes stay there until the
  catalog (Sprint 31) decides what is promoted. Do not touch unrelated files.
- `docs/analysis/raylib-psp.md` lists the techniques and the open questions;
  the license gate ([ADR-0016](../decisions/0016-distribution-and-licensing-gate.md))
  still applies before any code is copied into this repository.

## Phase gate

Each adopted technique has a before/after measurement on hardware, a correctness check and a regression baseline. The optimization catalog states what was adopted, what was rejected and why.

Gate review: [`2026-12-06-phase-8-gate.md`](../measurements/2026-12-06-phase-8-gate.md) — **closed with two recorded deviations** (upstream-delivered raylib evidence; no device regression in CI).

Follow-up: [Sprint 32 — raylib profiler attribution and counters](sprint-32-raylib-profiler.md), a bounded spike after the gate; it does not reopen the phase. Follow-up: [Sprint 32b — profiling-driven pass on Galaga, 3D and the 2D batcher](sprint-32b-raylib-galaga-optimisation.md). Follow-up: [Sprint 32c — SAS audio backend spike](sprint-32c-sas-audio.md).

## Links

- [Sprint process](README.md)
- [Phase 7](phase-7.md)
- [Ecosystem aim](../ecosystem.md)
- [Graphics library research](../analysis/graphics-libraries.md)
- [Benchmarking](../specs/benchmarking.md)
