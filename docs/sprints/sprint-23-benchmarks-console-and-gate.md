# Sprint 23 — Benchmarks, console, modules, accessibility and the Phase 6 gate

> **Status:** Done · **Phase:** 6 · **Dates:** 2026-12-04
> **Previous:** [Sprint 22 — Memory, USB, recorder](sprint-22-memory-usb-recorder.md) · **Next:** Phase 7 — platforms and the Win32 shell

## Goal

Finish the navigation with the benchmark comparison, console, modules and system
information, pass the accessibility and provenance audit, and close Phase 6 with
the parity gate — or record precisely what is not met.

## Readiness

- Baselines, comparison and the 10 % regression rule exist as files and scripts
  (Sprint 16); results carry model, CFW, window and commit.
- `BenchView` (Sprint 18) formats results; the shell and other views exist.
- A module table exists only in a `PSPSAMP1` file (the samples format carries
  name/base/size per module); a timeline trace carries no module entries.
- A system block exists only in a result file's environment fields.
- Qt 6.4.2 is installed; `QKeyEvent` can be delivered programmatically without
  the QtTest module.

## How it will work

| Concern | Decision |
|---|---|
| Benchmarks view | core `analysis::bench_results` parses result and baseline files, takes medians and computes the verdict; the view displays rows: bench, adapter, preswap p50, frame p50, window, verdict, delta |
| No winner | rows are grouped by benchmark, never ordered as "better library" |
| Mixed windows | a benchmark whose rows disagree on `window=` prints `not comparable` and suppresses the delta |
| Two implementations, one test | `bench-compare.sh`/`bench-regress.sh` stay the reference; a parity test compares the view's printed rows with their output, so drift fails |
| Console | `--log <file>`: read-only pane, search field, reload button; no command execution and no follow-tail pretence for a static file |
| Modules | `--modules <samples.bin>`: rows from `core/trace/samples` (name, base, size); a timeline trace cannot supply them, and the empty state says which file to pass |
| System | `--system <result.txt>`: environment keys (model, cfw, toolchain, library, commit, date); missing keys print `unknown`, never blank |
| Accessibility | `setAccessibleName` on the rail, tables, buttons, slider and search; `--self-test` sends a `QKeyEvent` Down/Return sequence and asserts the rail selection moved |
| DPI | snapshots at 1.0/1.5/2.0, archived; clipping reviewed manually and recorded in the gate, because pixel-level text clipping has no reliable automated test here |
| Provenance audit | every state must be renderable with text and shape; the audit matrix records which views show which states, and no view may print a number for `unavailable` |
| Gate evidence | one document listing each view, its CLI counterpart, the parity result, the snapshot and what stays unverified |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S23-01 | Benchmarks view | host | M | S22-04 | Ready | Eight baselined rows with medians matching `bench-compare`; every verdict equals `bench-regress` (pass/warn/fail and the delta); a constructed mixed-window group prints `not comparable` |
| S23-02 | Console, modules, system | host | M | S23-01 | Ready | Console loads `--log`, searches and reloads; module rows equal the `PSPSAMP1` table (name/base/size); system block equals the result file's environment keys, with `unknown` for gaps |
| S23-03 | Accessibility and DPI | host | M | S23-02 | Ready | A `QKeyEvent` sequence moves the rail and returns; accessible names non-empty for every enabled control; snapshots at 1.0/1.5/2.0 archived, clipping reviewed and recorded |
| S23-04 | Provenance audit and Phase 6 gate | all | M | S23-03 | Ready | Audit matrix names which views render each state and proves no numeric cell carries `unavailable`; parity holds for frames, counts, memory, timeline and benchmarks; gate lists counterparts, evidence and unverified items |

## Results

Verified 2026-12-04 — [`../measurements/2026-12-04-phase-6-gate.md`](../measurements/2026-12-04-phase-6-gate.md):

- **Benchmarks page**: core comparison, rows with window and verdict, "no
  winner" note, mixed-window count; verdicts and deltas identical to
  `bench-regress` on fixtures and to `trace-analyzer bench` on the Phase 5
  results.
- **Console, modules, system**: read-only log with search and reload (3 lines on
  the fixture), module table (2 rows from `PSPSAMP1`), environment block with
  `unknown` for missing keys.
- **Accessibility**: a real `QKeyEvent` moves the rail; accessible names on rail,
  tables, search, buttons, slider.
- **DPI**: snapshots at 1.0/1.5/2.0 archived; clipping reviewed manually.
- **Provenance**: four of six states rendered; `stale` and `synthetic` absent
  with reasons recorded in the gate.
- `ci-local.sh` runs the full fixture set through parity and self-test.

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
| Regression verdicts drift from the script | Two truths | Core computes the verdict, scripts stay the reference, and a parity test fails on any difference | Resolved |
| Module rows have no source in a timeline trace | A modules view with nothing to show | `--modules` takes a `PSPSAMP1` file; empty state names the required input | Resolved |
| Text clipping cannot be asserted automatically | A DPI claim without proof | Snapshots archived at three scales; clipping reviewed and recorded as manual | Known |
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
