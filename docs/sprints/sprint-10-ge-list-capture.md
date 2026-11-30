# Sprint 10 — Triggered GE list capture, bounded

> **Status:** Done · **Phase:** 3 · **Dates:** 2026-11-30
> **Previous:** [Sprint 9 — Per-iteration time](sprint-09-ge-frame-time.md) · **Next:** Sprint 11 — Unified timeline and gate

## Goal

Preserve the display list that produced a slow iteration, with a hard bound on
how many are kept, and show what is inside it without guessing what an opcode
means.

## Readiness

- `gu-scene` records per-iteration time and counts (Sprint 9); a slow iteration
  is identifiable by index.
- `sceGuFinish()` returns the list size in **bytes**, not words: the SDK's own
  `doublelist` sample passes the value straight to
  `sceKernelDcacheWritebackRange`. The capture therefore divides by four and
  rejects a non-multiple as an error.
- The scene builds its list in a static 4 096-word (16 384-byte) buffer, so a
  list that exceeds it is truncated and must be marked as truncated.
- The list is overwritten on the next `sceGuStart`, so it must be copied before
  the next iteration begins.
- No `PspGeCommand` enum exists in this SDK, so opcode names are **not**
  available. They are labelled by controlled experiment, not by guess.
- The trace container and `capture` importer exist; this sprint reads the
  device file directly and does not put list bytes into a trace.

## How it will work

| Concern | Decision |
|---|---|
| Capture point | after `sceGuSync`, before the next `sceGuStart`; `bytes = sceGuFinish()` is the size to copy |
| Size handling | `words = bytes / 4`; `bytes % 4 != 0` marks the list `invalid` and it is not parsed |
| Trigger | iteration `elapsed_us` at or above a threshold read from `host0:/gu-scene/capture_request` (`threshold_us=`, `max_lists=`); no file means off |
| Bound | at most `max_lists` (default 2) and at most 4 096 words each; further crossings are counted as dropped |
| File | `host0:/gu-scene/lists.bin`: 8-byte magic `PSPGE1\0\0`, `u32 count`, then per list `u32 index`, `u32 elapsed_us`, `u32 bytes`, `bytes/4 × u32` |
| Write time | captured lists are buffered in RAM (2 × 16 KB) and written once after the loop |
| Listing | a `#` line in `iterations.txt` reports `captured=N dropped=M` |
| Command shape | **every word is one command**: `opcode = word >> 24`, the low 24 bits are that command's data, not an argument count. Measured, not assumed — see the experiment below |
| Opcode histogram | one increment per word; unknown opcodes print as `0xNN` |
| Naming by experiment | a `DRAWS=0` build is compared with the normal build; the difference must be exactly 40 words and 10 commands of one opcode per list, and only then is it labelled |
| Validation | the 10-draw list must be 40 words longer than the 0-draw list and differ by exactly 10 of one opcode; anything else is a finding, not a tolerance |
| `DRAWS` knob | `Makefile` gains `DRAWS ?= 10` and passes `-DDRAWS_PER_ITERATION=$(DRAWS)`; `main.c` guards the value with `#ifndef` so the flag can override it |
| Trigger visibility | `iterations.txt` starts with `# capture off` or `# capture on threshold_us=N max_lists=N captured=N dropped=M`, so a missing request file cannot look like a bug |
| Cost | the copy is bounded by 16 KB with two buffers already resident; effect on p50 is measured, not asserted |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S10-01 | Triggered capture in `gu-scene` | psp | M | S9-03 | **Done** | `threshold_us=0 max_lists=2` produces exactly 2 lists; each list's `bytes` equals `sceGuFinish()`'s return on that iteration; a third crossing is reported as dropped in `iterations.txt` |
| S10-02 | Opcode histogram | host | M | S10-01 | **Done** | `trace-analyzer gelists lists.bin` prints per-list words and per-opcode counts; commands equal words on every list; the normal build shows 10 commands of opcode 0x04 per list; state and texture opcodes are reported, not named |
| S10-03 | Label the draw opcode by experiment | psp+host | S | S10-02 | **Done** | Normal 48 words versus `DRAWS=0` 8 words per list: exactly 40 words and 10 occurrences of opcode 0x04 differ, and the eight state words are identical; 0x04 is named `(draw)` in the tool |
| S10-04 | Groom Sprint 11 | psp | S | S10-03 | **Done** | `sprint-11-*.md` is Ready: CPU/GE/USB timeline, stall classification, Phase 3 gate |

## Out of scope

- Full GE command decoding (state, matrices, texture formats). Only the draw and
  texture opcodes are named, and only after the experiment.
- Writing list bytes into a trace. The binary stays on the device file this
  sprint; only sizes and counts enter the gate.
- GE busy time from the GE side. That needs the GE interrupt and belongs to
  Sprint 11.

## Results

Measured 2026-11-30 — [`../measurements/2026-11-30-ge-list-capture.md`](../measurements/2026-11-30-ge-list-capture.md):

| Result | Value |
|---|---|
| Trigger | `threshold_us=0 max_lists=2` captured 2 and dropped 198 in every run |
| List size | 48 words (192 B) per captured list with 10 draws; 8 words (32 B) with `DRAWS=0` |
| Draw opcode | **0x04**, 10 per list; the `DRAWS=0` build differs by exactly 40 words and 10×0x04, state words identical |
| Capture cost | p50 37 µs with capture on versus 38 µs off — below the measurement's resolution |
| Host tool | `gelists` prints per-list words, per-opcode counts and marks 0x04 as draw |

## Measurement plan

| Question | How |
|---|---|
| Does the trigger fire only when slow? | Two runs: `threshold_us=0` versus a threshold above every measured iteration; captured counts compared |
| Is the capture bounded? | `max_lists=2` with many crossings; file count 2, dropped count reported |
| Does the walker agree with the list? | For every list, consumed words versus `bytes/4`; any mismatch is a failure, not a tolerance |
| Is the draw opcode really the draw opcode? | The `DRAWS=0` difference: exactly 10 commands per list, one opcode, nothing else moving |
| Does the copy cost anything? | p50 with capture off and on, three runs each |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| The list buffer is reused | A captured "list" could be the next iteration's | Copy after `sceGuSync` and before `sceGuStart`; record the index with it | Known |
| `sceGuFinish()` returns bytes | Treating it as words would copy four words per byte-count | The SDK sample's dcache use settles the unit; size is divided by four and checked | Resolved |
| Command/argument confusion | A wrong segmentation model would mislabel vertex data as opcodes | Measured: 10 draws add 40 words and 10× opcode 0x04; the 0-draw list keeps the same eight state words | Resolved |
| A threshold that never triggers | An empty file that looks like a bug | The `threshold_us=0` run is part of acceptance | Known |
| Opcode inference from one experiment | A wrong label would poison the histogram | Require exactly 10 commands different, isolated to one opcode | Known |
| 4 096 words may be less than a real list | Truncated capture, silently | Record `bytes` requested and words copied; mark truncated lists | Open |
| Copying perturbs the iteration it measures | The slow iteration changes | p50 with capture off and on; the captured iteration's own time is marked | Open |

## Definition of Done

- [x] Captures from three runs; bounded and dropped counts reported.
- [x] Histogram and `DRAWS=0` comparison measured; 0x04 named.
- [x] Measurement file under `docs/measurements/` with provenance.
- [x] Sprint 11 file ready.
- [x] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-3.md`](phase-3.md)
- Previous sprint: [`sprint-09-ge-frame-time.md`](sprint-09-ge-frame-time.md)
- Decisions: [`../decisions/0002-host-side-recording.md`](../decisions/0002-host-side-recording.md)
