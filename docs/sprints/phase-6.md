# Phase 6 — UI v1 (model and reference front end)

> **Status:** Done · **Indicative sprints:** 18–23 · **Phase definition:** [Phases](../phases.md)

Ship the front end as a pure consumer of the core: the presentation model and
parity first, then a Qt 6 reference shell. The Win32/Direct2D production shell
moves to Phase 7 per [ADR-0020](../decisions/0020-ui-order-model-first.md),
because no Windows environment exists here to build or verify it.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 18 | [Presentation model, provenance and CLI parity](sprint-18-presentation-model.md) | **Done** |
| 19 | [Instrument widgets as data and deterministic rendering](sprint-19-instrument-widgets.md) | **Done** |
| 20 | [Reference shell, Overview and CPU](sprint-20-reference-shell.md) | **Done** |
| 21 | [GE view, frame timeline and capture controls](sprint-21-ge-and-timeline.md) | **Done** |
| 22 | [Memory, USB, recorder and replay](sprint-22-memory-usb-recorder.md) | **Done** |
| 23 | [Benchmarks, console, accessibility and the gate](sprint-23-benchmarks-console-and-gate.md) | **Done** |

## Phase gate

Met by the model, the parity harness, deterministic widget rendering and the Qt
reference shell:

- no view computes its own measurement, proven by `tools/ui-parity`;
- CLI/UI parity holds for every view;
- keyboard operation, high-DPI (100/150/200 %) and provenance rendering are
  verified with snapshots;
- unavailable, estimated, synthetic and stale states are distinct.

Win32-specific items (DirectWrite text, UI Automation, DirectComposition) move
with the production shell to Phase 7 and are listed there.

## Gate evidence

[`../measurements/2026-12-04-phase-6-gate.md`](../measurements/2026-12-04-phase-6-gate.md) — passed with four recorded gaps (`stale` and `synthetic` not surfaced, DPI clipping manual, Win32 deferred to Phase 7).

## Links

- [Sprint process](README.md)
- [Phase 5](phase-5.md)
- [UI and experience](../ui.md)
- [UI order decision](../decisions/0020-ui-order-model-first.md)
- [Windows-first decision](../decisions/0003-windows-first-native-ui.md)
