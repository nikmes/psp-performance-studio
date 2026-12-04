# Vision

> **Status:** Proposed · **Last updated:** 2026-11-25

## 1. Vision statement

**Make PSP performance visible, explainable and reproducible — from a single slow frame on a PSP-3000 to a cross-library benchmark gate in CI.**

PSP homebrew deserves the same quality of evidence that modern platforms take for granted: one timeline, one data model, one place to compare a change against a baseline. The tool should explain *why* the hardware behaved as it did, not merely display a number.

The separation of measurement engine and presentation layer is inspired by TMOG. The instrument-panel aesthetic draws on the same tradition without copying it.

Studio is the front end of a broader ecosystem: an instrumented **PSPSDK**, a high-performance **raylib-psp** (local checkout `/home/psp/raylib-psp`), a modern **PSPLink Next / USBHostFS Next**, a low-overhead **PSPProfiler**, and the reproducible **PSP-GPLab**. The mature aim is a repeatable loop — measure, analyze, optimize, validate, repeat on hardware — plus a verified catalog of techniques that actually push the PSP. The experience should combine TMOG-style monitoring, Tracy-style profiling, RenderDoc-style frame inspection and reproducible GPLab comparisons without leaving one application. The architecture is designed to add PS Vita as a second target backend without forking the core. The raylib-psp promise — keep raylib's API simplicity while shipping measured PSP performance — is defined in [`raylib-psp.md`](raylib-psp.md). See [`ecosystem.md`](ecosystem.md), the planning layers in [`delivery-model.md`](delivery-model.md), and the current state in [`status.md`](status.md).

## 2. Why this project exists

The PSP is a fixed-function machine with unusual constraints: a main Allegrex CPU (33–333 MHz), a GE with a 2 MB eDRAM pool, a Media Engine whose memory is not exposed by any API, a shared USB link, and very little memory to spare. Its performance problems are therefore concrete and learnable — but the evidence is scattered across logs, counters and manual timing.

Studio exists to close that gap:

- one aligned timeline for CPU, GE, memory and USB;
- a recording you can rewind after an intermittent stall;
- a benchmark that another person can reproduce;
- a measurement that says how it was obtained and how much it can be trusted.

## 3. Principles

These principles are binding on design decisions. When a proposal violates one, the proposal loses unless an ADR explicitly supersedes it.

1. **The core never depends on the GUI.** Measurement, recording, replay and analysis live in a headless library usable by the CLI and CI. Presentation is a consumer.
2. **Measurement before presentation.** A view is only as good as its data source. Do not build a gauge before the metric has a defined method and provenance.
3. **Provenance is part of the data.** Every sample is measured, derived, estimated, synthetic or unavailable, and carries its rate and drop count. A bare number is a bug.
4. **Time is the primary axis.** CPU, GE, memory and USB events must be correlatable on one timeline, with device and host timestamps preserved and clock drift handled.
5. **The USB link is a scheduled resource.** Control traffic outranks telemetry; telemetry outranks bulk capture. No feature may starve the link silently.
6. **Record on the host, protect on the device.** Long history lives on the host; the target keeps only a small bounded buffer to survive link gaps and crashes.
7. **Reproducibility is a feature.** Fixed environment capture, explicit clocks, statistical reporting and stored baselines are part of the benchmark, not an afterthought.
8. **Headless first, GUI last.** The engine and CLI must work before the interface exists. The Windows UI ships when it can be a pure consumer of a proven core.
9. **Portable where it must be, native where it matters.** The core is portable. The production Windows UI is native. Other front ends are deferred, not promised early.
10. **Label synthetic data, always.** Demo, simulated and replayed data are marked as such. They are never presented as measured hardware results.
11. **Legibility and accessibility are requirements.** Instruments must be readable at a glance, keyboard-operable, high-DPI aware, and must not encode meaning by color alone.
12. **The target stays small.** Every kilobyte reserved on the PSP must justify itself against the application's own budget.

## 4. What makes this different

| Differentiator | Why it matters |
|---|---|
| **Aligned multi-subsystem timeline** | Explains stalls that single-subsystem tools cannot. |
| **Flight Recorder with replay** | Evidence survives the moment; intermittent bugs become inspectable. |
| **Provenance-aware metrics** | Users can tell a measurement from an estimate, and the tool cannot quietly mislead. |
| **Reproducible cross-library benchmarks** | Turns "library A feels faster" into a comparable, repeatable result. |
| **Headless engine and CI path** | Performance becomes a build gate, not a manual ritual. |
| **Open ecosystem integration** | Works with PSPSDK, PSPLink Next, raylib-psp and PSP-GPLab rather than replacing them. |

## 5. Experience vision

The application should feel like a laboratory instrument panel, not a generic desktop dashboard:

- dark background, cyan headers, segmented LED meters and oscilloscope-style traces;
- a persistent recording/connection status bar;
- a navigation rail organized by hardware subsystem;
- one shared time cursor across views, so selecting a moment in one graph highlights it everywhere;
- explicit states for **connecting**, **live**, **recording**, **replaying**, **disconnected** and **stale**;
- unavailable and estimated values rendered distinctly from measured ones;
- keyboard-first operation and a screen-reader path for the Windows UI.

The visual identity from the original memo (cyan `#00DDFF`, phosphor `#39FF65`, amber `#FFB000`, white `#EEEEEE`, purple `#CF62FF`, red `#FF4949`) is a starting palette, not a finished design system. Color must never be the only carrier of meaning: status also uses text, shape and position.

## 6. Horizons

| Horizon | Outcome | Primary evidence |
|---|---|---|
| **H1 — See it** | Live telemetry, connection, recording and replay work headlessly and in a minimal UI. | A 30-minute capture with zero unexplained drops; a replayed trace matches its source analysis. |
| **H2 — Explain it** | CPU, GE, memory and USB analysis share one timeline; benchmarks compare libraries statistically. | A stall is traced to a subsystem; a library comparison is reproduced on a second device. |
| **H3 — Trust it** | CI gates, regression baselines, multi-platform front ends and a stable extension surface. | Benchmarks gate a change automatically; a second front end consumes the same core unchanged. |

## 7. Success criteria

These are targets to validate during Phase 0 and later phases. Numbers marked *provisional* are placeholders until measured.

| Criterion | Target |
|---|---|
| Sustained recording | 30 minutes with no unexplained sample loss at the agreed telemetry rate. |
| Recorder overhead on the PSP | Under 2% CPU *provisional*; measured and documented. |
| Profiler overhead | Under 5% CPU *provisional*; the mode and its measured cost are shown to the user. |
| Replay determinism | The same trace produces byte-identical summaries and identical hotpath rankings. |
| Timeline alignment | CPU, GE and USB events correlate within 1 ms *provisional*. |
| Benchmark reproducibility | Median frame time within ±2% across runs on the same device and firmware *provisional*. |
| Provenance coverage | 100% of displayed metrics carry provenance, rate and drop information. |
| CLI/UI parity | Every measurement available in the UI is available headlessly through the CLI. |
| Crash preservation | The final buffered seconds survive an application fault and are recoverable. |

## 8. Non-goals

- Being a game engine, level editor or asset pipeline.
- Being a full debugger or disassembler.
- Supporting every PSP firmware and every unmodified retail title in v1.
- Competing on visual spectacle with general desktop dashboards.
- Hiding uncertainty behind polished gauges.

## 9. How we will know we are drifting

- A gauge appears before its measurement method is specified.
- A percentage has no provenance.
- A view computes its own statistics instead of asking the core.
- A new feature requires the USB link without a bandwidth estimate.
- A benchmark result cannot name its device, firmware, clocks and storage.
- A synthetic demo is shipped without a label.
- A platform front end is started before the headless engine is proven.
