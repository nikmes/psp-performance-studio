# Sprint 10 — Triggered GE list capture, bounded

> **Status:** Ready · **Phase:** 3 · **Dates:** after Sprint 9
> **Previous:** [Sprint 9 — Per-iteration time](sprint-09-ge-frame-time.md) · **Next:** Sprint 11 — Unified timeline and gate

## Goal

Preserve the display list that produced a slow iteration, with a hard bound on
how many are kept, and show what is inside it without guessing what an opcode
means.

## Readiness

- `gu-scene` records per-iteration time and counts (Sprint 9); a slow iteration
  is identifiable by index.
- The scene builds its list in a static 4 096-word buffer; `sceGuFinish()`
  returns the list length in words, so the captured region is known exactly.
- The list is overwritten on the next `sceGuStart`, so it must be copied before
  the next iteration begins.
- The trace container and `capture` importer exist; this sprint reads the
  device file directly and does not put list bytes into a trace.
- No `PspGeCommand` enum exists in this SDK, so opcode names are **not**
  available. They will be labelled by controlled experiment, not by guess.

## How it will work

| Concern | Decision |
|---|---|
| Capture point | after `sceGuSync`, before the next `sceGuStart`; `sceGuFinish()`'s return value is the word count to copy |
| Trigger | the iteration's `elapsed_us` at or above a threshold read from `host0:/gu-scene/capture_request` (`threshold_us=`, `max_lists=`); absent file means off |
| Bound | at most `max_lists` (default 2) and at most 4 096 words each; a third crossing is counted and dropped |
| File | `host0:/gu-scene/lists.bin`: `PSPGE1\0`, `u32 count`, then per list `u32 index`, `u32 elapsed_us`, `u32 words`, `words × u32` |
| Provenance | a `#` line in `iterations.txt` notes how many lists were captured and how many triggers were dropped |
| Opcode histogram | group command words by their top byte, print `0xNN count`; unknown bytes are printed, never mapped to a name |
| Naming by experiment | a `DRAWS=0` build of the scene is compared with the normal build; the byte whose count drops by 10 per list is the draw command, and only then is it labelled |
| Cost | copying is a bounded `memcpy` of at most 16 KB; the sprint measures the effect on p50, not just asserts it is small |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S10-01 | Triggered capture in `gu-scene` | psp | M | S9-03 | Ready | A run with `threshold_us=0 max_lists=2` produces exactly 2 lists; word counts equal `sceGuFinish()`'s returns; a dropped third trigger is counted in `iterations.txt` |
| S10-02 | Opcode histogram | host | M | S10-01 | Ready | `trace-analyzer gelists lists.bin` prints per-list totals and an opcode histogram; the sum of per-opcode counts equals the list word count minus padding; unknown bytes appear rather than being named |
| S10-03 | Label the draw opcode by experiment | psp+host | S | S10-02 | Ready | A `DRAWS=0` build's histogram differs from the normal build by exactly 10 commands of one opcode per list; that opcode is then named, and no other opcode changes count |
| S10-04 | Groom Sprint 11 | psp | S | S10-03 | Ready | `sprint-11-*.md` is Ready: CPU/GE/USB timeline, stall classification, Phase 3 gate |

## Out of scope

- Full GE command decoding (state, matrices, texture formats). The histogram
  names only what an experiment proves.
- Writing list bytes into a trace. Sizes and provenance are recorded; the binary
  stays on the device file for this sprint.
- GE busy time measured from the GE side. That needs the GE interrupt and is
  part of Sprint 11's timeline.

## Measurement plan

| Question | How |
|---|---|
| Does the trigger fire only when slow? | Two runs: `threshold_us=0` and a threshold above every measured iteration; counts compared |
| Is the capture bounded? | `max_lists=2` with three crossings; file count is 2 and the drop is reported |
| Does the copy cost anything? | p50 with capture disabled versus enabled, three runs each |
| Is the draw opcode really the draw opcode? | The `DRAWS=0` difference, 10 commands per list, and nothing else changing |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| The list buffer is reused | A captured "list" could be the next iteration's | Copy after `sceGuSync` and before `sceGuStart`; the index and length are recorded with it | Known |
| A threshold that never triggers | An empty file that looks like a bug | The always-on run (`threshold_us=0`) is part of acceptance | Known |
| Opcode inference by one experiment | A wrong label would poison the histogram | Require the difference to be exactly the expected count and isolated to one byte | Known |
| 4 096 words may be less than a real list | Truncated capture, silently | Record the requested and copied word counts; a truncated list says so | Open |
| Copying perturbs the iteration it measures | The slow iteration changes | Measure p50 with capture off and on; the captured iteration's own time is marked as containing the copy | Open |

## Definition of Done

- [ ] Captures from three runs; bounded and dropped counts reported.
- [ ] Histogram and the `DRAWS=0` comparison measured.
- [ ] Measurement file under `docs/measurements/` with provenance.
- [ ] Sprint 11 file ready.
- [ ] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-3.md`](phase-3.md)
- Previous sprint: [`sprint-09-ge-frame-time.md`](sprint-09-ge-frame-time.md)
- Decisions: [`../decisions/0002-host-side-recording.md`](../decisions/0002-host-side-recording.md)
