# Project Overview

> **Status:** Proposed · **Last updated:** 2026-11-25

## 1. Summary

PSP Performance Studio is a planned native development environment for PlayStation Portable homebrew. It connects to physical PSP hardware through PSPLink Next / USBHostFS Next and combines:

- live hardware telemetry;
- Allegrex CPU profiling and symbolization;
- Graphics Engine analysis and frame debugging;
- memory, VFPU, Media Engine and cache insight where the hardware exposes it;
- USB bandwidth, latency and queue diagnostics;
- continuous flight recording with replay;
- reproducible cross-library benchmarks.

A single platform-independent C++20 **PSP Studio Core** performs measurement, recording and analysis. Native front ends and command-line tools consume that core. The core must never depend on a GUI, so the same engine works in the desktop application, in scripts and in CI.

The architecture follows TMOG's separation of the measurement engine from the presentation layer. That split lets work on USBHostFS, PSPSDK instrumentation and graphics-library benchmarking start before the Windows UI exists.

## 2. The problem

PSP homebrew development today is split across tools that do not share a timeline or a data format:

- a console and remote shell for logs and file transfer;
- separate USB throughput checks;
- ad-hoc frame counters inside the application;
- manual measurements that are hard to reproduce;
- profiler output that cannot be correlated with graphics or USB activity.

The result is that a frame-rate drop can cost hours to explain because CPU, GE, memory and USB evidence live in different places and different clocks. There is no standard way to compare two graphics libraries on the same hardware, and no way to go back in time after an intermittent stall.

## 3. Product definition

| Part | Runs on | Responsibility |
|---|---|---|
| **PSP Studio Core** | Host | Measurement engine, protocol, recording, replay, analysis, benchmarking. No GUI dependency. |
| **Desktop application** | Host | Native UI: overview, CPU, GE, VFPU, ME, memory, cache, USB, modules, frame debugger, recorder, benchmarks, console, remote screen. |
| **CLI tools** | Host | `psp-studio-cli`, `usbmark`, `trace-analyzer`; headless capture, conversion, validation and CI. |
| **Target agent** | PSP | Minimal instrumentation agent loaded through PSPLink Next: collection, timestamping, bounded buffering, crash flush. |
| **Simulator / replay source** | Host | Synthetic and recorded data sources so the core and UI can be developed without hardware. Synthetic data is always labelled. |

## 4. Scope

### In scope

- Physical PSP hardware: one PSP-1000/2000/3000 model and one CFW/HEN baseline in v1, expanded after proof.
- Homebrew built with PSPSDK, including applications using raylib-psp, raw GU, or other PSPSDK-based libraries.
- Host capture, long-running flight recording, replay and offline analysis.
- Cross-library benchmark harness and regression comparison.
- Windows as the first production front end; portability of the core from day one.
- PS Vita as a second target backend after v1, using the same core, protocol and trace container.
- Headless CLI and CI operation.

**V1 boundary:** Windows-only production UI; PSP only; one supported PSP model and CFW/HEN baseline; one workload family first; no live Remote Screen (recorded frames only), no PS Vita implementation and no Linux/macOS production front end. The plugin API exists on the host; the Win32 shell does not consume it yet. Vita toolchains and abstractions are prepared in Sprint 0; full Vita support is Phase 9. See [`delivery-model.md`](delivery-model.md) and [ADR-0006](decisions/0006-dual-target-and-toolchains.md).

### Out of scope for v1

- Emulator-based profiling as a substitute for hardware measurement. Replay and synthetic sources exist for development, but they are not sold as hardware results.
- Reverse engineering or profiling arbitrary retail games without cooperation from the application. Kernel-level interception of unmodified commercial binaries is not a v1 goal; see [`open-questions.md`](open-questions.md).
- A general-purpose debugger, disassembler or game engine.
- A store, launcher, packaging tool or save manager.
- Network services, accounts or cloud synchronization.
- Replacing the PSPLink shell; the console view integrates with it rather than reimplementing it.
- Linux/macOS production front ends, live Remote Screen and the Win32 plugin surface; these are Phase 7.
- Multi-model and multi-firmware support beyond the single validated v1 baseline.

## 5. Audiences and use cases

| Audience | What they need |
|---|---|
| Homebrew developers | See why a frame is slow, without adding temporary counters to the application. |
| Graphics and engine authors (for example raylib-psp) | Compare draw-call cost, state changes and GPU synchronization against a baseline. |
| PSPSDK and runtime contributors | Measure the effect of SDK changes on real applications. |
| Library benchmark maintainers (PSP-GPLab and similar) | Run the same scene across libraries and compare statistically. |
| CI maintainers | Run headless captures and benchmark gates without a human at the keyboard. |
| New contributors | Understand the PSP performance model from one connected tool. |

Primary scenarios:

1. **Explain a stall.** Attach to a running homebrew application, reproduce a frame-time spike, and inspect the aligned CPU/GE/USB timeline around it.
2. **Compare libraries.** Run one benchmark scene against two graphics libraries on the same device and produce a reproducible comparison.
3. **Catch a regression.** Run a benchmark in CI, compare against the stored baseline, and preserve the trace when a threshold is crossed.
4. **Investigate a crash.** Keep a rolling recording and preserve the final seconds when the application faults.

## 6. Ecosystem

PSP Performance Studio is one of six related projects. *raylib-psp* is the graphics and game-development library; its local checkout is `/home/psp/raylib-psp` (sibling `../raylib-psp`). The later master plan splits PSPLink Next and USBHostFS Next into separate transport projects; see [`ecosystem.md`](ecosystem.md).

| Project | Responsibility |
|---|---|
| **PSPSDK** | Modernized SDK and hardware access. |
| **raylib-psp** | High-performance graphics and game development. |
| **PSPLink Next** | USB communication and remote debugging, including USBHostFS Next. |
| **PSPProfiler** | On-device performance instrumentation. |
| **PSP-GPLab** | Graphics and hardware benchmarks. |
| **PSP Performance Studio** | Unified desktop development environment. |

Boundaries that matter:

- PSPLink Next owns the USB transport and the device-side loader. Studio owns the measurement protocol that runs over it.
- PSPProfiler and Studio should converge on one target-side instrumentation model rather than maintaining two agents; the exact split is an open question.
- PSP-GPLab provides benchmark scenes and reference workloads; Studio provides the harness, capture and comparison.
- raylib-psp and PSPSDK are measurement subjects and integration targets, not dependencies of the core.

The mature aim goes beyond Studio: instrumented PSPSDK, high-performance raylib-psp, modern transport, PSPProfiler and PSP-GPLab form an ecosystem whose output is measured, reproducible optimization. Studio is the desktop front end for that loop. The program-level workstreams, master repository layout and roadmap are in [`ecosystem.md`](ecosystem.md); the graphics research backlog is in [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md).

## 7. Platforms and constraints

| Area | Constraint | Consequence |
|---|---|---|
| PSP main memory | 32 MB DDR SDRAM on PSP-1000; 64 MB on PSP-2000/3000 (the Slim models double NAND and SDRAM). On the 32 MB model the kernel reserves 4 MB main RAM plus 4 MB volatile, leaving about 24 MB for user programs. | The target agent must be small and bounded; history lives on the host. Confirm the 64 MB pool split per firmware in Phase 0. |
| PSP graphics memory | The GE owns a 2 MB eDRAM pool (framebuffer, z-buffer, textures), size readable through `sceGeEdramGetSize`. A separate Media Engine pool is claimed in the design memo but is **unverified**; no API exposes it. | "VRAM" must name which pool is meant; a second pool is not reported until it is verified. |
| Allegrex CPU | MIPS32 4K-derived, 33–333 MHz, 7-stage pipeline, 32 KB L1 (16 KB instruction + 16 KB data), 16 KB scratchpad. A second Allegrex without the VFPU drives the Media Engine. A profiler register block at `0xBC400000` was reported; measured 2026-11-29 it faults at user privilege and reads zero at kernel, so it is dead ([ADR-0018](decisions/0018-sampling-requires-kernel.md)). | CPU, cache and hotpath metrics may require sampling, instrumentation or idle accounting; ME metrics need a cooperating ME component. |
| USB | One shared link carrying console, file transfer, telemetry, bulk traces and optionally Remote Screen video. | The link needs a bandwidth budget and priority classes; see [ADR-0005](decisions/0005-usb-link-qos.md). |
| Firmware | PSPLink historically requires custom firmware or a HEN environment. | The supported firmware/CFW matrix is a product constraint, not an implementation detail. |
| Measurement overhead | Instrumentation changes the thing being measured. | Every metric carries provenance, overhead and fidelity; see [ADR-0004](decisions/0004-measurement-provenance.md). |
| Host OS | Windows first; Linux and macOS later. | The core stays portable; UI work is deliberately sequenced after the headless engine. |

Hardware facts and their sources are catalogued in [`references.md`](references.md); they remain subject to on-device verification in Phase 0.

## 8. Current state

The repository is in **Sprint 0 implementation**:

- headless CMake skeleton and `psp-studio-cli --version`;
- one doctest test under CTest;
- GitHub Actions for host build/test and strict docs;
- PSP and Vita cross-configure/build for the core;
- no measurement, transport, recorder, target-agent or UI implementation;
- no packaged application.

Git is initialized, and the documentation is committed.

What exists is this documentation set, the original design memo, the reconstructed discussion export and the documentation site. The product phases in [`phases.md`](phases.md) all have status **Not started**. The current phase, active sprint and blockers are in [`status.md`](status.md); the relationship between program, phase and sprint planning is in [`delivery-model.md`](delivery-model.md).

## 9. Definition of success

The project succeeds when a developer can connect a PSP, capture a real workload, explain a performance problem from one aligned timeline, and prove that a change helped — repeatably, on another machine and in CI. The measurable criteria are in [`vision.md`](vision.md), the phase gates in [`phases.md`](phases.md), and the delivery relationship in [`delivery-model.md`](delivery-model.md).

## 10. Related documents

- [`vision.md`](vision.md) — outcomes and principles.
- [`ecosystem.md`](ecosystem.md) — mature ecosystem aim, workstreams and program roadmap.
- [`delivery-model.md`](delivery-model.md) — how program, phases and sprints relate.
- [`status.md`](status.md) — current phase, active sprint and blockers.
- [`phases.md`](phases.md) — planned sequence and exit criteria.
- [`architecture.md`](architecture.md) — system decomposition.
- [`risks.md`](risks.md) — what could invalidate the plan.
- [`open-questions.md`](open-questions.md) — decisions still owed.
- [`glossary.md`](glossary.md) — terminology.
- [`references.md`](references.md) — external hardware sources and verified facts.
- [`checkouts.md`](checkouts.md) — verified upstream repositories.
- [`analysis/README.md`](analysis/README.md) — reference implementation study plan.
- [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md) — graphics library research and benchmark backlog.
- [`sprints/README.md`](sprints/README.md) — sprint process and phase-to-sprint map.
- [`measurements/README.md`](measurements/README.md) — measured evidence policy.
