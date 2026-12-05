# Sprint 24 — Live transport in the reference UI

> **Status:** Done · **Phase:** 7 · **Dates:** 2026-12-05
> **Previous:** [Sprint 23 — Benchmarks, console and the gate](sprint-23-benchmarks-console-and-gate.md) · **Next:** Sprint 25 — Win32 production shell

## Goal

Make the UI usable *while* a session runs: connect to the live frame channel,
record it to a trace, and render live, stale and stopped states distinctly —
closing the gap Phase 6 recorded for `stale`.

## Why this comes before the Win32 shell

The Win32 shell is blocked by the absence of a Windows environment. The live
channel already exists (`core/trace/live_import`, `capture --watch`) and is
testable here, with or without a console attached. Doing it first also gives the
Win32 shell a model that includes live state, so the shell does not have to
invent it later.

## Readiness

- `LiveImporter` watches a directory of `f-*.bin` frames, appends them to a
  trace, leaves a file still being written for the next poll, and quarantines
  files that never become valid frames.
- `capture --watch` is the CLI equivalent, verified in Phase 1 with zero drops
  over a ten-minute soak.
- The UI already consumes traces; it has no transport of its own.

## How it will work

| Concern | Decision |
|---|---|
| Transport | the existing **file channel**: the UI watches `host0:`-backed directory; it does not launch PSPLink or open USB itself |
| Core API | `transport::LiveSession`: start(watch_dir, trace_path), poll(now_ms) → {state, frames, records, quarantined}, stop() |
| States | `live` while frames arrive, `stale` when nothing arrives for a threshold (default 1 000 ms), `stopped` before/after |
| Staleness | computed from a monotonic clock passed into the session, so tests are deterministic |
| Recording | every connect writes a trace; the bar shows frames, records and quarantine count |
| Stop | flush and finish the trace, add the capture-stop marker, state becomes stopped |
| UI bar | directory field, output field, Connect/Disconnect, live indicator, counters, accessible names |
| Errors | a missing directory or unwritable trace shows the error and stays stopped; no silent live label |
| No live source | Connect without a directory says what to pass; the bar never shows "live" for a static file |
| Overview | link row shows the session state instead of "offline (file)" while connected |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S24-01 | `transport::LiveSession` | host | M | S23-04 | **Done** | start/poll/stop transitions tested with an injected clock: live at start, stale after the threshold with no frames, stopped after stop; a missing directory is an error, not a live state |
| S24-02 | Transport bar in the UI | host | M | S24-01 | **Done** | Connect starts watching and shows live; no frames for the threshold shows stale with age; Disconnect finishes the trace and shows stopped; every control has an accessible name |
| S24-03 | Recording and counters | host | S | S24-02 | **Done** | frames and records counters advance with a written frame; the trace is valid (`verify` accepts it) and carries the capture-stop marker |
| S24-04 | Overview wiring and self-test | host | S | S24-03 | **Done** | Overview link row reflects the session state; `--self-test` asserts live → stale → stopped using the session directly |

## Results

Verified 2026-12-05:

- **Core**: `transport::LiveSession` with an injected clock; tests cover live at
  start, stale after the threshold, stopped after stop, and a missing directory
  as an error (122 doctest cases total).
- **UI**: transport bar with watch-directory and trace-output fields,
  Connect/Disconnect, state label with frames/records/age/quarantine, accessible
  names; the Overview link row follows the session state.
- **Self-test** asserts live → stale → stopped through the same session object
  the window uses.
- **Device run on lane B**: the telemetry agent wrote frames, the UI headless
  mode (`--connect <session dir> --trace … --seconds 5`) consumed **17 frames /
  311 records**, zero quarantined; the trace passes `verify` and
  `replay --summary` reports **0 drops, 0 gaps**, 312 records including the stop
  marker.
- Headless mode exists so CI and a device run can exercise the transport
  without a display: `--connect <dir> --trace <out> --seconds N`.

## Out of scope

- Opening USB or running `pspsh` from the UI.
- Starting the PSP-side agent from the UI (the user or agent starts it).
- Remote Screen, plugin API, Win32 shell.

## Verification

- Unit tests for `LiveSession` with a temp directory and a fake clock.
- A live run: start telemetry on lane B writing frames, Connect the UI, watch
  frames arrive, then stop the agent and watch the bar turn `stale`.
- The produced trace passes `trace-analyzer verify` and `replay --summary`.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Polling blocks the UI thread on slow `host0:` | Stutter | Poll is a directory scan with a size check; measured cost reported | Known |
| A stale bar hides a slow source rather than a dead one | Misleading | Age shown; threshold configurable | Resolved |
| Trace grows unbounded during a long session | Disk | Retention is applied by the core on flush, as `capture --watch` does | Known |
| UI starts the transport but the user expects it to start the agent | Confusion | Bar label says "watch directory"; Connect is not "launch PSP" | Resolved |

## Links

- Phase: [`phase-7.md`](phase-7.md)
- Live channel evidence: [`../measurements/2026-11-28-live-session.md`](../measurements/2026-11-28-live-session.md)
- Previous: [`sprint-23-benchmarks-console-and-gate.md`](sprint-23-benchmarks-console-and-gate.md)
