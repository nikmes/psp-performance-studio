# Delivery Model

> **Status:** Proposed · **Last updated:** 2026-11-25

This page defines how the three planning layers relate. Without it, the program roadmap, the Studio phases and the sprint plan look like competing schedules.

## 1. The three levels

| Level | Document | Owns | Does not own |
|---|---|---|---|
| **Program** | [`ecosystem.md`](ecosystem.md) | Multi-project direction, workstreams, program roadmap, master repository layout | Studio sprint scope or sprint dates |
| **Studio phases** | [`phases.md`](phases.md) | Outcome gates and exit criteria for this repository | Other projects' delivery dates |
| **Sprints** | [`sprints/`](sprints/README.md) | Two-week increments, committed scope and evidence | Program direction or phase definitions |
| **Status** | [`status.md`](status.md) | Current phase, active sprint, blockers and next gate | Plans or decisions |

The order of authority for a delivery question is:

1. accepted ADRs and specs for **what** must be true;
2. `delivery-model.md` for **how the planning layers relate**;
3. `phases.md` for **Studio outcome gates**;
4. `sprints/` for **the current increment**;
5. `ecosystem.md` for **program context**.

If a program phase and a Studio phase disagree, the Studio phase governs this repository. The mismatch is recorded, not silently resolved.

## 2. Definitions

**Studio MVP** — a thin diagnostic UI or data-shape spike used to validate that the core snapshots are usable. It is not the production UI and may use Dear ImGui. It exists to catch bad data contracts early.

**Studio UI v1** — the production Windows front end: Win32, Direct2D, DirectWrite, DirectComposition, accessibility, high-DPI and CLI parity. The model and Qt reference front end are Phase 6; the Win32 shell is Phase 7 work and is still blocked without a Windows environment ([ADR-0020](decisions/0020-ui-order-model-first.md)).

The program roadmap puts a “Studio MVP” at program phase 4. The maintained Studio plan keeps the full UI at Phase 6. Both are true because they mean different things; this definition resolves the apparent conflict.

## 3. Reconstruction of the implementation order

| Order | Phase | Indicative sprints | Primary outcome | Milestone |
|---|---|---|---|---|
| 0 | **Research and foundations** | 0–2 | Repo, toolchain, hardware, USB baseline, protocol/trace v0, pinned research workspace, headless synthetic capture/replay | **M0:** measured link and frozen v0 contracts |
| 1 | **Transport and telemetry** | 3–5 | PSPLink/USBHostFS prototype, target agent/PSPProfiler MVP, live telemetry, recorder, crash flush, replay | **M1:** one real workload captured and replayed headlessly |
| 2 | **SDK instrumentation and CPU** | 6–8 | GU/GUM hooks, CPU sampling, symbols, code-size/I-cache view, profiler-block probe | **M2:** CPU time explained for one workload |
| 3 | **GE and frame timeline** | 9–11 | Counters, triggered GE capture, decoder, aligned CPU/GE/USB timeline, stall classification | **M3:** one frame explained end to end |
| 4 | **Memory, VFPU, ME and cache** | 12–13 | Memory map, allocations, VFPU workload, ME/cache where available, provenance audit | **M4:** honest subsystem coverage |
| 5 | **Graphics lab and benchmarks** | 14–16 | Adapters for GU, raylib-psp, PSPGL, OSLib, openTRI; B01–B30 subset; baselines; CI | **M5:** reproducible cross-library comparison |
| 6 | **Studio UI v1** | 17–22 | Native Direct2D shell, views, widgets, recorder controls, accessibility | **M6:** UI parity with the CLI |
| 7 | **Platforms and extensions** | 23–26 | C ABI, Linux Qt, macOS, plugin API, Remote Screen under QoS | **M7:** second front end |
| 8 | **Optimization and ecosystem evolution** | 27+ | Verified techniques into PSPSDK and raylib-psp, raylib-psp promise acceptance, engine features, optimization catalog | **M8:** measured wins shipped |
| 9 | **PS Vita target backend** | 31+ | Vita toolchain, target agent, transport, device-aware protocol/UI, benchmark adapter | **M9:** Vita capture/replay through the shared core |

These are planning estimates, not calendar commitments. Re-plan at every phase gate.

## 4. Critical path

```text
hardware/toolchain
  → USB baseline
  → transport
  → target agent
  → recorder/replay
  → SDK instrumentation
  → CPU/GE analysis
  → graphics lab
  → UI
  → optimization
```

## 5. Parallel tracks from Phase 0–2

- **Research:** pin checkouts, build the first native GU and raylib-psp adapters, run BunnyMark/MatrixMark.
- **Transport:** audit and fork PSPLink/USBHostFS; build USBMark.
- **Instrumentation:** add optional GU/GUM counters behind a compile flag.
- **Docs/CI:** strict docs build, headless tests, evidence policy.

Do not start the production UI until the core API and data shapes survive replay and comparison.

## 6. First end-to-end milestone

The chat’s milestone included a UI. The maintained milestone is split so the data path is proven first:

1. Launch BunnyMark or a native GU benchmark via PSPLink.
2. Capture frame times, draw calls, vertices and GE waits.
3. Stream telemetry over USBHostFS.
4. Decode, record and replay it headlessly.
5. Produce a CLI summary and a trace file.
6. Only then add the Direct2D view.

This gives an earlier, testable proof and avoids building a UI over an unstable data model.

## 7. V1 scope

- Windows only for the production UI.
- One PSP model and one CFW/HEN baseline, expanded after proof.
- One workload family first, then a small benchmark set.
- No live Remote Screen, Win32 plugin surface or macOS front end in v1; the host plugin API, recorded screen source and release archive exist as Phase 7 extensions.
- PS Vita is post-v1; the toolchains and abstractions are prepared from Sprint 0.
- The Qt reference front end covers Linux; a macOS production front end remains deferred.
- Emulator allowed for functional checks only.

## 8. Updating the model

- Change the program direction in [`ecosystem.md`](ecosystem.md).
- Change a Studio outcome gate in [`phases.md`](phases.md).
- Change the current increment in [`sprints/`](sprints/README.md).
- Update [`status.md`](status.md) at every sprint review and phase gate.
- Record a decision that changes the model as an ADR.
- Keep the three levels consistent; do not silently invent a new phase in a sprint file.

## 9. Links

- [`ecosystem.md`](ecosystem.md) — program roadmap and workstreams.
- [`repository-structure.md`](repository-structure.md) — program, Studio, Sprint 0 and sibling layouts.
- [`raylib-psp.md`](raylib-psp.md) — raylib-psp promise and acceptance criteria.
- [ADR-0006](decisions/0006-dual-target-and-toolchains.md) — dual-target strategy and toolchain layout.
- [`phases.md`](phases.md) — Studio phase definitions.
- [`sprints/README.md`](sprints/README.md) — sprint process and phase-to-sprint map.
- [`status.md`](status.md) — current state.
- [`memory-map.md`](memory-map.md) — documentation index.
