# Sprint 14 — Benchmark harness and the first two adapters

> **Status:** Ready · **Phase:** 5 · **Dates:** after Sprint 13
> **Previous:** [Sprint 13 — VFPU and gate](sprint-13-vfpu-me-cache.md) · **Next:** Sprint 15 — PSPGL, OSLib, openTRI adapters

## Goal

Make the first four benchmarks run the same work through two different
libraries on the same console, with an environment block that makes the numbers
comparable — or visibly incomparable.

## Readiness

- Phase 1 measured the transport; Phase 3 measured GE counters, per-iteration
  time and list capture; Phase 4 added memory and VFPU context.
- `target/psp/gu-scene/` already builds plain and instrumented variants with a
  known draw/vertex picture.
- raylib-psp is available at `/home/psp/raylib-psp` with a validated library;
  its draw path is GU underneath, so an adapter is a thin scene, not a port.
- Every measurement so far names model, CFW, toolchain and build; the harness
  enforces the same block.

## Scope: four benchmarks first

| ID | Benchmark | Work | Why this one |
|---|---|---|---|
| B01 | Clear | 200 frames, clear to a fixed colour, no draws | Measures submission overhead with nothing to draw |
| B05 | Sprites | 200 frames × 64 sprites, one texture | The common 2D case; batching shows up here |
| B10 | Textured triangles | 200 frames × 100 triangles, 16-bit vertices, one texture | The basic 3D path, shared by both libraries |
| B27 | Matrix transforms | 100 000 VFPU matrix multiplies per frame for 100 frames | Reuses Sprint 13's kernel as a benchmark, not a microbenchmark |

Anything beyond these four is Sprint 15's job.

## How it will work

| Concern | Decision |
|---|---|
| Scene definition | each benchmark is one C file with `bench_setup()` and `bench_frame(int frame)`, compiled into both adapters |
| Adapters | `native/` uses sceGu/sceGum directly; `raylib/` uses the raylib-psp API for the same draw calls |
| Frame loop | 200 frames (B27: 100), `sceGuSync(GU_SYNC_FINISH, …)` closes each frame, timing from before `sceGuStart` to after the sync |
| Offscreen | no display, no swap: the same reason as Phase 3 — vsync would dominate the measurement |
| Instrumentation | counters compiled out by default; an `INSTRUMENT=1` build wraps the same symbols as `gu-scene` |
| Result file | `host0:/bench/<bench>-<adapter>.txt`: `bench=`, `adapter=`, `frames=`, `p50_us=`, `p99_us=`, `draws=`, `vertices=`, plus the environment block |
| Environment block | model, CFW, toolchain string, library name and version, build hash, date — written by the harness, not by hand |
| Harness | `scripts/bench.sh --bench B05 --adapter native|raylib --runs 3` builds if needed, resets, runs, collects, and refuses to run without the lane lock |
| Comparison | the harness prints each adapter's p50 side by side and the ratio; it does **not** declare a winner |
| Missing adapter | a benchmark with no raylib implementation prints `adapter=absent`, never a zero |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S14-01 | Harness and result format | host | M | S13-04 | Ready | `scripts/bench.sh` runs one benchmark on one adapter three times, writes the result file with the full environment block, and refuses without a lane lock; a missing adapter prints `absent`, not a number |
| S14-02 | Native GU adapter, four benchmarks | psp | L | S14-01 | Ready | B01, B05, B10, B27 build and run; draw and vertex counts match the scene arithmetic; three runs give p50 and spread |
| S14-03 | raylib-psp adapter, four benchmarks | psp | L | S14-02 | Ready | The same four scenes build against raylib-psp, report the same draw counts where the API allows, and state where it does not |
| S14-04 | Groom Sprint 15 | psp | S | S14-03 | Ready | Sprint 15 Ready: PSPGL, OSLib MODv2, openTRI adapters; equivalent-workload and best-native modes |

## Out of scope

- Declaring a library faster. Sprint 16 compares and explains; this sprint
  produces comparable numbers.
- Best-native implementations. Equivalent workload first.
- Display and vsync.
- Benchmarks beyond the four listed.

## Measurement plan

| Question | How |
|---|---|
| Is each adapter's work the same? | Draw and vertex counts from the counters, compared with the scene's arithmetic |
| Is the number stable? | Three runs, p50 and spread per adapter |
| Does the environment block travel with the result? | The harness writes it; the file is rejected if a field is missing |
| Where do the adapters differ structurally? | The result records draw counts; a difference is reported, not smoothed |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| raylib draws differ in batching | A "same workload" claim that is false | Record draws and vertices per adapter; a difference is a finding | Known |
| The bench scenes drift from `gu-scene` | Two scenes, two truths | `gu-scene` stays as the instrumented reference; benches state which scene produced a number | Known |
| Build hashes missing | Results that cannot be reproduced | Harness refuses to write a result without a hash | Resolved |
| Lane contention | A run that silently measures another session | The harness takes the lock before reset and holds it for all runs | Known |

## Definition of Done

- [ ] Four benchmarks on both adapters, three runs each.
- [ ] Result files with complete environment blocks.
- [ ] Measurement summary under `docs/measurements/` with provenance.
- [ ] Sprint 15 ready.

## Links

- Phase: [`phase-5.md`](phase-5.md)
- Previous sprint: [`sprint-13-vfpu-me-cache.md`](sprint-13-vfpu-me-cache.md)
- ADR-0015: [`../decisions/0015-vfpu-canonical-benchmark.md`](../decisions/0015-vfpu-canonical-benchmark.md)
