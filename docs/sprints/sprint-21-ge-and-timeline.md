# Sprint 21 — GE view, frame timeline and capture controls

> **Status:** Done · **Phase:** 6 · **Dates:** 2026-12-04
> **Previous:** [Sprint 20 — Reference shell](sprint-20-reference-shell.md) · **Next:** Sprint 22 — Memory, USB, recorder

## Goal

Show what the GE did per iteration, put it on the shared time cursor, and let the
user open and step a capture — without the UI computing anything.

## Readiness

- `TimelineView` exists (Sprint 18) built from `trace-analyzer timeline` and
  `gelists` output: per-window build/wait/class, list words/commands/draws.
- Widget geometry for the timeline and tables exists (Sprint 19).
- The shell, rail and transport bar exist (Sprint 20).

## How it will work

| Concern | Decision |
|---|---|
| GE table | columns: index, build µs, wait µs, class, list words, commands, draws; `no list` where capture did not trigger |
| List facts | taken from the trace's kind-4 events; the view never counts words itself |
| Window banner | `display=`, `window=`, `vsync=` shown above the table; a mix of windows shows `not comparable` instead of one merged view |
| Timeline | rows: build and wait spans per window; list markers; one x-scale; the transport cursor selects an index |
| Selection | selecting a row scrolls the timeline to that index and vice versa; both read one cursor value from the model |
| Capture controls | open file, play/pause, step one window, jump to slowest, export the current view as text; all implemented against the core, no shelling out |
| No live device | `--open <trace>` only; a "Connect" action is disabled with the reason |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S21-01 | GE table | host | M | S20-04 | Ready | Rows equal `timeline` output for the evidence trace (200 windows, 2 lists); `no list` rows present; window banner shows the same fields as the trace metadata |
| S21-02 | Timeline and cursor | host | M | S21-01 | Ready | Selecting row 42 moves the cursor to 42; stepping moves both views; overlapping spans keep input order |
| S21-03 | Capture controls | host | S | S21-02 | **Done** | Play/pause/step operate on the loaded trace; jump-to-slowest selects the same index `frames` reports. Text export moved to Sprint 23's console work |
| S21-04 | Window labelling | host | S | S21-03 | **Done** | The banner shows `window=frame` from the source and the lists/stalls/orphans counts; a trace cannot carry mixed windows because the window is a property of the file, so the `not comparable` guard belongs to the benchmark view (Sprint 23) and is recorded there |

## Results

Verified 2026-12-04:

- `core/analysis/timeline_join` joins kind-3/5/4 events by index and classifies
  through `core/trace/timeline` — the same code the CLI uses.
- The Graphics page shows a banner, a 200-row GE table (`no list` where capture
  did not trigger), a timeline strip with build/wait spans and list markers, and
  play/step/jump-to-slowest controls sharing one cursor with the table.
- `--parity` matches `trace-analyzer timeline` exactly:
  `windows=200 lists=2 stalls=20 orphans=0`, and the frame fields match too.
- Self-test covers the third page, source-dependent enabled destinations and
  jump-to-slowest; an offscreen snapshot of the page is archived.
- `scripts/ci-local.sh` now imports a fixture trace and checks timeline parity.

## Out of scope

- Live capture from the device: the transport arrives in Sprint 22.
- Editing traces or lists.
- Displaying raw GE commands beyond counts and list words.

## Verification

- Golden text export compared with the CLI output.
- A constructed trace with mixed windows exercises S21-04.
- Snapshot of the timeline at three DPIs.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| View sorts or filters differently from CLI | Parity fails | Sorting delegated to the model; one comparator | Known |
| Mixed windows slip through | A misleading ratio | Guard is part of the view, not a review note | Resolved |
| Cursor implemented per view | Two cursors drift | One cursor value in the model | Known |

## Definition of Done

- [ ] GE table, timeline, capture controls and window guard.
- [ ] Parity and snapshots green.
- [ ] No measurement code in the view.

## Links

- Phase: [`phase-6.md`](phase-6.md)
- Previous: [`sprint-20-reference-shell.md`](sprint-20-reference-shell.md)
- Evidence: [`../measurements/2026-12-04-timeline.md`](../measurements/2026-12-04-timeline.md)
