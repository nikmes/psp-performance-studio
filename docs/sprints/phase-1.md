# Phase 1 — Transport and telemetry

> **Status:** Done · **Indicative sprints:** 3–5 · **Gate:** [passed 2026-11-29](phase-1-gate.md) · **Phase definition:** [Phases](../phases.md)

Make a real workload capture that can be trusted, recorded and replayed over the actual PSP link.

Start the native GU and raylib-psp graphics-lab adapters here in parallel; their full benchmark suite belongs to Phase 5.

## Sprint sequence

Sprint files are created just in time after the Phase 0 gate. Indicative focus:

| Sprint | Focus | Status |
|---|---|---|
| 3 | [Live channel and session handshake](sprint-03-live-channel.md) | **Done** |
| 4 | [Rolling recorder and crash safety](sprint-04-rolling-recorder.md) | **In progress** |
| 5 | [Replay, a real workload, Phase 1 gate](sprint-05-replay-and-gate.md) | **Done** |

## Phase gate

A 30-minute capture with no unexplained loss; replay produces identical summaries; a forced fault preserves the final buffered seconds; link loss and reconnect do not corrupt the recording; **M1** proves one real workload captured and replayed headlessly.

## Links

- [Sprint process](README.md)
- [Phase 0](phase-0.md)
- [Flight Recorder targets](../architecture.md)
- [Target runtime](../specs/target-runtime.md)
- [Trace format](../specs/trace-format.md)
