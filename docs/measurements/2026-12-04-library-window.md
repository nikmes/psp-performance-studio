# 2026-12-04 — Library window: raylib versus native under vsync

> **Status:** Measured · **Sprint:** 15 · **Phase:** 5
> **Related:** [`../sprints/sprint-15-library-adapters.md`](../sprints/sprint-15-library-adapters.md), [`2026-12-04-benchmarks-native.md`](2026-12-04-benchmarks-native.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, 64 MB, ARK-5, port 10000 |
| Toolchain | `pspdev-street`, `psp-gcc 15.2.0` |
| Adapters | native (sceGu), raylib-psp (`libraylib.a` over PSPGL) |
| Display | 480×272, on for both; native waits `sceDisplayWaitVblankStart`, raylib waits in `EndDrawing` |
| Runs | native B10 ×3, raylib B10 ×3, one run each for B01/B05 on both |
| Provenance | **Measured** |

## The window rule applied

raylib on B10: `preswap` 412 µs against `frame` 16 715 µs = **2.5 %**, far below
the 25 % threshold. The batch is flushed at the swap, so the comparable window
is the **whole frame** for both adapters. Every result now says
`window=frame`, `display=on`, `vsync=on`.

## Results

| Benchmark | Native frame | Native preswap | Raylib frame | Raylib preswap | OSLib frame | OSLib preswap |
|---|---|---|---|---|---|---|
| B01 clear | 16 682 | **452** | 16 717 | **77** | 16 683 | 459 |
| B05 64 sprites / 64 rects | 16 682 | 141 | 16 716 | 640 | 16 683 (rects) | 334 (rects) |
| B10 100 triangles | 16 682 | 121 | 16 715 | 412 | not available | — |

OSLib's scene is 64 **filled rectangles**, not textured sprites; its result
says `scene=rects`, and no row compares it with B05's textured work.

All values are p50 in microseconds.

- **Frames are vsync-bound and within 35 µs of each other** (0.2 %). The swap
  dominates: native's swap alone is ~16.5 ms, raylib's ~16.3 ms. A frame-time
  comparison can bound library overhead to one vblank, not separate it.
- **`preswap` is not comparable across adapters.** Native's window ends after
  `sceGuSync`, so it contains the GE completion; raylib's ends before
  `EndDrawing`, so it contains command building only.
- That difference explains the two surprises in the table: **native clear is the
  slowest native preswap (452 µs)** because a full 480×272 clear is fill-bound
  and `sceGuSync` waits for it; **raylib clear looks cheapest (77 µs)** because
  its clear executes during the swap it does not wait for inside the window.

## What the comparison may and may not say

| Claim | Allowed |
|---|---|
| "Both adapters finish a frame inside one vblank" | Yes — frame p50 is the evidence |
| "raylib's per-frame CPU submission on B10 is 412 µs" | Yes, for raylib's definition of submission |
| "raylib is 3.4× slower at submission than native on B10" | **No** — the two `preswap` windows measure different things |
| "raylib is slower/faster than native" | **No** — the frame window cannot separate them |

To compare submission honestly, native would need a window ending at
`sceGuFinish` without the sync, which is a different instrument and belongs with
the flushed-batch question Sprint 16 may take up.

## Adapter status

- **native**: display mode, optional vsync wait, three timings per run.
- **raylib**: B01/B05/B10 run 200 frames, three timings per run, counts
  `partial` (the library submits its own geometry). CloseWindow is not called:
  files are written before any teardown, so a fault there cannot lose a run.
- The OSLib rows are `mode=eboot`, pulled from `ms0:/BENCH/` after the run; all
  three adapters land inside the same 35 µs frame band.
- **OSLib**: works **only as an EBOOT**, which is the finding. As a
  PSPLink-loaded PRX, `oslInit`, `oslInitGfx`, `oslStartDrawing`,
  `oslClearScreen`, `oslDrawFillRect` and `oslEndDrawing` all return, and the
  fault is in `oslSyncFrame` / the swap path — in every configuration tried
  (single and double buffering, 64 KiB thread, drawing brackets, and replacing
  `oslSyncFrame` with a manual swap). Built as `EBOOT.PBP`, launched from the
  XMB, and writing to `ms0:/BENCH/`, it completes both scenes and returns.
  OSLib needs to own the application, not run inside PSPLink's module context.

## Artifacts

`/home/psp/evidence/benchmarks/2026-12-04/<bench>-<adapter>/run-N/` with three
frame files and `result.txt` per run.

## Provenance

**Measured** on lane B. The window rule was fixed in the sprint before these
runs; the conclusion about `preswap` comparability comes from the definitions of
the two windows, stated in the code and in this file.
