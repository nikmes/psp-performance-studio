# 2026-12-04 — Is a vsync-free window reachable?

> **Status:** Measured (OSLib pending a console launch) · **Sprint:** 17 · **Phase:** 5 follow-up
> **Related:** [`../sprints/sprint-17-vsync-free-window.md`](../sprints/sprint-17-vsync-free-window.md), [`2026-12-04-phase-5-gate.md`](2026-12-04-phase-5-gate.md)

## Success test

B01's work is under half a millisecond. A non-blocking swap therefore gives a
frame p50 **under 1 ms**; a frame near 16.7 ms means the swap still waits for
the screen, whatever the API returned.

## Native: reachable

| Benchmark | Run 1 | Run 2 | Run 3 | Window |
|---|---|---|---|---|
| B01 | 465 µs frame / 458 preswap / **7 swap** | same | same | `frame_novsync` |
| B10 | 110 µs frame / 104 preswap / **6 swap** | same | same | `frame_novsync` |

Both pass the test by two orders of magnitude. The native adapter's
`display=on, vsync=off` path was already working; what changed is that the
harness now names the window `frame_novsync` when the swap returns in under
1 ms, instead of calling it `submission`.

## raylib: not reachable through its API

| Attempt | Calls | preswap | swap | frame | Verdict |
|---|---|---|---|---|---|
| 1 | `PSP_SetVsync(0)` after `InitWindow`, `SetTargetFPS(0)` | 138 µs | **16 575 µs** | 16 713 µs | blocking |
| 2 | `PSP_SetVsync(0)` after the first frame (in case init reset the interval) | 136 µs | **16 577 µs** | 16 713 µs | blocking |

`PSP_SetVsync(0)` affects submission (412 → 136 µs) but not the wait: the swap
returns only at the next vblank. PSPGL evidently ignores `eglSwapInterval(0)`,
or the wait is not the interval at all. Patching PSPGL is another repository,
so the stopping rule applies: **raylib is `swap=blocking`** on this build.

## OSLib: not reachable through its API

The EBOOT was rebuilt with `oslSetVSync(0)` and `oslSyncFrameEx(0, 0, 0)`,
launched from the XMB, and completed both scenes. Result:

| Benchmark | preswap | swap | frame |
|---|---|---|---|
| B01 clear | 460 µs | **16 223 µs** | 16 682 µs |
| B05 rects | 334 µs | **16 348 µs** | 16 682 µs |

The first frame after startup is fast (882 µs frame, 50 µs swap), then every
frame returns to ~16.2 ms. OSLib's sync still waits for the display, whatever
the vsync argument says — the same outcome as raylib, by a different route.

## Capability table

| Adapter | Non-blocking swap reachable | Evidence | Comparable window |
|---|---|---|---|
| native | **yes** | swap 6–7 µs, frame 110–465 µs | `frame_novsync` |
| raylib | **no, through its API** | two attempts, swap 16.5–16.6 ms | `frame` (vsync-bound) only |
| OSLib | **no, through its API** | `oslSetVSync(0)` + `oslSyncFrameEx(0,0,0)`; swap 16.2 ms | `frame` (vsync-bound) only |

Consequence for comparisons: **only native reaches `frame_novsync`**, so no
cross-library frame race exists. What remains possible is a common
**list-submitted** window: native stops at `sceGuFinish` (before `sceGuSync`),
OSLib stops after `oslEndDrawing`; raylib cannot be split this way because its
flush happens inside `EndDrawing` with the swap. That is a separate design
decision, not something this sprint can declare.

## What a vsync-free number is not

It is throughput, not a game frame rate. The screen may tear; frames may queue
against the GE. Native's 110 µs for B10 is the cost of building and submitting
the list when nothing waits for a display — a lower bound, not a claim about
how the same scene would look in a game.

## Artifacts

`/home/psp/evidence/benchmarks/novsync/` (native B01/B10, three runs each) and
`/home/psp/evidence/benchmarks/novsync-raylib/` (attempt 2). The EBOOT for the
OSLib attempt is at `ms0:/PSP/GAME/OSLBENCH/EBOOT.PBP`.

## Provenance

**Measured** on lane B for native and raylib. OSLib is **pending**, explicitly,
not inferred.
