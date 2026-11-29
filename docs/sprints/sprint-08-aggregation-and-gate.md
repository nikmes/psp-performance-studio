# Sprint 8 — Aggregation, code size and the Phase 2 gate

> **Status:** Planned · **Phase:** 2 · **Dates:** after Sprint 7
> **Previous:** [Sprint 7 — Instrumented hotpaths](sprint-07-sampling-hotpaths.md) · **Next:** Phase 3 — GE and frame timeline

## Goal

Answer where Allegrex time goes *between* functions, size the code the console
actually runs, and close Phase 2 on evidence rather than on activity.

## Readiness

- Counters are exact and ranked by cost ([Sprint 7](sprint-07-sampling-hotpaths.md)).
- `core/symbols` resolves ELF32 symbols with an explicit `unknown` bucket.
- `target/psp/spin/` has two functions with known costs and a plain control build.
- GU counters reproduce a known draw/vertex picture at +7.6 % cost.
- The profiler block is dead and sampling is deferred ([ADR-0018](../decisions/0018-sampling-requires-kernel.md), [ADR-0019](../decisions/0019-sampling-deferred.md)).

## Committed scope

| ID | Task | Owner | Size | Depends on | Acceptance |
|---|---|---|---|---|---|
| S8-01 | Caller/callee edges | psp | M | S7-05 | `spin` gains a three-level call chain; counters report edges `a>b`, `b>c` with counts matching the round arithmetic; the ranking still puts the heaviest leaf first |
| S8-02 | Code size and I-cache footprint | psp+host | M | S8-01 | Text size per module from `sceKernelQueryModuleInfo` and from the ELF agree within a stated tolerance; the hot functions' byte footprint is reported against the 16 KB instruction cache; a "fits / misses" verdict is stated with its evidence |
| S8-03 | Phase 2 gate evidence | all | S | S8-02 | One document lists: exact GU counts, cost-ranked hotpaths, overhead with spread, symbolization across modules, the profiler-block verdict, and the sampling deferral; every number carries provenance and environment |
| S8-04 | Groom Phase 3 | psp | S | S8-03 | Phase 3 sprint file exists and is Ready: GE draw calls, list inspection, frame timeline |

## Out of scope

- PC sampling. It is deferred and would need a new mechanism, not a new sprint.
- The Studio UI. It starts in Phase 6.
- Memory, VFPU, Media Engine and cache counters. They belong to Phase 4.

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Edge counters multiply the per-call cost | Overhead grows faster than the function count | Count edges only at the measured chain, not every call site; report cost | Open |
| ELF text size versus in-memory size differ by relocation and alignment | A "fits in I-cache" claim could be wrong | Report both, state which one the verdict uses | Open |
| Phase 2 gate drifts into Phase 3 evidence | Gate never closes | Gate document lists only the six named items | Open |
| Counters distort the ranking they produce | Wrong hotpath | Plain control arm and median of three runs, as in S7-04 | Known |

## Definition of Done

- [ ] Counters and edge counts measured on lane B, three runs, medians and spreads.
- [ ] Gate document under `docs/measurements/` with provenance.
- [ ] `scripts/ci-local.sh` passes; docs build strict.
- [ ] Sprint 7 and 8 retro notes written.

## Links

- Phase: [`phase-2.md`](phase-2.md)
- Next phase: [`phase-3.md`](phase-3.md)
- Decisions: [`../decisions/README.md`](../decisions/README.md)
