# Sprint 23 — Benchmarks, console, modules, accessibility and the Phase 6 gate

> **Status:** Blocked — after Sprint 22 · **Phase:** 6 · **Dates:** after Sprint 22
> **Previous:** [Sprint 22 — Memory, USB, recorder](sprint-22-memory-usb-recorder.md) · **Next:** Phase 7 — platforms and the Win32 shell

## Goal

Finish the navigation with the benchmark comparison, console, modules and system
information, pass the accessibility and provenance audit, and close Phase 6 with
the parity gate — or record precisely what is not met.

## Readiness

- Baselines, comparison and the 10 % regression rule exist as files and scripts
  (Sprint 16); results carry model, CFW, window and commit.
- `BenchView` (Sprint 18) formats them; the shell and other views exist.
- Module tables come from the `PSPSAMP1` module entries; system info from the
  environment block of results.

## How it will work

| Concern | Decision |
|---|---|
| Benchmarks view | table per bench and adapter: p50/frame, window, counts; regression status against the committed baseline (pass/warn/fail) with the delta printed; a mixed-window group prints `not comparable` |
| No winner | the view never orders adapters as better; it shows numbers, windows and deltas |
| Console | read-only log pane over a text file or trace markers; follow-tail toggle; search; no command execution (no transport in this phase) |
| Modules and system | module rows from the trace's module table; system block from the result's environment fields; unknown fields show as unknown |
| Accessibility | every control has an accessible name; focus order rail → view → transport; shortcuts documented in the UI; keyboard-only pass recorded |
| DPI | snapshots at 1.0/1.5/2.0 must show no clipped text, no overlapping labels |
| Provenance audit | for every view, all six states (`measured`, `derived`, `documented`, `synthetic`, `unavailable`, `stale`) rendered with text **and** shape/colour; screenshots recorded |
| Gate evidence | one document listing each view, its CLI counterpart, the parity result and its snapshot |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S23-01 | Benchmarks view | host | M | S22-04 | Blocked | Table matches `bench-compare` medians for the eight baselined rows; regression column matches `bench-regress` verdicts; mixed windows print `not comparable` |
| S23-02 | Console, modules, system | host | M | S23-01 | Blocked | Console follows a file and searches; module rows match the trace's module table; system block matches the result's environment block |
| S23-03 | Accessibility and DPI | host | M | S23-02 | Blocked | Keyboard-only traversal reaches every primary action; accessible names exist for all controls; 1.0/1.5/2.0 snapshots have no clipping |
| S23-04 | Provenance audit and Phase 6 gate | all | M | S23-03 | Blocked | All six states rendered distinctly in every view with snapshots; parity 100 % for every view; gate document lists each view, its counterpart and its evidence |

## Out of scope

- Win32/Direct2D shell and Windows UI Automation: Phase 7 per
  [ADR-0020](../decisions/0020-ui-order-model-first.md).
- Live transport, Remote Screen, plugin surface.
- Editing baselines from the UI.

## Verification

- `bench-compare`/`bench-regress` outputs versus the view's text export.
- Keyboard script and snapshot set per DPI.
- Provenance matrix: six states × every view, snapshots archived.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Accessibility retrofitted late | Costly and incomplete | S23-03 owns it explicitly; names checked per control | Known |
| Regression verdicts drift from the script | Two truths | The view consumes the script's verdict; parity test | Resolved |
| Gate attempted without Qt | Unverifiable claims | UI sprints stay Blocked until the toolkit exists; gate lists what is unverified | Known |

## Definition of Done

- [ ] Benchmarks, console, modules, system views.
- [ ] Accessibility and DPI checks recorded.
- [ ] Provenance matrix and parity results in the gate document.
- [ ] Gate states plainly what remains for Phase 7 (Win32 shell).

## Links

- Phase: [`phase-6.md`](phase-6.md)
- Decision: [`../decisions/0020-ui-order-model-first.md`](../decisions/0020-ui-order-model-first.md)
- Evidence: [`../measurements/2026-12-04-phase-5-gate.md`](../measurements/2026-12-04-phase-5-gate.md)
- Previous: [`sprint-22-memory-usb-recorder.md`](sprint-22-memory-usb-recorder.md)
