# Sprint 36 — Vita recorder, replay and target-aware analysis

> **Status:** Ready · **Phase:** 9 · **Dates:** after Sprint 35
> **Previous:** [Sprint 35 — telemetry live session](sprint-35-vita-telemetry.md) · **Next:** Sprint 37 — benchmark feasibility and Phase 9 gate

## Goal

Make a Vita session survive the device: record it into the same trace container,
replay it, and analyse it through the same views — with target-scoped metrics
and no cross-target arithmetic.

## Readiness

- Sprint 35 delivers live Vita frames through the shared `LiveSession`.
- The trace container, replay and analysis paths already handle PSP traces and
  carry device metadata from Sprint 34.
- Phase 6 views and the CLI already render provenance and unavailable states.

## How it will work

| Concern | Decision |
|---|---|
| Recording | host-side recorder writes the shared trace format; the agent does not own history |
| Crash | a partial trace stays valid; a stop/crash marker records why it ended; no silent truncation |
| Replay | `replay` and `trace-analyzer` read Vita traces without special-casing the file name |
| Metrics | only the Vita metric registry entries the agent measured; everything else is `unavailable` with a reason |
| Provenance | measured/derived/unavailable are rendered as on the PSP; no synthetic fill |
| Target scoping | frames, counts and memory carry `(device_type, metric_id)`; the UI labels the target |
| Comparison | PSP/Vita side-by-side is refused; same-target comparisons work |
| Soak | 10 minutes at the configured rate with replay verification and drop/gap accounting |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S36-01 | Recorder and crash marker | host | M | S35-03 | Ready | a Vita session records to a trace that `verify` accepts; killing the agent mid-run leaves a valid trace with a stop/crash marker and a count of the frames received |
| S36-02 | Target-aware analysis | host | M | S36-01 | Ready | frames and the measured Vita counters render from a Vita trace; unmeasured metrics show `unavailable` with a reason, never zero; units and provenance come from the registry |
| S36-03 | UI target labels and comparison guard | host | S | S36-02 | Ready | the device name appears in the status bar and on the pages; a mixed-target comparison is refused with a visible verdict; the self-test covers a Vita fixture |
| S36-04 | Ten-minute soak and replay | vita | S | S36-01 | Ready | a 10-minute session records with 0 drops and 0 gaps; replay reproduces the summary; memory and trace size are recorded |

## Out of scope

- Benchmark adapters and cross-target performance claims; Sprint 37.
- Kernel-level metrics the privilege model excludes.
- New UI pages; existing views become target-aware instead.
- Long-term storage or compression changes.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Agent crash leaves a trace that looks complete | False evidence | Stop/crash marker plus a received-frame count; `verify` checks the marker | Planned |
| Vita metric IDs collide with PSP semantics | Wrong units or a false comparison | Registry is target-scoped; a test with the same numeric ID on both targets | Planned |
| UI shows a PSP label for a Vita trace | Misleading evidence | Target comes from the trace, never from a page default; self-test fixture | Planned |
| Wi-Fi soak drops frames | Inconclusive soak | Interleaved control run; drops counted, not smoothed; repeat if the link is unstable | Accepted |

## Verification

- Host: doctest for replay of a Vita fixture and for the comparison guard;
  CTest.
- Device: 10-minute soak; `verify`; replay summary equals the live counters.
- UI: self-test with a Vita fixture; target label asserted.
- Docs: `mkdocs build --strict`.

## Evidence and artifacts

- Vita trace, `verify` output and replay summary.
- Crash-marker test transcript.
- Soak numbers: frames, drops, gaps, trace size, memory.

## Definition of Done

- [ ] Vita sessions record, verify and replay through the shared container.
- [ ] Unmeasured metrics render `unavailable`, not zero.
- [ ] Target labels and the comparison guard are tested.
- [ ] 10-minute soak recorded with numbers.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
