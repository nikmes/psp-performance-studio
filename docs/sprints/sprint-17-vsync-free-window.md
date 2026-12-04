# Sprint 17 — Is a vsync-free window reachable?

> **Status:** Done · **Phase:** 5 follow-up · **Dates:** 2026-12-04
> **Previous:** [Sprint 16 — Comparison and gate](sprint-16-comparison-and-gate.md) · **Next:** Phase 6 UI (renumbered to Sprint 18)

## Why this sprint exists

The Phase 5 gate passed with one limitation: every adapter's frame is bound by
the 16.7 ms vblank, so the frame window cannot rank libraries and a 10 %
improvement hides inside the wait. Sprint 16 moved regression detection to
`preswap`, but `preswap` is not comparable across adapters — native includes
`sceGuSync`, the libraries end before their swap.

A probe before this sprint already answered part of the question: calling
`PSP_SetVsync(0)` in raylib changed nothing measurable for the frame —
`swap = 16 575 µs`, `frame = 16 713 µs`. Whatever PSPGL does with
`eglSwapInterval(0)`, it still waits for the screen. So this sprint does not
promise a cross-library race; it produces a **capability table** saying, per
adapter, which window is achievable and why.

## What "vsync-free" means here

A swap that returns without waiting for the next display refresh. The test is
purely numerical: on B01, whose work is under 500 µs, a non-blocking swap gives
a **frame p50 under 1 ms**. A frame near 16.7 ms means the wait is still there,
whatever the API returned.

## Readiness

- Native already has a working vsync-free path: `display=on`, `vsync=off` gave
  B10 `frame = 105 µs` in the Sprint 15 probe.
- raylib exposes `PSP_SetVsync(int)`; the pre-sprint probe shows it does not
  remove the wait on this build.
- OSLib exposes `oslSetVSync(0)` and `oslSyncFrameEx(frameskip, maxskip,
  vsync)`; under PSPLink its sync path faults, so it must be tested as an EBOOT.
- Baselines and the 10 % rule from Sprint 16 are independent of this sprint.

## How it will work

| Concern | Decision |
|---|---|
| Success test | B01 frame p50 **< 1 000 µs** with the adapter's own swap; a frame near 16.7 ms is a failure with evidence, not a retry |
| Native | run B01 and B10 with `display=on`, `vsync=off`, three runs each; expected ~33–105 µs |
| raylib, attempt 1 | `PSP_SetVsync(0)` after `InitWindow`, `SetTargetFPS(0)`; record swap and frame |
| raylib, attempt 2 | `SetConfigFlags(FLAG_VSYNC_HINT)` absent by default; confirm nothing else enables it; if an EGL handle is reachable, try `eglSwapInterval(device, 0)` directly and record the return |
| raylib, stopping rule | if every attempt leaves swap ≥ 16 ms, record `swap=blocking` with the three numbers and stop; patching PSPGL is out of scope |
| OSLib | EBOOT build with `oslSetVSync(0)`; if the sync faults, try `oslSyncFrameEx(0, 0, 0)`; if both fault, record the fault |
| Window names | `window=frame_novsync` when the swap is non-blocking; `window=frame_vsync` when it is not; mixed rows print `not comparable` |
| Queue starvation | with a non-blocking swap the next frame may block on buffer availability; that block is part of the measurement and is reported, not subtracted |
| Result fields | `swap=`, `frame=`, `vsync_requested=`, `vsync_effective=`, attempt name |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S17-01 | Native vsync-free baseline | psp | S | S16-04 | **Done** | B01 and B10, `vsync=off`, three runs: frame p50 < 1 000 µs on all six; window=`frame_novsync` |
| S17-02 | raylib attempts and stopping rule | psp | M | S17-01 | **Done** | At most three documented attempts; either frame p50 < 1 000 µs, or `swap=blocking` recorded with the numbers and the APIs tried |
| S17-03 | OSLib EBOOT attempt | psp | S | S17-02 | **Done** | `oslSetVSync(0)` or `oslSyncFrameEx(0,0,0)` gives frame p50 < 1 000 µs, or the fault is recorded with the stage |
| S17-04 | Capability table and gate addendum | all | S | S17-03 | **Done** | One table per adapter: achievable window, swap time, evidence; Phase 5 gate gains an addendum naming which comparisons became possible and which did not |

## Out of scope

- Patching PSPGL, raylib or OSLib sources. Those are other repositories.
- Tearing and visual correctness: with the swap non-blocking the picture may
  tear, which is irrelevant to a timing benchmark and stated as such.
- Claiming a user-visible frame rate from a vsync-free run. These are
  throughput numbers.

## Results so far

Measured 2026-12-04 — [`../measurements/2026-12-04-vsync-free.md`](../measurements/2026-12-04-vsync-free.md):

| Adapter | Swap | Frame | Window |
|---|---|---|---|
| native B01 | 7 µs | **465 µs** | `frame_novsync` |
| native B10 | 6 µs | **110 µs** | `frame_novsync` |
| raylib B10, two attempts | 16 575 / 16 577 µs | 16 713 µs | `frame` (blocking) |

Native is work-bound by two orders of magnitude. raylib is **`swap=blocking`**:
`PSP_SetVsync(0)` moves submission (412 → 136 µs) but not the wait. OSLib is
also **`swap=blocking`**: `oslSetVSync(0)` with `oslSyncFrameEx(0,0,0)` still
waits 16.2 ms. Only native reaches a work-bound frame; no cross-library frame
race exists yet.

## Measurement plan

| Question | How |
|---|---|
| Is the swap actually non-blocking? | B01 frame < 1 ms, three runs; swap p50 printed |
| Does the request take effect? | `vsync_requested` versus `vsync_effective`, the latter from the swap time |
| What does a work-bound frame cost? | B10 frame p50 with the same window, per adapter that reaches it |
| Does queueing reintroduce a wait? | Look for bimodal frames or a swap that grows with frames drawn |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| PSPGL ignores `eglSwapInterval(0)` | raylib cannot be freed | Recorded as blocking with numbers; the table says so | Known (probe) |
| Buffer starvation with a non-blocking swap | A later frame waits for a free buffer | Measured as part of the frame; bimodality reported | Open |
| OSLib's sync faults as an EBOOT | No OSLib row | Fault recorded with the stage; the table has a blank with a reason | Open |
| A "vsync-free" number quoted as a game frame rate | Misleading | Results labelled throughput; the gate addendum repeats it | Known |

## Links

- Phase: [`phase-5.md`](phase-5.md)
- Gate that this follows: [`../measurements/2026-12-04-phase-5-gate.md`](../measurements/2026-12-04-phase-5-gate.md)
- Previous sprint: [`sprint-16-comparison-and-gate.md`](sprint-16-comparison-and-gate.md)
