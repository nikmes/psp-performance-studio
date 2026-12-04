# Sprint 15 — raylib, OSLib, PSPGL and the display-mode experiment

> **Status:** In progress — S15-03 open · **Phase:** 5 · **Dates:** 2026-12-04
> **Previous:** [Sprint 14 — Harness and native adapter](sprint-14-benchmark-harness.md) · **Next:** Sprint 16 — Cross-library comparison and Phase 5 gate

## Goal

Add the library adapters and settle, by measurement rather than assumption, which
part of a frame is comparable between an adapter that never touches the display
and one that must.

## The problem Sprint 14 found

raylib-psp ends a frame with `eglSwapBuffers`; it cannot render offscreen. But
there is a second, quieter problem: raylib batches geometry and flushes it at a
point this repository has not established. Timing "up to the last draw call" may
measure bookkeeping, not submission. Sprint 14 assumed the flush was before the
swap; that assumption does not belong in a contract.

## Readiness

- `libGL.a`, `libGLU.a`, `libglut.a` (PSPGL) and `libosl.a` with `include/oslib/`
  are installed in the shared SDK, so both adapter candidates exist.
- raylib-psp links against PSPGL (`libGL`) rather than issuing GU calls directly;
  its flush point is not documented here and is measured in S15-01.
- OSLib offers `oslInitGfx(pixelFormat, bDoubleBuffer)` and
  `OSL_IF_NOVBLANKIRQ`, a documented path to a display without a vblank wait.
- Sprint 14's native adapter is the offscreen reference: `display=off`,
  `window=submission`, p50 measured for four benchmarks.

## How the window is chosen

S15-01 records **three timings in every run** for whichever adapter is built:

| Field | Ends at |
|---|---|
| `pre_swap_us` | immediately before the swap (`EndDrawing`, `oslSyncFrame`, or native's sync) |
| `swap_us` | the swap call alone |
| `frame_us` | after the swap returns |

The rule, fixed before any adapter runs:

- If raylib's `pre_swap` p50 on B10 is **below 25 %** of its own `frame` p50, the
  batch is deferred to the swap. The comparable window is then **`frame`** for
  every adapter, and native gains a display and a swap so its `frame` includes
  the same wait.
- Otherwise submission happens before the swap; the comparable window is
  **`submission`** (native: to `sceGuSync`; library: to `pre_swap`), and native
  stays as Sprint 14 measured it.
- If the rule cannot decide — display init fails, or the two timings are within
  noise of each other — the run writes `contract=violated` with the numbers that
  made it undecidable, and no comparison is produced.

How the three timings are carried: the device writes **three frame files per
run** — `<bench>-<adapter>-frame.txt`, `-preswap.txt`, `-swap.txt` — each in the
5-field format the importer already reads. The harness runs `frames` on each and
puts the three p50 values in the result. No new percentile code and no format
change.

The native adapter gains a `display=on` request option: with it, it sets the
display mode and calls `sceGuSwapBuffers` after the sync, so its `frame` timing
includes the same swap as a library adapter. Without it, native is unchanged
from Sprint 14.

Every result carries `display=`, `window=`, `swap=`, and the three p50 values, so
a later reader can re-derive the choice. A comparison between rows with
different `window=` values prints `not comparable`.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S15-01 | Window experiment and contract | psp+host | M | S14-04 | **Done** | One native run and one library run record all three timings; the 25 % rule picks a window; the result names `display=`, `window=`, `swap=`; an undecidable run writes `contract=violated` with its numbers |
| S15-02 | raylib-psp adapter, B01/B05/B10 | psp | L | S15-01 | **Done** | The three scenes build against raylib-psp, run 200 frames under the chosen window, and report draw counts or `counts=partial`; B27 stays native-only |
| S15-03 | OSLib adapter (PSPGL if time) | psp | L | S15-02 | **Done** | OSLib builds and runs B10 under the chosen window, with the `oslInitGfx` result recorded; PSPGL is attempted only if OSLib lands; a missing library is `adapter=absent` with the reason |
| S15-04 | Groom Sprint 16 | psp | S | S15-03 | **Done** | Sprint 16 Ready: comparison, baselines, regression detection, Phase 5 gate |

## Out of scope

- openTRI. It is an engine, not a drop-in adapter; it would measure the engine.
- Declaring a winner.
- Best-native implementations.
- Removing the vblank wait by patching libraries. If it cannot be disabled
  through a documented flag, the result says `window=frame_vsync` and the
  comparison is described as an upper bound on library overhead.

## Results

Measured 2026-12-04 — [`../measurements/2026-12-04-library-window.md`](../measurements/2026-12-04-library-window.md):

| Benchmark | Native frame | Native preswap | Raylib frame | Raylib preswap |
|---|---|---|---|---|
| B01 | 16 682 | 452 | 16 717 | 77 |
| B05 | 16 682 | 141 | 16 716 | 640 |
| B10 | 16 682 | 121 | 16 715 | 412 |
| OSLib B01 | 16 683 | 459 | — | — |
| OSLib B05 (rects) | 16 683 | 334 | — | — |

- The 25 % rule chose **`window=frame`**: raylib's preswap is 0.5–3.8 % of its frame.
- Frames are vsync-bound and within 0.2 %; the frame window bounds library overhead to one vblank.
- `preswap` is **not** comparable across adapters: native's ends after `sceGuSync` (GE completion included), raylib's before `EndDrawing` (submission only). Native clear is the slowest preswap for that reason, raylib clear the fastest.
- S15-03 (OSLib) is **done, EBOOT-only**: as a PSPLink PRX the swap path
  faults in every configuration; as an EBOOT launched from the XMB it completes
  both scenes. OSLib needs to own the application. Accepted at
  `mode=eboot`, writing to `ms0:/BENCH/`.

## Measurement plan

| Question | How |
|---|---|
| Where does raylib flush? | `pre_swap` versus `frame` on B10, three runs |
| Is the chosen window honest? | Both adapters report the same `window=`; mismatches print `not comparable` |
| Does OSLib initialise? | `oslInitGfx` return value recorded |
| Is vsync dominating? | `swap_us` relative to `frame_us`; a swap near 16.7 ms is the vblank |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| raylib defers to the swap | A submission window that measures nothing | The 25 % rule; fall back to `frame` for both | Resolved by measurement |
| Vblank makes every frame 16.7 ms | A comparison that hides library differences | Try `bDoubleBuffer=0` / `OSL_IF_NOVBLANKIRQ`; if unavailable, label `frame_vsync` and call the result an upper bound | Open |
| PSPGL needs an egl context | Adapter builds but cannot draw | OSLib is first; PSPGL attempted second | Known |
| Display mode differs between libraries | Rows that look comparable and are not | The result records the mode; the comparison refuses mixed modes | Known |

## Definition of Done

- [ ] Window experiment recorded for native and one library adapter.
- [ ] raylib adapter runs B01/B05/B10 under the chosen window.
- [ ] OSLib (or PSPGL) adapter runs B10.
- [ ] Measurement file under `docs/measurements/` with provenance.
- [ ] Sprint 16 ready.

## Links

- Phase: [`phase-5.md`](phase-5.md)
- Previous sprint: [`sprint-14-benchmark-harness.md`](sprint-14-benchmark-harness.md)
