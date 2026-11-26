# Ecosystem and Mature Product Aim

> **Status:** Proposed · **Last updated:** 2026-11-25
> **Source:** `psp-development-chat.md` (reconstructed internal discussion; historical claims and links are discussion material, not newly verified results)

## 1. The aim

Build a modern PSP development ecosystem, not only a profiler:

- an optimized **PSPSDK** with usable instrumentation;
- a feature-rich, high-performance **raylib-psp**;
- a modern **PSPLink Next / USBHostFS Next** transport;
- a low-overhead **PSPProfiler** on the device;
- a reproducible **PSP-GPLab** for cross-library graphics research;
- a native **PSP Performance Studio** that ties measurement, analysis, recording and benchmarking together.

The working loop is: **measure → analyze → optimize → validate → repeat on physical hardware**.

Studio is the visible front end. The mature product is the ecosystem that makes the loop fast enough to use every day.

The mature point is one workflow that combines TMOG-style monitoring, Tracy-style profiling, RenderDoc-style frame debugging, PSPLink remote development, GPLab reproducible benchmarks and raylib-psp accessible performance, adapted to PSP hardware.

## 2. What mature looks like

A developer can:

1. launch a workload on a physical PSP through PSPLink;
2. capture frame times, CPU/GE/VFPU/memory/USB data and GE commands at low overhead;
3. see the evidence on one aligned timeline, including a flight recording of the moments before a stall;
4. identify the bottleneck and the responsible code;
5. change the SDK, raylib-psp or the application;
6. run an equivalent benchmark against other libraries under a recorded environment;
7. prove the improvement on hardware and store the baseline;
8. keep the improvement from regressing in CI.

The ecosystem also produces a **verified optimization catalog**: techniques such as VFPU raymath, GE skinning, batching, persistent meshes, CLUT textures, VRAM residency, asynchronous streaming and CPU/GE overlap, each measured rather than assumed.

## 3. Projects

The original memo grouped the initiative into six projects. The later master plan splits the transport into PSPLink Next and USBHostFS Next. For planning, treat USBHostFS Next as a transport subproject.

| Project | Role |
|---|---|
| **PSPSDK** | Hardware access, system libraries and instrumentation hooks |
| **[raylib-psp](raylib-psp.md)** | High-performance 2D/3D and game development; local checkout at `/home/psp/raylib-psp`; promise and acceptance criteria in [`raylib-psp.md`](raylib-psp.md) |
| **PSPLink Next** | Remote execution, debugging and communication |
| **USBHostFS Next** | USB transport and host filesystem subproject |
| **PSPProfiler** | Low-overhead on-device instrumentation SDK |
| **PSP-GPLab** | Graphics and hardware benchmark laboratory |
| **PSP Performance Studio** | Native desktop environment for analysis, recording and comparison |

## 4. Workstreams

| # | Workstream | Deliverable |
|---|---|---|
| 1 | Research and repository consolidation | Pinned, buildable, audited research workspace |
| 2 | USBHostFS and PSPLink modernization | Measured, reliable communication infrastructure |
| 3 | PSPProfiler | Measured low-overhead instrumentation SDK |
| 4 | PSPSDK instrumentation and optimization | Instrumented GU/GUM and a usable GE decoder |
| 5 | PSP Graphics Performance Lab | Equivalent-workload adapters and reproducible comparisons |
| 6 | Rendering hotpath research | Documented, verified optimization catalog |
| 7 | PSP Performance Studio | Native desktop environment over the shared core |
| 8 | raylib-psp evolution | Faster rlgl, raymath, textures, shapes, models, text, audio and core; promise in [`raylib-psp.md`](raylib-psp.md) |

The graphics research plan — libraries, benchmarks B01–B30 and experiments EXP001–EXP020 — is in [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md).

## 5. Master repository structure

The consolidated structure at program, Studio, Sprint 0 and sibling levels is in [`repository-structure.md`](repository-structure.md). The discussion proposed a multi-repository workspace. Paths are conceptual; the current repository is `psp-performance-studio`, and raylib-psp is checked out at `/home/psp/raylib-psp`.

```text
PSP-Development/
├── pspsdk/
├── raylib-psp/                 # local: /home/psp/raylib-psp
├── psplink-next/
│   ├── psplink/
│   ├── usbhostfs/
│   ├── host-transport/
│   └── protocol/
├── pspprofiler/
│   ├── runtime/
│   ├── instrumentation/
│   ├── hardware-counters/
│   └── transport/
├── psp-graphics-lab/
│   ├── adapters/
│   ├── benchmarks/
│   ├── usbmark/
│   ├── experiments/
│   ├── assets/
│   └── results/
├── psp-performance-studio/
│   ├── core/
│   ├── platform/
│   ├── widgets/
│   ├── profiler/
│   ├── debugger/
│   ├── recorder/
│   └── benchmarks/
├── research/
│   ├── graphics-libraries/
│   ├── game-engines/
│   ├── emulators/
│   ├── firmware/
│   ├── usb/
│   └── profiling-tools/
├── toolchains/
├── hardware-tests/
├── documentation/
└── automation/
```

## 6. Program roadmap and Studio phases

The discussion's execution roadmap is program-level. The maintained [`phases.md`](phases.md) is the **Studio workstream**, so the two are related but not one-to-one.

| Program phase | Focus | Primary project | Studio relation |
|---|---|---|---|
| 0 | Research and consolidation | Research workspace | Studio Phase 0 |
| 1 | USB performance baseline | PSP-GPLab / PSPLink | Studio Phase 0 (Sprint 1) |
| 2 | PSPLink communication infrastructure | PSPLink Next | Studio Phase 0–1 |
| 3 | PSPProfiler MVP | PSPProfiler | Studio Phase 1 |
| 4 | Performance Studio MVP | Studio | Thin diagnostic spike; full Studio UI v1 is Phase 6 (see [`delivery-model.md`](delivery-model.md)) |
| 5 | SDK instrumentation | PSPSDK | Studio Phase 2–4 |
| 6 | Graphics benchmark foundation | PSP-GPLab | Studio Phase 3 and Phase 5 |
| 7 | Advanced transport | PSPLink / USBHostFS | Studio Phase 1 and Phase 5 |
| 8 | Advanced profiling | PSPProfiler / Studio | Studio Phase 2–3 |
| 9 | GE frame analysis | Studio / PSP-GPLab | Studio Phase 3 |
| 10 | Cross-library research | PSP-GPLab | Studio Phase 5 |
| 11 | SDK and raylib-psp optimization | PSPSDK / raylib-psp | Studio Phase 8 |
| 12 | Game engine expansion | raylib-psp | Studio Phase 8 |
| 13 | Production ecosystem | All projects | Release and hardening |

The discrepancy at program phase 4 is definitional: “Studio MVP” there means a thin diagnostic spike, while Studio UI v1 is Phase 6. See [`delivery-model.md`](delivery-model.md) for the definitions and the authority order between the two plans.

## 7. First end-to-end milestone

The maintained order proves the data path headlessly before the production UI. See [`delivery-model.md`](delivery-model.md) for the rationale.

1. Launch BunnyMark or a native GU benchmark on a physical PSP via PSPLink.
2. Collect frame times, draws, vertices and GE waits.
3. Stream binary telemetry over USBHostFS.
4. Decode it in the native C++20 core.
5. Record the session, reopen it and produce a headless CLI summary.
6. Run equivalent workloads in GU, raylib-psp and OSLib.
7. Compare and identify an optimization opportunity.
8. Implement it and demonstrate the improvement on hardware.
9. Show the same evidence in the native Direct2D UI when Studio UI v1 lands.

This milestone exercises the whole ecosystem: SDK, raylib-psp, transport, profiler, graphics lab and Studio.

## 8. Engineering principles

- Measurement first; no performance claim without evidence.
- Real hardware for performance; emulators for functional checks.
- Reproducibility: pinned commits, toolchain, clocks, assets and environment.
- Low overhead; the observer must not become the bottleneck.
- Modularity and compatibility with the existing PSP ecosystem.
- Hardware awareness: VFPU, GE, eDRAM, scratchpad, cache, DMA and the shared USB link.
- Licensing and provenance for every third-party technique or code fragment.
- Correctness and visual equivalence before speed.
- Regression testing; a technique is not adopted until it is guarded.

## 9. What “mature” means

- A reproducible end-to-end capture and analysis loop on at least one supported device.
- An instrumented SDK and a low-overhead profiler that applications can ship with.
- A graphics lab that compares at least five implementations under equivalent workloads.
- A verified optimization catalog with measured, documented techniques.
- The raylib-psp promise is met: API simplicity, measured subsystem improvements and regression baselines.
- A native Windows UI with parity to the CLI, accessibility and high-DPI support.
- Stable transport with explicit QoS, drop reporting and reconnection.
- A CI path for analysis and benchmark gates, with or without hardware.

## 10. Boundaries

- The ecosystem does not promise identical support for every PSP model and firmware at once.
- It does not treat emulator behavior as hardware evidence.
- It does not combine every library; it studies and proves techniques selectively.
- It does not replace PSPSDK, PSPLink, raylib-psp or PSP-GPLab; it connects them.

## 11. Links

- [`vision.md`](vision.md) — product vision and principles.
- [`project-overview.md`](project-overview.md) — scope and audiences.
- [`delivery-model.md`](delivery-model.md) — program/phase/sprint relationship and implementation order.
- [`status.md`](status.md) — current phase and blockers.
- [`phases.md`](phases.md) — Studio delivery phases.
- [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md) — graphics research backlog.
- [`raylib-psp.md`](raylib-psp.md) — raylib-psp promise, subsystem commitments and acceptance criteria.
- [`checkouts.md`](checkouts.md) — verified repositories.
- [`sprints/README.md`](sprints/README.md) — Studio sprint process.
