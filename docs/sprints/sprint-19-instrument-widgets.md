# Sprint 19 — Instrument widgets as data, rendered deterministically

> **Status:** Done · **Phase:** 6 · **Dates:** 2026-12-04
> **Previous:** [Sprint 18 — Presentation model](sprint-18-presentation-model.md) · **Next:** Sprint 20 — Reference shell

## Goal

Build the widget set the UI needs — LED meter, dot-matrix readout, oscilloscope,
memory map, timeline — as geometry and text that can be snapshotted without a
toolkit, so a later window toolkit only has to draw what is already correct.

## Readiness

- [Sprint 18](sprint-18-presentation-model.md) provides the view snapshots and
  provenance the widgets display.
- The palette and rules are documented in [`../ui.md`](../ui.md): cyan
  `#00DDFF`, phosphor `#39FF65`, amber `#FFB000`, white `#EEEEEE`, purple
  `#CF62FF`, red `#FF4949`; colour is never the only signal.
- No toolkit is needed: geometry is plain C++, output is SVG and text.

## How it will work

| Widget | Model | Rules enforced in code |
|---|---|---|
| LED meter | `segments`, `lit`, `value`, `unit`, `provenance` | `lit` is quantised to whole segments; the exact value is always printed beside the meter; a segment never implies precision the value lacks |
| Dot-matrix readout | glyph grid, fixed width | Monospace grid of 5×7 cells; `estimated`/`synthetic` markers occupy a fixed cell so layout never shifts |
| Oscilloscope | samples, pixel width | min/max decimation per pixel bucket; a gap in the input stays a gap in the path (no interpolation) |
| Memory map | ordered regions with start/size/kind | main RAM, GE eDRAM and ME eDRAM are distinct kinds; an unknown kind is drawn as `unknown`, never merged |
| Timeline | rows of spans with kinds | one x-scale for all rows; overlapping spans keep their order; correlation markers are separate shapes |
| Table | rows, columns, sort key | stable sort with a stated tie-break; provenance column always present |

Rendering:

- **SVG** with a fixed number of decimals, no timestamps, no random ids, so two
  runs produce byte-identical files.
- **Text** companion for logs and diffs.
- Palette as named constants shared with the future front ends; each colour has
  a text or shape pair in the same drawing.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S19-01 | LED and dot-matrix | host | M | S18-04 | **Done** | 0 % and 100 % map to 0 and all segments; 57 % with 10 segments lights 6 and prints 57 %; a synthetic value carries its marker without shifting layout |
| S19-02 | Oscilloscope decimation | host | M | S19-01 | **Done** | Each column preserves its bucket's min and max (a single spike survives); a column whose samples are all gaps renders as a break, while a partially gapped column keeps its min/max and is not a break |
| S19-03 | Memory map and timeline | host | M | S19-02 | **Done** | GE eDRAM, main RAM and an unknown region render as distinct kinds; timeline spans share one scale and keep input order when overlapping |
| S19-04 | Deterministic SVG and snapshots | host | S | S19-03 | **Done** | Two renders of the same input are byte-identical; a changed input changes the file; every colour has a text/shape pair in the same drawing |

## Results

Implemented 2026-12-04:

- `core/ui/widgets`: LED meter (whole segments, exact value printed), 5×7
  dot-matrix with a visible frame for unsupported characters, oscilloscope with
  per-column min/max decimation and gap breaks, memory map with kind labels and
  patterns, timeline with one scale and input-order spans.
- SVG output is deterministic: identical input gives identical bytes (tested);
  a single changed sample changes the file.
- A spike in a decimated bucket survives; a whole-gap column is a break, a
  partially gapped column is not.
- 118 doctest cases pass.

## Out of scope

- Text shaping, fonts and anti-aliasing: the toolkit owns those.
- Animation and interaction.
- Direct2D/Quartz specifics.

## Verification

- Snapshot files live under `tests/ui/widgets/`; the test compares bytes.
- A deliberate mutation (drop one sample from the input) must change the SVG.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| SVG output drifts on different platforms | False failures | Integer-and-fixed-decimal geometry only; no font metrics | Known |
| Quantised meter read as exact | Misleading | Value and unit always printed; test asserts both | Resolved |
| Decimation hides spikes | A flat line over a real spike | min/max per bucket, tested with a single-sample spike | Resolved |

## Definition of Done

- [ ] Five widget models with rules above and snapshot tests.
- [ ] Byte-identical repeat renders; mutation detected.
- [ ] CI green.

## Links

- Phase: [`phase-6.md`](phase-6.md)
- UI direction: [`../ui.md`](../ui.md)
- Previous: [`sprint-18-presentation-model.md`](sprint-18-presentation-model.md)
