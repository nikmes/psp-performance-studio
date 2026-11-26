# Phase 1 — Transport and telemetry

> **Status:** Planned · **Indicative sprints:** 3–5 · **Phase definition:** [Phases](../phases.md)

Make a real workload capture that can be trusted, recorded and replayed over the actual PSP link.

Start the native GU and raylib-psp graphics-lab adapters here in parallel; their full benchmark suite belongs to Phase 5.

## Sprint sequence

Sprint files are created just in time after the Phase 0 gate. Indicative focus:

| Sprint | Focus | Status |
|---|---|---|
| 3 | PSPLink/USBHostFS transport prototype, target agent, handshake, live telemetry and drop reporting | Planned |
| 4 | Rolling host recorder, device safety buffer and crash flush | Planned |
| 5 | Replay, one real workload captured end to end, and Phase 1 gate | Planned |

## Phase gate

A 30-minute capture with no unexplained loss; replay produces identical summaries; a forced fault preserves the final buffered seconds; link loss and reconnect do not corrupt the recording; **M1** proves one real workload captured and replayed headlessly.

## Links

- [Sprint process](README.md)
- [Phase 0](phase-0.md)
- [Flight Recorder targets](../architecture.md)
- [Target runtime](../specs/target-runtime.md)
- [Trace format](../specs/trace-format.md)
