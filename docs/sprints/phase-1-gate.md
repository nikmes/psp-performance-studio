# Phase 1 Gate — Transport and telemetry

> **Status:** Accepted with recorded exceptions · **Date:** 2026-11-29 · **Phase:** 1
> **Plan:** [`sprint-05-replay-and-gate.md`](sprint-05-replay-and-gate.md)
> **Definition:** [`../phases.md`](../phases.md) · **Status page:** [`../status.md`](../status.md)

## Verdict

Phase 1 closes. Every exit criterion is either met with evidence, or met with a
recorded limitation whose resolution belongs to a named later phase. Nothing is
claimed as met that was not measured, and the three partials are stated here
rather than discovered at a Phase 2 review.

## Criteria

| Criterion | Verdict | Evidence |
|---|---|---|
| 30-minute capture, zero unexplained sample loss at the agreed rate | **Met** | 30 min at 60 Hz: 108 005 ticks, 109 806 expected and present, 0 drops — [`2026-11-29-thirty-minute-capture.md`](../measurements/2026-11-29-thirty-minute-capture.md) |
| Replay produces identical summaries **and rankings** | **Met for summaries; rankings deferred to Phase 2** | Hash `fde5f132141b7416` identical twice; rankings need two comparable metrics, which arrive with the profiler — recorded below |
| A forced application fault preserves the final buffered seconds | **Met as bounded loss, not zero** | Reset at 25 s: 24.0 s captured, ≈1 s (one batch) lost, `capture_stop` marker written — [`2026-11-29-workload-and-adapters.md`](../measurements/2026-11-29-workload-and-adapters.md) |
| Every stream reports rate and drops; no silent gaps | **Met** | `STREAM_INFO` carries `nominal_rate_hz`; drops are counted and reported; session and gap markers exist and are exercised |
| Link loss and reconnect do not corrupt the recording | **Met for restart; a physical unplug is untested** | Two sessions in one capture separated by directory and marker, on both lanes — [`2026-11-28-sessions-and-quarantine.md`](../measurements/2026-11-28-sessions-and-quarantine.md) |
| Every memo investigation target demonstrated or marked unsupported | **Met** | Table below |
| **M1** — one real workload captured and replayed headlessly | **Met** | `ge_probe` + agent: 7 201 ticks, 7 322 samples reconciled, 445 KiB footprint observed; replay hash stable — [`2026-11-29-workload-and-adapters.md`](../measurements/2026-11-29-workload-and-adapters.md) |
| Native GU and raylib-psp graphics-lab adapters running | **Native GU met; raylib blocked by the load block** | `gu_window` runs (391 734-byte screenshot). Raylib cannot be PSPLink-loaded: 1.1 MB minimum against 298 496 bytes. EBOOT path named for Phase 5 |

## Memo investigation targets

Each target is either demonstrated by this phase or explicitly assigned to a
phase, with the reason.

| Target | Verdict | Where |
|---|---|---|
| Telemetry | **Demonstrated** | live streams, drops, sessions, 30-min soak |
| USB transport | **Demonstrated** | 27 MiB/s read, 10.6 MiB/s write, control latency, channel comparison |
| Recorder | **Demonstrated** | trace container, retention, quarantine, streaming write |
| Memory (free RAM) | **Demonstrated** for `mem.main_free`; pools and VRAM not started | partition behaviour measured (768 KiB / 512 KiB block) |
| CPU profiler | Deferred | Phase 2 — needs sampling or instrumented SDK |
| GE analyzer | Deferred | Phase 3 — needs GU instrumentation |
| VFPU | Deferred | Phase 4 |
| Media Engine | Deferred | Phase 4 — needs ME-side cooperating code |
| Cache | Deferred | Phase 4 |
| Symbols | Deferred | Phase 2 — ELF/DWARF pipeline |
| Benchmarks | Deferred | Phase 5 — needs GE work first |
| Remote Screen | **Not supported in v1** | out of scope per ADR-0007 |
| PSPLink console | Partially available through `pspsh`; not integrated | Phase 6 UI |
| System information | Manual only (`pspver`, `power`, `meminfo`) | Phase 2/6 |
| Processes and modules | Manual (`modlist`); not integrated | Phase 2 |
| Frame debugger | Deferred | Phase 3 |

## Recorded exceptions

| Exception | Why it is acceptable here | Where it must be resolved |
|---|---|---|
| Rankings absent | No two comparable metrics exist yet; inventing them would be a false comparison | Phase 2 exit criterion |
| Fault loss of one batch | The agent writes each frame before the fault; preserving the unwritten tail would need a second process or a kernel path | Phase 4 crash-flush work |
| Physical unplug untested | Cannot yank USB from software; a reset exercises the same session-boundary logic | Phase 4 reconnection |
| Raylib adapter blocked | The library exceeds the load block by 3.7×; not a defect of ours | Phase 5, via EBOOT |
| Credits deferred | The file channel has no backpressure; recorded in [ADR-0017](../decisions/0017-flow-control-on-file-channel.md) | when a USB API exists |

## What Phase 1 produced

- A measured transport model and a live channel decision.
- A frozen protocol (v1.1) and trace format (v0) with conformance vectors.
- An agent that samples and writes on two threads, reports its losses, and scopes its output per session.
- A recorder that streams, quarantines bad files, marks sessions and prunes to a window.
- 78 test cases, 1 139 assertions; ten measurement files; six lane-locked device sessions, all released.

## Gate decision

Phase 1 is **closed**. Phase 2 starts with the profiler-block probe and the
sampling-versus-instrumentation decision, both of which the gate's deferrals
depend on.
