# Sprint 18 — Presentation model, provenance and CLI parity

> **Status:** Done · **Phase:** 6 · **Dates:** 2026-12-04
> **Previous:** [Sprint 17 — vsync-free window](sprint-17-vsync-free-window.md) · **Next:** Sprint 19 — instrument widgets

## Goal

Give every future view one place to ask "what should be shown, and how certain is
it" — and prove with a harness that the answer equals what the CLI reports for
the same file.

## Readiness

- The CLI already produces every number a view needs: `frames` (p50/p99/draws),
  `counts` (ranked functions), `memory` (heap, eDRAM, allocations),
  `timeline` (windows, classes, lists), `gelists` (opcodes), `hotpaths`.
- Provenance is already a first-class field on records and results
  (`measured`, `derived`, `documented`, `synthetic`, `unavailable`).
- [ADR-0020](../decisions/0020-ui-order-model-first.md) puts the model in the
  core and the Win32 shell in Phase 7; no toolkit is needed for this sprint.

## How it will work

| Concern | Decision |
|---|---|
| Location | `core/ui/`, namespace `pspstudio::ui`, no toolkit includes, no I/O |
| Snapshot types | one per source: `FramesView`, `CountsView`, `MemoryView`, `TimelineView`, `BenchView`; each holds formatted values and a `Provenance` per row |
| Provenance enum | `measured`, `derived`, `documented`, `synthetic`, `unavailable`, `stale`; every value carries one, and text is available for each |
| Staleness | a view holds `captured_at` and `stale_after`; `is_stale(now)` is computed, never baked into a formatted string |
| Formatting | numeric formatting lives in the model (fixed decimals, units, spans), so two front ends cannot disagree |
| Missing data | a missing source returns a view with `unavailable` and a reason string, never zeros |
| Parity harness | `tools/ui-parity`: runs the existing CLI command for a file, parses its output, builds the model from the same file, and compares field by field |
| Tolerance | integers must match exactly; floats to their printed precision; a mismatch prints both values and the field |
| Exit | 0 when every field matches, 1 on any mismatch, 2 on unreadable input |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S18-01 | Snapshot types and provenance | host | M | S17-04 | **Done** | Five view types compile without toolkit headers; every row exposes a provenance and a reason when unavailable; a unit test covers all six states |
| S18-02 | Formatting shared with the CLI | host | M | S18-01 | **Done** | Plain numeric text matches the CLI token exactly; unit-bearing formats (`us`, `KiB`, ratio) are model-only and unit-tested, because the CLI prints bare numbers |
| S18-03 | Parity harness | host | M | S18-02 | **Done** | `tools/ui-parity` compares model against CLI for the four stored evidence files and exits 0; an injected 1 µs difference fails with both values printed |
| S18-04 | Staleness rules | host | S | S18-03 | **Done** | A view older than its rate reports `stale` with the age; a fresh view does not; boundary tested at exactly the threshold |

## Results

Implemented 2026-12-04:

- `core/ui/presentation`: five view types, six provenance states, formatting
  (`us`, bytes, ratio, plain number), `Freshness` with a threshold test.
- `tools/ui-parity`: runs the CLI, parses its numbers, builds the model with
  them and compares. **`--inject p50_us=1` fails with both values printed**,
  which is the proof that the comparator can fail.
- Parity verified on committed fixtures (`tests/fixtures/ui/`, labelled
  synthetic) in `scripts/ci-local.sh`, so every change checks it without a
  device, and on the Phase 5 evidence files.
- 112 doctest cases pass; staleness boundary tested at exactly the threshold.

## Out of scope

- Any window, widget drawing, colour or toolkit type.
- Live transport: the model is fed from files in this sprint.
- Statistics: the model formats numbers the core already computed.

## Verification

- `scripts/ci-local.sh` runs the new unit tests and `tools/ui-parity` against
  stored evidence, so parity is checked on every change without a device.
- Files used: the Phase 3 `iterations.txt` + lists evidence, a counts file, a
  memory report and a trace with frames, all already on disk.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Model starts computing (p50, sums) | The UI becomes a second source of truth | Model receives already-computed values; parity harness catches any divergence | Known |
| Formatting drift between CLI and UI | Two decimal conventions | One formatter, used by both; parity test | Resolved |
| Staleness semantics guessed | A stale view shown as live | Threshold per source, explicit test, age printed | Open |

## Definition of Done

- [ ] Five view types, six provenance states, formatter, staleness rules.
- [ ] `tools/ui-parity` passes on four evidence files; fails on an injected diff.
- [ ] `scripts/ci-local.sh` green.

## Links

- Phase: [`phase-6.md`](phase-6.md)
- Decision: [`../decisions/0020-ui-order-model-first.md`](../decisions/0020-ui-order-model-first.md)
- UI direction: [`../ui.md`](../ui.md)
