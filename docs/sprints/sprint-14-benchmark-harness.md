# Sprint 14 — Benchmark harness and the first two adapters

> **Status:** Done · **Phase:** 5 · **Dates:** 2026-12-04
> **Previous:** [Sprint 13 — VFPU and gate](sprint-13-vfpu-me-cache.md) · **Next:** Sprint 15 — PSPGL, OSLib, openTRI adapters

## Goal

Make the first four benchmarks reproducible through one adapter on the same
console, with an environment block that makes every number comparable — and
record, with the reason, why the second adapter moved to Sprint 15.

## Adapter status

`native` (sceGu/sceGum) is implemented here. `raylib-psp` is **deferred to
Sprint 15**: its PSP platform ends a frame with `eglSwapBuffers`, so it cannot
render offscreen. Comparing it with an offscreen native run would compare a
frame that waits for a screen with one that does not. `bench.sh --adapter
raylib` prints `adapter=absent` with that reason.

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
| Layout | `target/psp/bench/`: `bench.h` (the scene interface), `scenes/b01_clear.c` … `b27_matmul.c`, `native/main.c`, `raylib/main.c` |
| Scene interface | `bench_setup()`, `bench_frame(int frame)`, `bench_frames()`; each scene also declares its expected draws and vertices, so the counter check has a reference |
| Selection | one PRX per adapter (not per benchmark); `host0:/bench/request.txt` carries `bench=B05`, read at start. Four scenes compile in, one runs |
| Thread | the whole benchmark runs in a thread created with **`PSP_THREAD_ATTR_VFPU`**, because B27 uses VFPU; GU calls from that thread are fine, and the main thread only creates and waits |
| Adapters | `native/` uses sceGu/sceGum directly; `raylib/` uses raylib-psp for the same visual work. Both are linked against the copies already installed in the shared SDK (`psp/lib/libraylib.a`, `psp/include/raylib.h`) |
| Frame loop | 200 frames (B27: 100). For GU scenes, `t0` before `sceGuStart`, `t1` after `sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE)` — the same window as Sprint 9 |
| B27's window | no GE work at all: the frame is the 100 000-matmul loop alone, and its result says `ge=none` rather than pretending a sync happened |
| Offscreen | no display, no swap: vsync would dominate the measurement, as in Phase 3 |
| Instrumentation | `INSTRUMENT=0` by default; `INSTRUMENT=1` adds the same `--wrap` counters as `gu-scene`. For raylib, the counters see calls the library makes to the GU symbols at link time; if a call is resolved inside the archive, the result says `counts=partial` |
| Device output | `host0:/bench/<bench>-<adapter>-frames.txt`, 5-field lines (`index elapsed_us draws vertices teximages`) — the format `capture --frame-times` already reads |
| Percentiles | host-side: `capture --frame-times` → `trace-analyzer frames`, which already reports p50/p99 and total draws. No second percentile implementation |
| Result file | `/home/psp/evidence/benchmarks/<date>/<bench>-<adapter>/run-N.txt`, written by the harness: the `frames` numbers plus the environment block. Results are evidence, not repository content |
| Environment block | `model` and `cfw` from `scripts/bench-env.sh` (one maintained file), `toolchain` from `psp-gcc --version`, `git_commit` from `git rev-parse --short HEAD`, `library` plus `raylib_version` parsed from `raylib.h` for that adapter, and `date` |
| Harness | `scripts/bench.sh --bench B05 --adapter native --runs 3` builds if needed, takes the lane lock, resets per run, writes the request file, loads, imports and analyses, then writes one result file per run; it refuses without the lock and without a git commit |
| Comparison | `scripts/bench.sh --compare B05` prints both adapters' p50 side by side and the ratio; it does **not** declare a winner |
| Missing adapter | a benchmark with no raylib scene prints `adapter=absent`, never a zero |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S14-01 | Harness and result format | host | M | S13-04 | **Done** | `scripts/bench.sh` runs one benchmark on one adapter three times, writes one result file per run with the full environment block, refuses without a lane lock or a git commit, and prints `adapter=absent` when the adapter has no scene |
| S14-02 | Native GU adapter, four benchmarks | psp | L | S14-01 | **Done** | One PRX runs any of B01/B05/B10/B27 by request file; counts match each scene's declared expectation; three runs per benchmark give p50 and spread, and B27 reports `ge=none` |
| S14-03 | raylib-psp adapter | psp | L | S14-02 | **Blocked → Sprint 15** | Deferred with the reason recorded: raylib requires a display and `EndDrawing` swaps. Sprint 15 owns the display-mode contract and the adapter |
| S14-04 | Groom Sprint 15 | psp | S | S14-03 | **Done** | Sprint 15 Ready: PSPGL, OSLib MODv2, openTRI adapters; equivalent-workload and best-native modes |

## Out of scope

- Declaring a library faster. Sprint 16 compares and explains; this sprint
  produces comparable numbers.
- Best-native implementations. Equivalent workload first.
- Display and vsync.
- Benchmarks beyond the four listed.

## Results

Measured 2026-12-04 — [`../measurements/2026-12-04-benchmarks-native.md`](../measurements/2026-12-04-benchmarks-native.md):

| Benchmark | p50 (3 runs) | p99 range | Counts per frame |
|---|---|---|---|
| B01 clear | 33 / 34 / 33 µs | 35–37 µs | **1 draw, 2 vertices** — gu implements clear as a draw |
| B05 64 sprites | 121 / 121 / 121 µs | 124–160 µs | 128 draws, 384 vertices, 0 textures |
| B10 100 triangles | 100 / 100 / 100 µs | 103–139 µs | 100 draws, 300 vertices, 0 textures |
| B27 100k transforms | 36 024 / 36 024 / 36 025 µs | 36 114–36 118 µs | none (`ge=none`) |

The counted run costs about +7 % on B05/B10; the plain runs are the benchmark.
The raylib adapter is absent with a recorded reason (display requirement) and
belongs to Sprint 15.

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
| VFPU without the thread attribute | B27 corrupts state invisibly | The benchmark thread is created with `PSP_THREAD_ATTR_VFPU`, the same rule as Sprint 13 | Resolved |
| raylib resolves GU calls inside its archive | Counter totals that miss library draws | The result says `counts=partial`; the comparison then rests on frame time, not counts | Resolved |
| Two scenes for one idea (`gu-scene` and a bench) | Numbers compared across instruments | Bench results name their scene; `gu-scene` stays the instrumented reference | Known |

## Definition of Done

- [x] Four benchmarks on the native adapter, three runs each plus a counted run.
- [x] Result files with complete environment blocks.
- [x] Measurement summary under `docs/measurements/` with provenance.
- [x] Sprint 15 ready, carrying the raylib adapter and the display-mode decision.

## Links

- Phase: [`phase-5.md`](phase-5.md)
- Previous sprint: [`sprint-13-vfpu-me-cache.md`](sprint-13-vfpu-me-cache.md)
- ADR-0015: [`../decisions/0015-vfpu-canonical-benchmark.md`](../decisions/0015-vfpu-canonical-benchmark.md)
