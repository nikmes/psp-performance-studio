# Sprint 13 — VFPU, Media Engine, cache and the Phase 4 gate

> **Status:** Ready · **Phase:** 4 · **Dates:** after Sprint 12
> **Previous:** [Sprint 12 — Memory map](sprint-12-memory-map.md) · **Next:** Phase 5 — Graphics lab and benchmarks

## Goal

Price the VFPU honestly, state what the Media Engine and cache can and cannot be
asked, and close Phase 4 with a provenance audit rather than a feature list.

## Readiness

- [ADR-0015](../decisions/0015-vfpu-canonical-benchmark.md) fixes the VFPU
  benchmark's shape; the toolchain compiles VFPU assembly through `psp-gcc`.
- The Media Engine is a second Allegrex without the VFPU; no ME-side component
  exists in this repository yet.
- Cache miss counters are not exposed by any validated method; the profiler
  reports footprint against 16 KB and says so.
- Sprint 12's memory report gives the execution context for any VFPU timing.

## How it will work

| Concern | Decision |
|---|---|
| VFPU workload | one canonical kernel: 4×4 matrix multiply, scalar C and VFPU versions, same inputs, 100 000 iterations |
| VFPU exactness | both versions must produce identical results for integer-friendly inputs; a mismatch fails the benchmark before any timing is quoted |
| VFPU timing | `sceKernelGetSystemTimeLow` around the loop; three runs each; median and spread; ratio quoted with both times |
| VFPU thread attribute | the VFPU version runs in a thread created with `PSP_THREAD_ATTR_VFPU`; without it state is corrupted across switches |
| Media Engine availability | attempt a minimal ME start with an existing pattern; if it cannot be started from this context, record `not available` with the error code and stop |
| Cache verdict | search for a validated counter method; if none works, record `unavailable` and keep the footprint view |
| Provenance audit | every Phase 4 metric gets a `measured / derived / documented / unavailable` label and a link |
| Gate | the Phase 4 gate document lists each metric with its label; unsupported metrics are disabled with a reason |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S13-01 | VFPU kernel benchmark | psp | M | S12-04 | Ready | Scalar and VFPU versions agree bit-for-bit on the same inputs; three runs each give medians and spreads; the ratio is reported with both times and the thread attribute is stated |
| S13-02 | Media Engine availability | psp | S | S13-01 | Ready | A minimal ME start either runs a trivial workload and reports it, or reports `not available` with the error code; no partial claim |
| S13-03 | Cache verdict | psp | S | S13-02 | Ready | Either a validated method with numbers and its validation, or `unavailable` with the method that was tried and why it failed |
| S13-04 | Phase 4 gate | all | S | S13-03 | Ready | Gate document labels every Phase 4 metric measured/derived/documented/unavailable, links its evidence, and states what is disabled |

## Out of scope

- A general VFPU math library. The benchmark prices the unit; it does not become one.
- ME audio or video work. A trivial start is the whole ME scope here.
- Cache simulation or inferred miss rates.
- The graphics lab. It starts in Phase 5.

## Measurement plan

| Question | How |
|---|---|
| How much faster is VFPU? | Same kernel, same inputs, three runs each, medians quoted |
| Is the VFPU result correct? | Bit-for-bit comparison before timing |
| Can the ME be started? | One attempt, error code recorded if not |
| Is there a cache counter? | Documented search and attempt; `unavailable` is an acceptable result |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| VFPU state across threads | Corruption that never appears in a single-thread test | `PSP_THREAD_ATTR_VFPU` on the thread; state it in the result | Known |
| Optimiser removing the scalar loop | A fake speedup | `noinline`, volatile accumulation, bit-for-bit check first | Known |
| ME start needs kernel privilege or microcode | `not available` may be the answer | Record the error code; that is a valid gate result | Known |
| Cache "unavailable" read as failure | A gate item that looks unmet | The gate's criterion is an honest label, not a number | Known |

## Definition of Done

- [ ] VFPU benchmark measured, correctness first.
- [ ] ME and cache verdicts recorded with their attempts.
- [ ] Gate document with the provenance table.
- [ ] Sprint 14 (Phase 5) ready.
- [ ] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-4.md`](phase-4.md)
- Previous sprint: [`sprint-12-memory-map.md`](sprint-12-memory-map.md)
- Decision: [`../decisions/0015-vfpu-canonical-benchmark.md`](../decisions/0015-vfpu-canonical-benchmark.md)
