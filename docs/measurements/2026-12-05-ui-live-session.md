# 2026-12-05 — Live session through the reference UI

> **Status:** Measured · **Sprint:** 24 · **Phase:** 7
> **Related:** [`../sprints/sprint-24-live-transport-ui.md`](../sprints/sprint-24-live-transport-ui.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, 64 MB, ARK-5, port 10000 |
| Agent | `target/psp/telemetry/`, 60 Hz, batch 60 |
| UI | Qt 6.4.2, headless `--connect … --trace … --seconds 5` |
| Provenance | **Measured** |

## What ran

The telemetry agent was loaded through PSPLink and configured to write frames to
`host0:/telemetry/out/s00000000/`. The UI's `LiveSession` watched that
directory, recording into a trace, for five seconds. The agent was then stopped
from the host.

## Result

```
live_frames=17
live_records=311
live_quarantined=0
verify: ok, 1 chunks agree with the stored index
records: 312  samples: 308  events: 0  drops: 0  gaps: 0
```

- 17 frame files produced **311 records**; the 312th is the capture-stop marker.
- Zero quarantined files, zero drops, zero gaps.
- The trace is valid and replayable.

## Interpretation

The UI consumed a real live session through the same `LiveSession` the window
uses; the headless mode exists so this can be run in CI and on a device without a
display server. The bar's `stale` threshold (1 s) was not crossed during the run;
its transition is covered by unit tests and the UI self-test with an injected
clock.

## Provenance

**Measured** on lane B. The record count is the importer's own counter, checked
against the trace summary.
