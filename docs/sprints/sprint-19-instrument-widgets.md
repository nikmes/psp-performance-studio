# Sprint 19 — Instrument widgets as data, rendered deterministically

> **Status:** Ready · **Phase:** 6 · **Dates:** after Sprint 18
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
| S19-01 | LED and dot-matrix | host | M | S18-04 | Ready | 0 % and 100 % map to 0 and all segments; 57 % with 10 segments lights 6 and prints 57 %; a synthetic value carries its marker without shifting layout |
| S19-02 | Oscilloscope decimation | host | M | S19-01 | Ready | 10 000 samples into 200 buckets preserve each bucket's min and max; a gap of 5 buckets renders as a break of 5 buckets, not a line |
| S19-03 | Memory map and timeline | host | M | S19-02 | Ready | GE eDRAM, main RAM and an unknown region render as distinct kinds; timeline spans share one scale and keep input order when overlapping |
| S19-04 | Deterministic SVG and snapshots | host | S | S19-03 | Ready | Two renders of the same input are byte-identical; a changed input changes the file; every colour has a text/shape pair in the same drawing |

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
