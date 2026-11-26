# raylib-psp Promise

> **Status:** Proposed · **Last updated:** 2026-11-26
> **Checkout:** `/home/psp/raylib-psp` (sibling `../raylib-psp`)

raylib-psp is the high-performance, accessible graphics and game-development library of the PSP ecosystem. This page states what it promises, how those promises are proven, and what it refuses to do.

## 1. The promise

raylib-psp should:

- keep **raylib's API simplicity and portability** for ordinary game code;
- push the PSP hardware — GE, VFPU, eDRAM, scratchpad, cache and DMA — without exposing every hardware detail to the caller;
- be **feature-rich for 2D and 3D**: rlgl, raymath, textures, shapes, models, text, audio and core;
- grow after the graphics foundation into tilemaps, physics, scenes, skeletal animation, particles and asset streaming;
- be **measurable**: profiling hooks, benchmarkable scenes and documented improvements;
- preserve compatibility: no gratuitous API breaks, and existing raylib examples should keep working;
- be **honest**: no performance claim without before/after evidence on physical hardware.

The local checkout is `/home/psp/raylib-psp`. The discussion also calls it raylib4PSP.

## 2. Subsystem commitments

| Subsystem | Promise | Reference candidates | Evidence |
|---|---|---|---|
| **rlgl** | Native GE rendering, batching, display-list reuse and state tracking | PSPGL, openTRI, libGU | Draw calls, GE commands, state changes, frame time |
| **raymath** | VFPU vectors, matrices and quaternions | pspla, openTRI VMath | Scalar→VFPU speedup, 4×4 throughput |
| **rtextures** | Swizzling, CLUT4/CLUT8, VRAM residency | OSLib, openTRI, DaedalusX64 | Upload time, memory footprint, texture cache behaviour |
| **rshapes** | Native sprites and primitives | OSLib, gLib2D, ya2d | Draw overhead, fill rate, batching |
| **rmodels** | Persistent meshes, indexing, hardware skinning | AMGLib, M3D, Star Fox 64 | Vertex copies, draw calls, skinning cost |
| **rtext** | Glyph caching and batched text | intraFont | Glyph processing, draw overhead |
| **raudio** | Audio and potential Media Engine offload | DaedalusX64, Media Engine | CPU cost, latency, memory |
| **rcore** | Scheduling, synchronization and frame pacing | PSPSDK, PSPLink | Overhead, wait time, stability |
| **Post-foundation features** | Tilemaps, physics, scenes, animation, particles, streaming | PSP-Forge, Tilengine, Box3D-PSP | Feature correctness and measured cost |

The reference library matrix, B01–B30 benchmark suite and EXP001–EXP020 experiments are in [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md).

## 3. How the promise is proven

1. **Reference study** — read the implementation at a pinned commit and record the technique.
2. **Adapter** — build the equivalent workload in native GU, raylib-psp, PSPGL, OSLib or openTRI.
3. **Benchmark** — run the B01–B30 subset on hardware with a recorded environment.
4. **Experiment** — isolate one technique (EXP001–EXP020), change only that variable.
5. **Correctness check** — the output matches the baseline visually and functionally.
6. **Before/after** — measure frame distribution, memory and synchronization cost.
7. **Regression baseline** — keep the result guarded in CI.
8. **Document** — add the verified technique to the optimization catalog or record why it was rejected.

Phase mapping:

| Stage | Phase |
|---|---|
| Reference study and pinned checkouts | Phase 0 |
| Native GU and raylib-psp adapter stubs | Phase 0–1 |
| Full adapter set and B01–B30 subset | Phase 5 |
| Shipped raylib-psp improvements | Phase 8 |

## 4. What raylib-psp will not do

- It will not become a different API or abandon raylib portability.
- It will not merge every graphics library into one codebase.
- It will not claim an emulator speedup as a hardware result.
- It will not trade correctness or visual equivalence for speed.
- It will not hide a high-cost mode; overhead is documented and opt-in.
- It will not make PSP-specific code mandatory for portable raylib code.

## 5. Acceptance criteria

- Existing raylib examples still build and run, or every break is documented with a migration note.
- Every subsystem improvement has a before/after measurement on hardware and a correctness check.
- The benchmark environment is recorded: device, firmware, clocks, storage, build flags and checkout commit.
- The improvement has a regression baseline in CI.
- The verified technique is in the optimization catalog; rejected techniques are recorded with the reason.
- The local `/home/psp/raylib-psp` revision is pinned in benchmark manifests.

## 6. Relationship to the ecosystem

- **PSPSDK** provides the instrumented GU/GUM layer and hardware access.
- **PSP-GPLab** owns the adapters, equivalent workloads, B01–B30 and the optimization catalog.
- **Studio** provides the capture, timeline, comparison and regression evidence.
- **raylib-psp** is both a measurement subject and the library that makes the verified techniques usable by game developers.

## 7. Links

- [`ecosystem.md`](ecosystem.md) — program aim and workstreams.
- [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md) — library matrix, benchmarks and experiments.
- [`phases.md`](phases.md) — Phase 5 and Phase 8.
- [`specs/benchmarking.md`](specs/benchmarking.md) — reproducibility contract.
- [`checkouts.md`](checkouts.md) — local and upstream checkouts.
