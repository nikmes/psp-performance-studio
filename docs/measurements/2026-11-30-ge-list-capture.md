# 2026-11-30 — Triggered GE list capture and the draw opcode

> **Status:** Measured · **Sprint:** 10 · **Phase:** 3
> **Related:** [`../sprints/sprint-10-ge-list-capture.md`](../sprints/sprint-10-ge-list-capture.md), [`2026-11-29-gu-iterations.md`](2026-11-29-gu-iterations.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, 64 MB, ARK-5, port 10000, `/home/psp/psp-lanes/street` |
| Toolchain | `pspdev-street`, `psp-gcc 15.2.0` |
| Scene | `target/psp/gu-scene/`, 200 iterations, 10 draws each |
| Builds | `gu-scene-instr.prx` 161 770 B, `gu-scene-instr-nodraw.prx` 161 658 B (`DRAWS=0`) |
| Run | `scripts/gu-capture.sh`, 3 runs capture-off, 3 runs capture-on, 1 run `DRAWS=0` |
| Provenance | **Measured** |

## Trigger and bound

Every capture-on run reports:

```
# gu-scene iterations=200 instrumented=1 capture=on threshold_us=0 max_lists=2 captured=2 dropped=198
```

Two lists kept, 198 further crossings counted as dropped. Capture-off runs report
`capture=off captured=0 dropped=0`, so a missing request file cannot be mistaken
for a broken trigger.

## What a list contains

| Opcode | 10 draws per list | `DRAWS=0` per list | Reading |
|---|---|---|---|
| 0x01 | 10 | 0 | address of the vertex data, once per draw |
| 0x04 | **10** | **0** | **the draw command** |
| 0x10 | 10 | 0 | base address, once per draw |
| 0x12 | 10 | 0 | vertex type, once per draw |
| 0x0C, 0x0F | 1 each | 1 each | list end markers |
| 0x9C, 0x9D | 1 each | 1 each | frame buffer pointer and width |
| 0xA0, 0xA8, 0xB8, 0xCB | 1 each | 1 each | texture address, buffer width, size, flush |

Total: **48 words (192 bytes)** with draws, **8 words (32 bytes)** without. The
difference is exactly 40 words — four words per draw — and exactly ten more
occurrences of opcode `0x04`, with all eight state words unchanged. That is the
experiment that names the draw opcode; nothing was inferred from a table alone.

Command names for 0x01/0x10/0x12 come from PPSSPP's public GE command enum
([`GPU/ge_constants.h`](https://github.com/hrydgard/ppsspp/blob/master/GPU/ge_constants.h));
only `0x04` is labelled by our own measurement.

## The model was wrong first

The initial walker treated a word as `opcode + argument count` and skipped
`args` words. On the real data that produced opcode `0x9c` with an "argument
count" of millions and a walk that overshot by hundreds of words. The fix was
not a tolerance: **every word is one command**, and the low 24 bits are that
command's data. The 4-words-per-draw difference above is what proves the new
model, and the `DRAWS=0` build is the control that makes it visible.

A second defect surfaced in the same run: the device wrote a 16-byte header
while the written format and the parser used 12 (8-byte magic + `u32` count).
The first capture batch parsed as `malformed 1`; the header was fixed on the
device and the batch re-run.

## Cost of capture

| Build state | Run 1 p50 | Run 2 p50 | Run 3 p50 | p99 |
|---|---|---|---|---|
| Capture off | 38 µs | 38 µs | 38 µs | 39 / 73 / 40 |
| Capture on | 37 µs | 37 µs | 37 µs | 39 / 40 / 71 |

The copy is two 192-byte memcpys in 200 iterations; its cost is below the
measurement's resolution, and the 1 µs lower capture-on figure is noise, not a
speedup. p99 outliers (71–73 µs) persist in both states, as in Sprint 9.

Note the build baseline: p50 here is 37–38 µs, while Sprint 9's build measured
35 µs. The difference is between builds, not between capture settings; the
capture on/off pair inside this build is the comparison that isolates capture.

## Host tool

```
gelists lists.bin
lists 2  malformed 0
list index=0 elapsed_us=39 words=48 commands=48
list index=1 elapsed_us=39 words=48 commands=48
opcodes (one command per word):
  0x01 20  0x04 20 (draw)  0x0c 2  0x0f 2  0x10 20  0x12 20
  0x9c 2   0x9d 2   0xa0 2   0xa8 2   0xb8 2   0xcb 2
words_total=96 commands_total=96
```

The `DRAWS=0` file prints 16 words, 16 commands and none of 0x01/0x04/0x10/0x12.

## Artifacts

`/home/psp/evidence/gu-capture/2026-11-30/`:
`off/run-{1,2,3}/`, `on/run-{1,2,3}/`, `nodraw/run-1/` — each with
`iterations.txt`, `result.txt`, `counters.txt` and, where capture was on,
`lists.bin`. A first `on/` batch with the 16-byte header was replaced after the
fix; its only surviving fact is the malformed parse.

## Provenance

**Measured** on lane B. The draw opcode is established by a controlled
difference, not by a table; the state opcodes are named from a public enum and
the document says which is which.
