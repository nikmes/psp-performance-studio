# ADR-0004: Provenance is part of every metric sample

> **Status:** Accepted · **Date:** 2026-11-24 · **Supersedes:** none

## Context

The memo states two rules: only display utilization percentages where a validated measurement exists or an estimate is clearly identified, and never present synthetic data as measured hardware results.

A note in the UI is not enough. Without provenance in the data model, every new view, export and screenshot can silently promote an estimate to a measurement. The problem gets worse with replay, simulation and long recordings, where the origin of a sample is no longer obvious.

The hardware also limits what can be measured: a profiler block at `0xBC400000` is reported but unverified, and cache metrics may be unavailable. Honest gaps are part of the product.

## Decision

Every metric sample carries:

- **provenance**: `Measured`, `Derived`, `Estimated`, `Synthetic` or `Unavailable`;
- **nominal rate** and **actual rate**;
- **drop count** since the previous sample;
- **staleness** state;
- the **method identifier** used to obtain it.

The quality gate is the only component allowed to assign or change provenance. Views, exporters and benchmark reports must display it. A bare number without provenance is a defect.

Synthetic data is marked at the source and remains marked through recording, replay and export.

## Consequences

Easier:

- users can distinguish measurement from inference;
- exports and screenshots remain honest;
- unsupported hardware produces an explicit gap rather than a fake gauge;
- tests can assert provenance, not just values.

Harder:

- every producer must declare its method;
- the schema and UI carry extra fields;
- some views will show "unavailable" for longer than a mock-up would;
- legacy or third-party data without provenance must be rejected or labelled.

Enforcement:

- The protocol schema requires provenance on stream registration and permits per-sample overrides.
- The trace format stores it losslessly.
- UI tests fail if a measured-style readout renders an estimated or synthetic sample without a marker.
- Benchmark reports include provenance coverage as a check.

## Alternatives considered

- **UI-only labelling.** Cheap, but guarantees leaks through exports, plugins and future views.
- **Assume measured unless stated otherwise.** Optimistic and misleading; rejected.
- **Derive provenance from the metric name.** Fragile and wrong when methods change.

## Links

- [`../specs/measurement-methods.md`](../specs/measurement-methods.md)
- [`../specs/protocol.md`](../specs/protocol.md)
- [`../specs/trace-format.md`](../specs/trace-format.md)
- [`../vision.md`](../vision.md)
