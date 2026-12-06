# Sprint 32 — Raylib profiler attribution and counters

> **Status:** Ready · **Phase:** 8 follow-up · **Dates:** after 2026-12-06
> **Previous:** [Phase 8 gate](../measurements/2026-12-06-phase-8-gate.md) · **Next:** Sprint 33 — Vita toolchain and transport

## Goal

Make Studio's profiler routine on raylib-psp benchmarks: symbolizable CPU
samples without patching files, exact per-frame draw counts, and — if the
driver exposes a list boundary — GE list capture.

## Why this sprint exists

A first exploratory run on the final raylib-psp pin (`57192548`) proved the
paths but exposed three gaps:

- Our kernel sampler collected **4 881 samples, 0 dropped** while
  `psp_2d_showcase` ran, but its module table resolved only 16 of 51 entries;
  all 1 789 user samples were `unknown`.
- After rebuilding the sample file with the inferred base (`0x08804000`), the
  same trace ranked cleanly: `__ieee754_rem_pio2f` 26.4 %, `__kernel_cosf`
  13.2 %, `rlpspDrawTextureQuadsEx` 13.1 %, `__kernel_sinf` 11.5 %,
  `main` 10.8 %, `sinf` 6.9 %. The data was always there; the attribution was
  not.
- The raylib adapter reports `counts=partial`, `total_draws=0` and `lists=0`:
  raylib's `pspgu` driver does not emit our instrumentation.

## Readiness

- `target/psp/sampler/sampler.prx` samples via a kernel alarm and writes
  `PSPSAMP1`; `capture --samples` and `trace-analyzer hotpaths` consume it.
- `target/psp/bench/raylib` links the final library and writes
  frame/preswap/swap files; `scripts/bench.sh --adapter raylib` runs it.
- `target/psp/sdk` provides link-time counters and the wrap flags (Sprint 28).
- The final raylib-psp pin and its showcase samples are available; both lanes
  work.
- `tools/pspgu` is the driver raylib links against; its list submit point is
  the candidate hook for S32-03.

## How it will work

| Concern | Decision |
|---|---|
| Attribution | the sampler records the module table at **request time** and again at **completion**, so an app that starts just before or exits just after sampling is still attributed; if `sceKernelQueryModuleInfo` refuses user modules, try the kernel module-list call and record which one worked |
| Module match | by the module's own name (`psp_2d_showcase`) and text base/size, exactly as `hotpaths --symbols name=elf` expects |
| Honest unknown | samples outside every recorded range stay `unknown` and are counted; no base is guessed in the tool |
| Counters | link `libpspstudio_instr` into the raylib adapter with the three wrap flags; take per frame and write draws/vertices/teximages into the 5-field rows |
| Counts in the result | `counts=exact` only when the instrumented arm measured; the plain arm keeps the sentinel |
| GE lists | hook the driver's list build/commit point, copy the list per frame into `lists.bin` with the index, and import it as kind-4 events; if the driver exposes no safe boundary, record the blocker and leave the task deferred |
| Overhead | counters and list copy are measured against the plain adapter; the list copy is capped per frame |
| Evidence | one measurement file with frames, counts, hotpaths and timeline for the 2D and 3D showcases |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S32-01 | Sampler module attribution | psp | M | Phase 8 gate | Ready | a raylib app sampled while running is listed in the module table with name, base and size; `hotpaths` attributes ≥ 95 % of user samples without editing the samples file; the unknown count is reported; sampler overhead and drop count unchanged |
| S32-02 | Counters in the raylib adapter | psp | M | S32-01 | Ready | B01 reports 1 draw / 2 vertices / 0 tex per frame, B10 100 / 300 / 0 (DRAWS=100), matching the native adapter; `result.txt` says `counts=exact`; delta against the plain adapter recorded |
| S32-03 | GE list capture from pspgu | psp | L | S32-02 | Ready | per-frame lists are captured and `trace-analyzer gelists` counts them; the Studio timeline shows `lists > 0`; if the driver has no safe boundary, the task is marked deferred with the exact blocker and no fake data |
| S32-04 | End-to-end evidence | all | S | S32-02, S32-03 | Ready | 2D and 3D showcases run with sampler and counters on both lanes; one measurement file carries frames, hotpaths, counts and (if captured) lists; `mkdocs build --strict` passes |

## Out of scope

- Changing raylib or its driver as a library feature; the hook is measurement-only.
- Re-running the optimisation work; raylib-psp development is finished.
- Fixing the workload's trig cost; the sprint measures and records it.
- Vita; Phase 9 starts at Sprint 33.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Kernel module-info API refuses user modules | Attribution stays unknown | Try the kernel list call; if neither works, record which call fails and defer with evidence | Known |
| App loads after the sampler's first scan | Missing module entry | Second scan at completion; request-time scan already sees a running app | Planned |
| `--wrap` also catches pspgu-internal calls | Counts differ from native | Compare against the native adapter's exact counts; report both if they differ | Planned |
| List copy distorts the frame | False timing | Cap the copy, measure instrumented vs plain, keep list capture out of timing arms | Planned |
| Lane busy during the long runs | Delayed evidence | Lock; use lane B first, lane A for cross-console | Accepted |

## Verification

- `capture --samples` + `hotpaths --symbols psp_2d_showcase=<elf>` on lane B.
- `scripts/bench.sh --adapter raylib` for B01/B10, both arms.
- `trace-analyzer frames`, `gelists`, `timeline` on the captured traces.
- `scripts/ci-local.sh` green; `mkdocs build --strict` passes.

## Evidence and artifacts

- Sampler output and module table before/after the fix.
- Hotpaths ranking for the 2D and 3D showcases.
- `result.txt` with `counts=exact` and the per-frame counts.
- Measurement file: `docs/measurements/2026-12-XX-raylib-profiler.md`.

## Definition of Done

- [ ] User-module attribution works without patching the sample file.
- [ ] Counts are exact on B01/B10 and match the native adapter.
- [ ] GE list capture works, or is deferred with the exact blocker.
- [ ] End-to-end evidence on both lanes.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
