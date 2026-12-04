# Sprint 20 — Reference shell, Overview and CPU

> **Status:** Done · **Phase:** 6 · **Dates:** 2026-12-04
> **Previous:** [Sprint 19 — Instrument widgets](sprint-19-instrument-widgets.md) · **Next:** Sprint 21 — GE view and timeline

## Goal

Stand up the reference front end: one window, the navigation rail, the status and
transport bars, and the first two views — all reading the Sprint 18 model, with
no measurement code in the UI.

## Toolkit

Qt 6.4.2 was installed during this sprint (`qt6-base-dev`,
`qt6-base-dev-tools`), with the offscreen platform plugin. The blocker recorded
in the sprint's first draft is closed.

## Readiness

- The model exposes `FramesView`, `CountsView`, `MemoryView`, `TimelineView`,
  `BenchView` with provenance (Sprint 18).
- Widget geometry and snapshots exist without a toolkit (Sprint 19), so the
  window only draws them.
- `QT_QPA_PLATFORM=offscreen` allows the app to run and snapshot with no display
  server; `weston` is available for a human look.

## How it will work

| Concern | Decision |
|---|---|
| Location | `platform/linux/` (Qt 6), links `pspstudio::core`; no toolkit type crosses into `core/` |
| Window | navigation rail, status bar, transport bar, active view — the layout in [`../ui.md`](../ui.md) §3 |
| Destinations | all eight v1 destinations plus disabled entries with a reason string; an unavailable destination is never hidden |
| Status bar | link state, device identity, clock, recording state; values from the model, never formatted in the widget |
| Overview | connection and recording state, free memory, latest capture summary, headline metrics with provenance |
| CPU | hotpaths table: calls, cost per call, share, provenance; empty state when no counts file is loaded |
| Data source | files only: a trace or result chosen at startup (`--open`); no device access in this sprint |
| Offscreen run | `QT_QPA_PLATFORM=offscreen ./psp-studio-ui --open <file> --snapshot out.png` |
| DPI | `QT_SCALE_FACTOR=1.0/1.5/2.0`; a snapshot at each, compared against a golden set |
| Keyboard | tab order through rail → view → transport; arrow keys switch destinations; every action reachable without a mouse |
| Parity | a `--parity` mode prints the displayed numbers; compared with `tools/ui-parity` |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S20-01 | Shell, rail, bars | host | M | S19-04 | Blocked | App starts offscreen; rail shows eight enabled and each disabled destination with its reason; status bar shows link/device/clock/recording from the model |
| S20-02 | Overview view | host | M | S20-01 | Blocked | Values equal the model for the chosen file; provenance text is visible for each metric; a missing source shows an explanation, not zero |
| S20-03 | CPU hotpaths view | host | M | S20-02 | Blocked | Table matches `trace-analyzer counts` row for row; sorting is stable; empty state says what is missing |
| S20-04 | Keyboard, DPI and snapshots | host | M | S20-03 | Blocked | Keyboard-only traversal reaches every primary action; snapshots at 1.0/1.5/2.0 render without clipping; `--parity` matches the CLI |

## Results

Verified 2026-12-04 — [`../measurements/2026-12-04-ui-smoke.md`](../measurements/2026-12-04-ui-smoke.md):

- The app builds against Qt 6.4.2 and runs offscreen; `--parity` matches
  `trace-analyzer frames` on every field (p50 16 682 µs, p99 16 688, slowest
  index 53), which is the parity contract.
- Self-test: 12 rail destinations, only Overview and CPU enabled, the ten
  others disabled with their reason; page switching works.
- Snapshots at 1.0/1.5/2.0 scale factors render without clipping
  (71/129/183 KB) and the CPU page displays the counts table.
- `scripts/ci-local.sh` runs the UI parity, self-test and a snapshot smoke.

## Out of scope

- Live device connection, recording controls and the other views (Sprints 21–23).
- Win32/Direct2D (Phase 7 per ADR-0020).
- Styling beyond the documented palette and layout.

## Verification

- `QT_QPA_PLATFORM=offscreen` snapshot run in CI; golden PNGs under
  `tests/ui/shell/` compared pixel-exact on the same machine image.
- `--parity` output diffed against `tools/ui-parity`.
- QTest key events drive the keyboard test.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Qt absent | The sprint cannot start | Recorded as blocked; install is the first step | Known |
| Snapshot drift across Qt versions | False failures | Pin the Qt version in the CI image; state it in the test | Open |
| View starts formatting numbers | Two conventions | Widgets receive strings and provenance only; parity test | Known |
| Offscreen platform lacks text metrics | Layout differs from real window | Use the same fonts in CI image; goldens regenerated only with a recorded reason | Open |

## Definition of Done

- [ ] Offscreen app with rail, bars, Overview and CPU.
- [ ] Keyboard, DPI and parity checks green.
- [ ] `scripts/ci-local.sh` unchanged for non-UI work; UI job documented as requiring Qt.

## Links

- Phase: [`phase-6.md`](phase-6.md)
- Decision: [`../decisions/0020-ui-order-model-first.md`](../decisions/0020-ui-order-model-first.md)
- Previous: [`sprint-19-instrument-widgets.md`](sprint-19-instrument-widgets.md)
