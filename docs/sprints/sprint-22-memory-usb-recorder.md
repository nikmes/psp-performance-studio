# Sprint 22 — Memory, USB, recorder and replay

> **Status:** Done · **Phase:** 6 · **Dates:** 2026-12-04
> **Previous:** [Sprint 21 — GE view and timeline](sprint-21-ge-and-timeline.md) · **Next:** Sprint 23 — Benchmarks, console and gate

## Goal

Show the remaining Phase 4–5 evidence in the UI: memory and allocations, the
measured USB budget, and replay of a recorded trace — with every unavailable
metric explained rather than drawn as zero.

## Readiness

- `MemoryView` from `trace-analyzer memory` output: heap context, ladder, GE
  eDRAM, Media Engine `not exposed`, allocation counters and buckets.
- USB figures exist as dated measurements (27.0 / 10.6 MiB/s, 2026-11-28) and
  as the trace-budget calculation from Sprint 11.
- The recorder/replay data lives in the trace: chunks, duration, drops,
  session markers.

## How it will work

| Concern | Decision |
|---|---|
| Memory | heap free/largest before and after, ladder as an ok/fail strip, GE eDRAM size/base, ME as **`unavailable`** with its reason |
| Fragmentation | ratio printed only beside `largest` and `total`; no ratio-only widget |
| Allocations | counts, requested/live/peak bytes, table of buckets; `scope=` shown so pattern-scope is never read as process-wide |
| USB | the last measured rates with their date and source; a transfer-budget row for the loaded trace; `stale` when the measurement is older than its configured age |
| Recorder | state from trace markers: sessions, drops, gaps, quarantine count; a recording state machine rendered from data, not from a timer |
| Replay | play/pause/step over the loaded trace; the shared cursor moves all views; "return to live" is disabled with the reason "no live transport in this phase" |
| Live recording controls | disabled with a reason until the transport exists; never a fake button |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S22-01 | Memory and allocations view | host | M | S21-04 | Ready | Values equal `memory` output for the evidence report; ME row says unavailable with its text; ratio shows both inputs; bucket table matches the file |
| S22-02 | USB and budget view | host | S | S22-01 | Ready | Rates show value, unit, date and source; the loaded trace's budget shows the calculation and the 5 % verdict; an old measurement is marked stale |
| S22-03 | Recorder state and replay transport | host | M | S22-02 | Ready | Session count, drops and quarantine equal the trace summary; play/pause/step move the shared cursor; return-to-live disabled with a reason |
| S22-04 | Unavailable and stale rendering audit | host | S | S22-03 | Ready | Every row without data renders `unavailable` + reason, never 0; stale rows show age; both survive a snapshot test |

## Results

Verified 2026-12-04:

- **Memory page**: free 786 432 → 786 432, largest 524 288, ladder strip,
  fragmentation `largest(524288)/max(524288)=1.000`, GE eDRAM 2 097 152 B,
  Media Engine row `not exposed` with its reason; allocation counters
  (1 000 / 500 calls, 32 000 live, 64 000 peak) when a file is supplied.
  Matches `trace-analyzer memory` field for field.
- **USB page**: 27.0 MiB/s read, dated 2026-11-28; the loaded trace's budget is
  19 118 B → 0.675 ms = 4.04 % of a frame, **within the 5 % target**, labelled
  derived.
- **Recorder page**: sessions 0, records 402, drops 0, gaps 0, duration and
  file size from the trace summary; replay slider with step; live recording
  disabled with "no live transport in this phase".
- Self-test passes with all sources; snapshots of the three pages are distinct
  (79 / 51 / 57 KB), and `ci-local` checks memory parity plus the six-page
  structure.

## Out of scope

- Live device connection and real recording controls (Phase 7 with the shell).
- Editing allocations or replaying with memory snapshots.
- Media Engine measurements: they do not exist; the UI says so.

## Verification

- Parity against `memory`, `summary` and `replay --summary` outputs.
- A trace with a session gap renders as a gap, not a continuous line.
- Snapshots for the unavailable/stale states.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Unavailable drawn as zero | A false "0 %" claim | Audit task with snapshot; model returns no numeric value | Resolved |
| Stale USB numbers shown as live | Misleading | Date field and staleness threshold | Known |
| Replay transport with no live source | Confusing controls | Disabled with explicit reason | Known |

## Definition of Done

- [ ] Memory, USB, recorder and replay views.
- [ ] Unavailable/stale audit with snapshots.
- [ ] Parity green.

## Links

- Phase: [`phase-6.md`](phase-6.md)
- Evidence: [`../measurements/2026-12-04-memory.md`](../measurements/2026-12-04-memory.md)
- Previous: [`sprint-21-ge-and-timeline.md`](sprint-21-ge-and-timeline.md)
