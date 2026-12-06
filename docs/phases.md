# Phases

> **Status:** Proposed · **Last updated:** 2026-11-25

**Phase 0 is in progress**; Phases 1–9 are not started. The repository has the Sprint 0 headless skeleton; measurement features are not implemented.

The model that relates the program roadmap, these Studio phases and the sprints is in [`delivery-model.md`](delivery-model.md). Sprint-level planning is in [`sprints/README.md`](sprints/README.md). Phase 0 is broken into [Sprint 0 — Kickoff](sprints/sprint-00-kickoff.md), [Sprint 1 — USB baseline](sprints/sprint-01-usb-baseline.md) and [Sprint 2 — Protocol and trace v0](sprints/sprint-02-protocol-trace-v0.md).

These phases cover the **Studio workstream**. The broader program-level aim and the ecosystem roadmap spanning PSPSDK, raylib-psp, PSPLink, PSPProfiler and PSP-GPLab are in [`ecosystem.md`](ecosystem.md).

The architecture is designed for **two target backends**: PSP is the v1 reference target; PS Vita is planned as Phase 9 after a feasibility spike. The core stays device-agnostic, device-specific code lives in `target/psp/` and `target/vita/`, and the protocol carries a device type. See [ADR-0006](decisions/0006-dual-target-and-toolchains.md).

This plan sequences the work so that measurement truth comes first, the headless engine comes before any UI, and the Windows interface ships only when it can be a pure consumer of a proven core.

## Phase map

```text
Phase 0  Research and foundations
   │
   ▼
Phase 1  Transport and telemetry
   │
   ▼
Phase 2  SDK instrumentation and CPU
   │
   ▼
Phase 3  GE analyzer and frame timeline
   │
   ▼
Phase 4  Memory, VFPU, Media Engine, cache
   │
   ▼
Phase 5  Graphics lab and benchmarks
   │
   ▼
Phase 6  UI v1 (model and reference front end)
   │
   ▼
Phase 7  Platforms and extensions
   │
   ▼
Phase 8  Optimization and ecosystem evolution
   │
   ▼
Phase 9  PS Vita target backend
```

Phases are sequential gates, not calendar promises. A phase may run some work in parallel with the previous one only when the dependency is genuinely absent; the exit criteria still gate the milestone.

## Summary

| Phase | Name | Primary outcome | Status |
|---|---|---|---|
| 0 | Research and foundations | Repos pinned, measured USB baseline, protocol/trace v0, headless synthetic pipeline | **Done** |
| 1 | Transport and telemetry | PSPLink/USBHostFS prototype, live capture, recorder, replay, crash preservation | **Done** |
| 2 | SDK instrumentation and CPU | GU/GUM hooks, hotpaths, symbols, code-size view | **Done** |
| 3 | GE analyzer and frame timeline | Draw-call and synchronization analysis on one timeline | **Done** |
| 4 | Memory, VFPU, Media Engine, cache | Subsystem views with honest provenance | **Done** |
| 5 | Graphics lab and benchmarks | Reproducible cross-library comparison and regression gates | **Done** |
| 6 | UI v1 (model and reference front end) | Toolkit-free model, parity harness and Qt reference front end; Win32 shell moved to Phase 7 | **Done** |
| 7 | Platforms and extensions | Win32 production shell, Linux/macOS front ends, plugin API, remote execution | **Closed — conditional** |
| 8 | Optimization and ecosystem evolution | Verified techniques shipped into PSPSDK and raylib-psp | **Closed — conditional** |
| 9 | PS Vita target backend | Vita capture, analysis and device-aware UI without forking the core | **Next — sprints written** |

---

## Phase 0 — Research and foundations

**Goal:** prove what the hardware and link can deliver, and consolidate the reference workspace, before promising features.

**Deliverables**

- CMake workspace with a headless core target and a CLI target; no GUI dependencies.
- Core skeleton: metric identity, provenance, time types, bounded ring buffer, error model.
- Pinned research workspace: checkouts, commit hashes, licenses and build status in [`checkouts.md`](checkouts.md).
- Shared toolchain root: `/home/psp/toolchains/pspdev` and `/home/psp/toolchains/vitasdk`, with one SDK per shell and per-target CMake toolchain files.
- Hardware matrix for both PSPs and the Vita, including PSPLink ports, clocks, RAM and the low-memory profile in [`hardware.md`](hardware.md).
- Device type in the session protocol, so the host can distinguish PSP and Vita from the first capture.
- PSPLink Next / USBHostFS audit: capabilities, channels, transfer limits and known Windows/Linux quirks.
- Graphics-lab skeleton with at least native GU and raylib-psp adapter stubs.
- `usbmark` harness and a written throughput/latency baseline for at least one PSP model.
- Protocol v0 draft implemented as encode/decode with round-trip tests.
- Trace container v0 with a reference writer and reader.
- Simulator/replay source producing labelled synthetic data.
- Headless CLI capture → record → replay proof using the simulator.
- CI job that builds and tests the headless core.

**Exit criteria**

- A repeatable USB throughput and latency measurement exists, including packet sizes and sustained rates.
- A headless build and test run succeeds on the CI host.
- Protocol and trace drafts are reviewed and frozen as v0.
- A synthetic trace can be captured and replayed through the CLI with identical summaries.
- Overhead budgets are measured, not guessed.
- The supported PSP model/firmware matrix is known, including whether PSPLink works on each candidate.
- The checkout matrix is complete and pinned.
- Both toolchains are verified by `scripts/check-toolchains.sh`, and a trivial target configures with each CMake toolchain file.
- Both PSPs are accessible over their PSPLink ports, and the low-memory PSP-1000 profile is recorded.
- The session protocol carries a device type and target-scoped metric identity.

**Primary risks:** hardware availability; firmware/CFW restrictions; USB throughput lower than expected.

---

## Phase 1 — Transport and telemetry

**Goal:** make a real workload capture that can be trusted, recorded and replayed over the actual PSP link.

**Deliverables**

- PSPLink Next / USBHostFS transport prototype with priority classes, credits, reconnection and drop reporting.
- Target agent that handshakes, advertises capabilities, streams telemetry and reports drops.
- Host telemetry pipeline: decode, time alignment, quality gate, bounded queues.
- Recorder writing immutable trace files with crash-safe finalization.
- Rolling host buffer with configurable window and threshold triggers.
- Device-side safety ring buffer and crash flush path.
- `trace-analyzer` for summaries, export and validation.
- Replay path that feeds the same core from a recording.
- Recorder coverage of the memo's investigation targets; targets without a validated metric are labelled, not faked.

**Exit criteria**

- A 30-minute capture runs with zero unexplained sample loss at the agreed rate.
- Replaying a trace produces identical summaries and rankings.
- A forced application fault preserves the final buffered seconds.
- Every stream reports rate and drops; no silent gaps.
- Link loss and reconnect are handled without corrupting the recording.
- Every memo investigation target is either demonstrated or explicitly marked unsupported.
- **M1:** one real workload is captured and replayed headlessly through the CLI.
- The native GU and raylib-psp graphics-lab adapters are running in parallel, even if their full benchmark suite is not.

**Primary risks:** target crash handler cannot flush in time; USB contention; target memory pressure; transport fork divergence.

---

## Phase 2 — SDK instrumentation and CPU

**Goal:** instrument the SDK and explain where Allegrex time goes.

**Deliverables**

- Optional GU/GUM instrumentation behind a compile flag: draws, vertices, commands, redundant commands, list sizes, texture switches, matrix uploads, cache writeback and waits.
- Sampling and/or instrumentation mode with an explicit choice recorded in an ADR.
- Symbolization pipeline for ELF/DWARF, including PRX load addresses, NID/stub mappings and build matching.
- Function hotpaths, caller/callee aggregation and per-thread view.
- Code-size and I-cache footprint view derived from the ELF.
- Probe of the reported profiler block at `0xBC400000`; record whether it is usable and at what privilege.
- Overhead measurement for each mode on representative workloads.
- Comparison view against benchmark baselines.

**Exit criteria**

- SDK counters produce the same draw/vertex/command picture as a known workload.
- Hotpath rankings are stable across repeated runs.
- Symbols resolve across the application and its loaded modules, with an explicit "unknown" bucket.
- Measured overhead is within the documented budget, or the mode is clearly marked as high-cost.
- Results are validated against a known synthetic workload with a predictable profile.
- The profiler-block verdict is recorded, even if the answer is "unavailable".

**Primary risks:** instrumentation distorts timing; no usable profiler block; sampling skid; symbol/build mismatch.

---

## Phase 3 — GE analyzer and frame timeline

**Goal:** connect graphics behaviour to the frame.

**Deliverables**

- GE counters: draw calls, primitives, state changes, synchronization waits, frame time.
- Triggered GE list capture with a bounded frame window.
- Frame timeline combining CPU, GE and USB events on one cursor.
- Stall classification: CPU-bound, GE-bound, synchronization, upload, USB.
- Capture-size estimates and enforcement against the USB budget.

**Exit criteria**

- A capture of N frames completes within the measured bandwidth budget.
- CPU/GE/USB correlation meets the provisional alignment target.
- A synthetic stall with a known cause is classified correctly.
- Full-speed capture is opt-in and never silently starves control traffic.

**Primary risks:** GE trace volume exceeds the link; interception scope; synchronization attribution.

---

## Phase 4 — Memory, VFPU, Media Engine, cache

**Goal:** cover the remaining subsystems without inventing measurements.

**Deliverables**

- Memory map view: main RAM pools, the separate GE and Media Engine eDRAM pools, allocations, fragmentation.
- Allocation tracking through SDK/interposed allocators where available.
- VFPU workload and instruction-mix view, with method and overhead documented.
- Media Engine workload/communication view where a cooperating ME-side component exists.
- Cache view that honestly reports "unavailable" unless a validated method exists.

**Exit criteria**

- Every metric in these views has an entry in [`specs/measurement-methods.md`](specs/measurement-methods.md).
- No gauge displays a number whose provenance is unknown.
- The memory map distinguishes main RAM, GE eDRAM and ME eDRAM, and identifies reserved/volatile regions.
- Unsupported metrics are disabled with an explanation, not faked.

**Primary risks:** profiler block unverified; cache counters unavailable; ME instrumentation requires code on the coprocessor; allocation interposition coverage.

---

## Phase 5 — Graphics lab and benchmarks

**Goal:** turn measurements into reproducible cross-library evidence.

The harness and the first two adapters (native GU and raylib-psp) start in Phase 1 as a parallel track. Phase 5 completes the suite.

**Deliverables**

- Benchmark harness implementing [`specs/benchmarking.md`](specs/benchmarking.md).
- Adapters for native GU/GUM, raylib-psp, PSPGL, OSLib MODv2 and openTRI.
- B01–B30 subset from [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md), with equivalent-workload and best-native modes.
- Fixed reference scenes, environment capture and artifact bundle.
- Cross-library comparison and the first verified optimization catalog entries.
- Evidence for the raylib-psp promise acceptance criteria in [`raylib-psp.md`](raylib-psp.md).
- Baseline storage and regression gates with configurable thresholds.
- Self-hosted hardware runner job and host-side replay jobs.
- Automatic recording preservation when a threshold is crossed.

**Exit criteria**

- The same benchmark on the same device/firmware reproduces within the provisional tolerance.
- A deliberately introduced regression is detected by the gate.
- A cross-library comparison explains a difference with GE/CPU evidence, not only a number.
- Every result names device, firmware, clocks, storage, build and symbol hashes.
- CI can run the analysis path without hardware using replayed traces.

**Primary risks:** environmental variance; storage/clock differences; benchmark fairness between libraries.

---

## Phase 6 — UI v1 (model and reference front end)

**Goal:** ship the front end as a pure consumer of the core, with the production
Win32 shell scheduled in Phase 7 per [ADR-0020](decisions/0020-ui-order-model-first.md).

**Deliverables**

- Toolkit-free presentation model and CLI parity harness in the core.
- Instrument widgets as geometry and text, rendered deterministically.
- Qt 6 reference shell with the v1 views; Win32 + Direct2D + DirectWrite shell
  with DirectComposition moves to Phase 7.
- Navigation rail and the v1 views defined in [`project-overview.md`](project-overview.md), fed by core snapshots. Remote Screen and the plugin surface are Phase 7.
- Reusable instrument widgets: LED meters, dot-matrix readouts, oscilloscope graphs, memory map, timeline.
- Recorder controls, threshold triggers, replay transport and trace browser.
- Theme system with the documented palette and non-color status encoding.
- Keyboard navigation and accessible names on the reference front end; the
  Windows UI Automation baseline travels with the Win32 shell.

**Exit criteria**

- No view computes its own measurement or statistics; all data comes from the core.
- CLI/UI parity holds for every measurement.
- High-DPI scaling works at 100–200%.
- Keyboard-only operation covers all primary tasks.
- Unavailable, estimated, synthetic and stale states are visually and textually distinct.

**Primary risks:** custom-widget accessibility cost; UI scope; Direct2D text/graph performance under high update rates.

---

## Phase 7 — Platforms and extensions

**Goal:** broaden without forking the engine.

**Deliverables**

- Stable C ABI (or documented service boundary) for non-C++ front ends.
- **Win32 + Direct2D production shell** with DirectWrite, DirectComposition and
  UI Automation (moved here by [ADR-0020](decisions/0020-ui-order-model-first.md);
  the Qt reference front end already exists from Phase 6).
- Linux and macOS production front ends consuming the same core.
- macOS Swift/AppKit front end where justified.
- Plugin/extension API for third-party analyses and exporters.
- Remote execution and Remote Screen integration under the USB QoS policy.
- Installer, driver distribution and release process.

**Exit criteria**

- The Win32 shell passes its gate items (DirectWrite text, UI Automation,
  DirectComposition) and consumes the same core as the reference front end.
- A second front end consumes the core without measurement code duplication.
- The ABI/versioning policy is documented and tested.
- Remote Screen cannot starve control or telemetry traffic.
- Release artifacts are reproducible and documented.

**Primary risks:** ABI stability; platform UI duplication; driver signing and installation; RemoteJoy limitations.

---

## Phase 8 — Optimization and ecosystem evolution

**Goal:** ship measured improvements into PSPSDK and raylib-psp, meet the [raylib-psp promise](raylib-psp.md), and keep them from regressing.

**Deliverables**

- Adopted GE/VFPU/memory techniques in PSPSDK instrumentation and helpers.
- Measured raylib-psp improvements in rlgl, raymath, textures, shapes, models, text, audio and core.
- Engine features after the graphics foundation: tilemaps, physics, scenes, animation, particles and streaming.
- A verified optimization catalog with before/after evidence and rejected techniques.
- Regression baselines for every adopted technique.

**Exit criteria**

- Each adopted technique has a before/after measurement on hardware, a correctness check and a regression baseline.
- The catalog states what was adopted, what was rejected and why.
- PSPSDK and raylib-psp revisions are pinned in the benchmark manifests.
- CI catches a regression in an adopted technique.

**Primary risks:** optimizing the wrong workload; benchmark overfitting; license constraints; maintenance cost of SDK/raylib patches.

---

## Phase 9 — PS Vita target backend

**Goal:** add PS Vita as a second target backend without forking the core, after the PSP measurement path is proven.

**Deliverables**

- Vita toolchain and build integration through `cmake/toolchains/vita.cmake`.
- Vita target agent and transport bridge; privilege model documented.
- Device type and capability negotiation for PSP and Vita sessions.
- Host UI device switch and target-scoped metric views.
- Vita capture, recording and replay through the same core and trace container.
- A Vita benchmark adapter or feasibility report for the graphics lab.
- No PSP regression in the shared core.

**Exit criteria**

- A Vita session is captured, recorded and replayed through the same core.
- Device-specific code is confined to `target/vita/`; the core has no Vita dependency.
- The host clearly identifies the target and never compares PSP/Vita metrics without matching definitions.
- PSP tests and benchmarks still pass.

**Primary risks:** Vita transport and privilege model; GPU API differences; toolchain relocation; second-target scope creep before v1.

---

## Phase gate checklist

Before marking a phase complete:

- [ ] Deliverables exist and are verified in the tree.
- [ ] Exit criteria are demonstrated, not asserted.
- [ ] New decisions are recorded as ADRs; new contracts are in specs.
- [ ] `memory-map.md` and `status.md` are updated.
- [ ] The phase, sprint and program layers remain consistent with `delivery-model.md`.
- [ ] Risks are re-scored and new ones added.
- [ ] Open questions that block the next phase are resolved or explicitly deferred.
- [ ] No measurement lacks provenance.
- [ ] Documentation still says "design-only" only where that is true.

## What not to start early

- Do not build UI widgets before the metric they display is specified.
- Do not claim CPU or GE analysis before the SDK instrumentation exists.
- Do not run the full graphics-lab suite before transport can carry the data; start with native GU and raylib-psp adapters.
- Do not promise Remote Screen or full GE tracing before Phase 0 measures the link.
- Do not implement Vita measurement before the PSP v1 path is proven; prepare the abstractions and toolchains now.
- Do not start Linux/macOS front ends before the core API is proven by the Windows front end.
- Do not add a database, plugin system or network service without a phase that needs it.
