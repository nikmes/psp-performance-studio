# Phase 3 — GE analyzer and frame timeline

> **Status:** Planned · **Indicative sprints:** 9–11 · **Phase definition:** [Phases](../phases.md)

Connect graphics behaviour to the frame.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 9 | [GE counters, per-iteration time and draw calls](sprint-09-ge-frame-time.md) | **Done** |
| 10 | [Triggered GE list capture, bounded](sprint-10-ge-list-capture.md) | **Done** |
| 11 | [Timeline, stall classification and the gate](sprint-11-timeline-and-gate.md) | **Done** |

## Phase gate

A capture of N frames completes within the measured bandwidth budget, CPU/GE/USB correlation meets the alignment target, and a synthetic stall with a known cause is classified correctly.

## Gate evidence

[`../measurements/2026-12-04-phase-3-gate.md`](../measurements/2026-12-04-phase-3-gate.md) — passed with one recorded limitation: USB is a budget, not a timeline.

## Links

- [Sprint process](README.md)
- [Phase 2](phase-2.md)
- [Architecture](../architecture.md)
- [USB QoS](../decisions/0005-usb-link-qos.md)
- [Measurement methods](../specs/measurement-methods.md)
