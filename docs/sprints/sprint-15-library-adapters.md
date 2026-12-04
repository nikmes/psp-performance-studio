# Sprint 15 — raylib, PSPGL, OSLib and the display-mode decision

> **Status:** Ready · **Phase:** 5 · **Dates:** after Sprint 14
> **Previous:** [Sprint 14 — Harness and native adapter](sprint-14-benchmark-harness.md) · **Next:** Sprint 16 — Cross-library comparison and Phase 5 gate

## Goal

Add the library adapters — starting with the one Sprint 14 could not do — and
settle how a library that needs a display is compared with one that does not.

## The problem Sprint 14 found

raylib-psp's PSP platform ends a frame with `eglSwapBuffers`. It cannot render
offscreen, so it cannot be timed in the same window as the native adapter, which
never touches the display. Comparing them without saying so would compare a
frame that waits for a screen with one that does not.

## Decision

**Both adapters use the display, at the same mode, with swap excluded from the
window.** Concretely:

- `sceDisplaySetMode(0, 480, 272)` and a 16-bit framebuffer once, before the
  loop; the same for both adapters.
- The measured window ends at the last draw submission: for native, after
  `sceGuSync`; for raylib, after the last draw call and **before**
  `EndDrawing()`'s swap.
- `EndDrawing()` still runs, outside the window, so the library is used as its
  users use it.
- The result records `display=on`, `window=submission`, `swap=excluded`, and the
  display mode.
- The native adapter is re-run under this mode so the comparison is like with
  like; its Sprint 14 offscreen numbers stay as the pre-display baseline.

If excluding the swap turns out not to be possible for raylib (for example if
drawing is deferred until `EndDrawing`), the fallback is stated in the result:
`window=frame_with_swap` for both adapters, and the ratio is then about
end-to-end frame cost, not submission cost.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S15-01 | Display-mode contract | psp+host | M | S14-04 | Ready | Both adapters set the same display mode; results carry `display=on`, `window=`, `swap=`; a run that cannot honour the contract writes `contract=violated` instead of numbers |
| S15-02 | raylib-psp adapter, B01/B05/B10 | psp | L | S15-01 | Ready | The three scenes build against raylib-psp, run 200 frames, and report draw counts or `counts=partial`; B27 stays native-only because it has no library-specific work |
| S15-03 | PSPGL and OSLib adapters | psp | L | S15-02 | Ready | At least one of the two builds and runs B10; draw counts and frame times recorded; a missing library is reported `adapter=absent` with the reason |
| S15-04 | Groom Sprint 16 | psp | S | S15-03 | Ready | Sprint 16 Ready: cross-library comparison, baselines, regression detection, Phase 5 gate |

## Out of scope

- openTRI. It is an engine, not a drop-in adapter; it would measure the engine.
- Declaring a winner. Sprint 16 compares with evidence.
- Best-native implementations.

## Measurement plan

| Question | How |
|---|---|
| Does the display contract hold? | Result fields checked by the harness; a violation is an error |
| Is raylib's work the same? | Scene draw counts where visible; a difference is reported |
| Is the window comparable? | Both adapters report the same `window=` value; a mismatch fails the comparison |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| raylib defers draws to `EndDrawing` | Excluding the swap is impossible | Fallback window stated in the result for both adapters | Open |
| Display mode needs the framebuffer and may fail on some CFW | A run with no display | Error code recorded; the benchmark does not silently fall back | Open |
| PSPGL/OSLib availability | A missing library blocks an adapter | `adapter=absent` with the reason; one of the two suffices | Known |

## Links

- Phase: [`phase-5.md`](phase-5.md)
- Previous sprint: [`sprint-14-benchmark-harness.md`](sprint-14-benchmark-harness.md)
