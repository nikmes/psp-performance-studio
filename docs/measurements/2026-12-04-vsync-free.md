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

## OSLib: pending

The EBOOT on `ms0:/PSP/GAME/OSLBENCH/` now asks for `oslSetVSync(0)` and calls
`oslSyncFrameEx(0, 0, 0)`. It needs a launch from the XMB; until it runs, the
OSLib row is blank with that reason, not a guess.

## Capability table

| Adapter | Non-blocking swap reachable | Evidence | Comparable window |
|---|---|---|---|
| native | **yes** | swap 6–7 µs, frame 110–465 µs | `frame_novsync` |
| raylib | **no, through its API** | two attempts, swap 16.5–16.6 ms | `frame` (vsync-bound) only |
| OSLib | pending | EBOOT prepared, not yet run | — |

Consequence for comparisons: native can now be raced against another adapter
only if that adapter also reaches `frame_novsync`. raylib cannot, so **no
cross-library frame race exists yet**; the useful comparison that remains is
native's work-bound frame against raylib's `preswap` for the *same scene*, with
the window difference stated — or a future common "list submitted" window.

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
