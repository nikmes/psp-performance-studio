# Sprint 5 — Replay, real workload, Phase 1 gate

> **Status:** Ready · **Phase:** 1 · **Dates:** TBD (one week)
> **Previous:** [Sprint 4 — Rolling recorder and crash safety](sprint-04-rolling-recorder.md) · **Next:** Phase 2 — Profiling

## Goal

Prove the pipeline on an actual application rather than the spike agent, show replay is reproducible, and close Phase 1 against its exit criteria with evidence.

## Scope boundary

This sprint ends Phase 1. It does **not** start profiling: no CPU sampling, no GE counters, no SDK instrumentation beyond running an existing application.

## Readiness

- Live capture with sessions, markers, quarantine and retention, verified on both lanes (Sprint 4).
- A ten-minute soak with zero unexplained loss (S4-05 evidence).
- Replay exists: `capture --watch` → `replay --summary`, with a content hash.
- The protocol is frozen at v1.1; ADR-0017 settles flow control.

## Decisions this sprint must make

Phase 1's exit criteria were written before anything ran. Three of them need an
interpretation recorded now, or the gate will argue about words instead of
evidence.

| Criterion | Literal reading | What Phase 1 can actually deliver |
|---|---|---|
| "One real workload captured and replayed" (**M1**) | An application instrumented for frame time | A real application running while the agent measures `mem.main_free`. Frame time needs the GE/CPU work of Phases 2–3; requiring it here would fail the gate for a reason the phase does not address |
| "Replay produces identical summaries **and rankings**" | Rankings of functions or draws | Summaries, byte-identical via content hash. Rankings need at least two comparable metrics, which arrive with the profiler |
| "Native GU and raylib-psp graphics-lab adapters are running" | Adapters producing benchmarks | Both adapters build and run a sample; the benchmark suite is Phase 5 |

**Adopted:** M1 means a real application whose footprint the agent observes and whose capture replays identically; rankings are explicitly deferred to Phase 2 with a note in the gate record; adapters mean "runs", not "benchmarks".

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S5-01 | Replay determinism at scale | psp | S | S4-05 | Ready | The soak trace replays twice with an identical content hash; a trace with one damaged chunk reports the gap and still summarises |
| S5-02 | Capture a real workload | psp | M | S4-05 | Ready | A real PSP application runs on lane B while the agent streams for 2 minutes; the trace's `mem.main_free` moves with the application; the application's build and revision are recorded |
| S5-03 | Replay the workload trace headlessly | psp | S | S5-02 | Ready | Summary identical across two runs; the trace opens without the console attached; provenance marks the data as measured, not synthetic |
| S5-04 | Graphics-lab adapters run | psp | M | — | Ready | One native GU sample and one raylib-psp sample build and run on lane B; frame time is **not** claimed; the run is recorded |
| S5-05 | Phase 1 gate review | psp | S | S5-01..S5-04 | Ready | Every Phase 1 exit criterion assessed with linked evidence; the three interpretations above recorded; deferred items named with their phase |
| S5-06 | Groom Phase 2 | psp | S | S5-05 | Ready | Phase 2's first sprint Ready, including what instrumentation the SDK must expose and how frame time will be measured |

## Implementation order

1. **S5-01 first**, device-free: it reuses the soak trace and can fail cheaply.
2. **S5-02** needs one locked lane session for the workload; batch S5-04 into it.
3. **S5-03** follows from S5-02, host-only.
4. **S5-05** then writes the gate with the evidence in hand.
5. **S5-06** closes the phase.

## Workload selection

Candidates, in order of preference:

| Candidate | Why | Risk |
|---|---|---|
| A raylib-psp sample built from `/home/psp/raylib-psp` | A real application with a known revision; already part of the ecosystem | It is lane A's neighbour project; running its binary on lane B is fine, but record its revision |
| A small homebrew of our own under `target/psp/workload/` | Fully under our control, deterministic | It is not really "an application"; would need labelling |
| The installed game on the console | Truly real | Unknown provenance and revision; do not use |

Adopted: the raylib-psp sample, with its commit recorded. If it does not build or run cleanly on lane B, fall back to a labelled synthetic workload **and say so at the gate**.

## Measurement plan

| Question | How |
|---|---|
| Is replay reproducible? | Two runs, compare `content_hash` |
| Does the agent see a real application? | `mem.main_free` before, during and after the workload |
| Do the adapters run? | Screenshot or a log line from each, recorded as evidence |

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| The workload cannot be run without disturbing its project | Time lost, or a broken neighbour | Treat it as read-only; run the built binary, never rebuild the checkout | Open |
| The gate is read literally | Phase 1 "fails" for work belonging to Phase 2 | Put the three interpretations in the gate record, with the ADR that settled credits | Open |
| `mem.main_free` barely moves for a small app | "Real workload" looks like a spike run | Choose a workload whose footprint is visible; report what moved | Open |
| Lane A is busy when a comparison is wanted | Only one lane measured | Lane B is the requirement; note if A was unavailable | Accepted |

## Definition of Done

- [ ] Replay hash identical across two runs of the soak trace.
- [ ] A damaged chunk is reported and the summary still produced.
- [ ] A real application captured for 2 minutes, with its revision recorded.
- [ ] Workload trace replays identically without the console.
- [ ] Both graphics-lab samples run, without claiming frame time.
- [ ] Phase 1 gate recorded with all criteria assessed and deferrals named.
- [ ] `./scripts/ci-local.sh` and `mkdocs build --strict` pass.
- [ ] Phase 2 first sprint Ready.

## Links

- [Phase 1 overview](phase-1.md)
- [Phase definition](../phases.md)
- [Sprint 4](sprint-04-rolling-recorder.md)
- [ADR-0017 flow control](../decisions/0017-flow-control-on-file-channel.md)
- [Measurements](../measurements/README.md)
- [Sprint process](README.md)
