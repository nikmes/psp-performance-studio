# Sprint Process

> **Status:** Proposed · **Last updated:** 2026-11-24

Phases are outcome gates. Sprints are the fixed-length increments that produce the evidence for those gates. A phase may span several sprints; a sprint must never claim a phase is complete without the phase's exit criteria.

## 1. Cadence

The proposed cadence is **two-week sprints** for a small team. Sprint 0 may be shorter if the repository and hardware checks finish early.

| Ceremony | When | Output |
|---|---|---|
| Planning | Start of sprint | Committed scope, acceptance criteria, risks |
| Demo / review | End of sprint | Working evidence, not slides about intent |
| Retrospective | After review | One or two concrete process changes |
| Grooming | Mid-sprint | Next sprint's backlog is Ready |

The cadence is a proposal. Change it with evidence (for example, hardware access latency), not preference.

## 2. Sprint rules

- One sprint file per sprint, created from [`template.md`](template.md).
- A sprint ends with **evidence**: a build, a measurement, a trace, a test result or a demo.
- No item is "done" because code was written. It is done when its acceptance criterion is demonstrated.
- Contracts (protocol, trace, metric methods) come before the code that depends on them.
- Hardware-dependent work is scheduled explicitly; unavailable hardware blocks the task, not the whole sprint.
- The active sprint file is updated during the sprint, not reconstructed afterward.
- Phase gates are reviewed at the end of the sprint that claims to close them.
- Reference-implementation studies that inform a decision are recorded in [`../analysis/`](../analysis/README.md) and linked from the sprint.

## 3. Indicative phase-to-sprint map

These are planning estimates, not calendar commitments. Re-plan at every phase gate.

These sprints cover the **Studio workstream**. The program-level roadmap in [`../ecosystem.md`](../ecosystem.md) spans PSPSDK, raylib-psp, PSPLink, PSPProfiler and PSP-GPLab as well.

PSP is the v1 reference target. PS Vita is a planned second target backend in Phase 9; the toolchain and abstractions are prepared from Sprint 0. See [ADR-0006](../decisions/0006-dual-target-and-toolchains.md).

| Phase | Indicative sprints | Sprint focus |
|---|---|---|
| **[0 — Research and foundations](phase-0.md)** | 0–2 | Repos pinned, USB baseline, protocol/trace v0, headless synthetic pipeline, graphics-lab stubs |
| **[1 — Transport and telemetry](phase-1.md)** | 3–5 | PSPLink/USBHostFS prototype, target agent, live capture, recorder, replay |
| **[2 — SDK instrumentation and CPU](phase-2.md)** | 6–8 | GU/GUM hooks, sampling, symbols, code-size view, profiler-block probe |
| **[3 — GE analyzer and frame timeline](phase-3.md)** | 9–11 | Counters, triggered capture, stall classification, time alignment |
| **[4 — Memory, VFPU, ME, cache](phase-4.md)** | 12–13 | Memory map, allocations, VFPU/ME views, honest unavailable states |
| **[5 — Graphics lab and benchmarks](phase-5.md)** | 14–17 | Adapters, B01–B30 subset, cross-library comparison, regression gates |
| **[6 — UI v1 (model and reference front end)](phase-6.md)** | 18–23 | Toolkit-free model, parity harness, widgets, Qt reference shell, accessibility |
| **[7 — Platforms and extensions](phase-7.md)** | 24–27 | Live UI transport, Win32 production shell, C ABI and C consumer, plugin API, recorded screen source, release |
| **[8 — Optimization and ecosystem evolution](phase-8.md)** | 27+ | PSPSDK/raylib-psp improvements, engine features, optimization catalog |
| **[9 — PS Vita target backend](phase-9.md)** | 32+ | Vita toolchain, target agent, transport, device-aware protocol/UI |

Sprint 0–2 are specified in detail:

- [Sprint 0 — Kickoff](sprint-00-kickoff.md)
- [Sprint 1 — USB baseline](sprint-01-usb-baseline.md)
- [Sprint 2 — Protocol and trace v0](sprint-02-protocol-trace-v0.md)

Sprints 3 and later are created just in time from the template, after the previous sprint review.

## 4. Definition of Ready

A backlog item is Ready when:

- the goal and acceptance criterion are written;
- its dependencies (spec, ADR, checkout, hardware) are identified;
- the owner and estimate are known;
- the evidence it will produce is named.

## 5. Definition of Done

A sprint item is Done when:

- the headless build passes with warnings treated as errors;
- new behaviour has a test, or the absence of a test is justified in the sprint file;
- relevant docs, specs and ADRs are updated;
- measured values carry provenance and environment context;
- the evidence artifact is linked from the sprint file;
- `mkdocs build --strict` passes if docs changed.

## 6. Creating a sprint

1. Copy [`template.md`](template.md) to `sprint-NN-slug.md`.
2. Fill the goal, committed scope and acceptance criteria.
3. Link the phase, relevant ADRs and specs.
4. Add the file to the `mkdocs.yml` nav and [`../memory-map.md`](../memory-map.md).
5. Update the active sprint row below.

## 7. Sprint status

| Sprint | Phase | Goal | Status |
|---|---|---|---|
| [0](sprint-00-kickoff.md) | 0 | Repo bootstrap, checkouts, hardware and contract review | **Done** |
| [1](sprint-01-usb-baseline.md) | 0 | Measure USB throughput and latency before designing around it | **Done** |
| [2](sprint-02-protocol-trace-v0.md) | 0 | Freeze protocol/trace v0 and prove the headless pipeline | **Done** |
| [3](sprint-03-live-channel.md) | 1 | Live channel and session handshake | **Done** |
| [4](sprint-04-rolling-recorder.md) | 1 | Rolling recorder, retention, session markers, crash safety | **In progress** |
| [5](sprint-05-replay-and-gate.md) | 1 | Replay, a real workload, Phase 1 gate | **Done** |
| [6](sprint-06-profiler-block.md) | 2 | Profiler block, sampling decision, GU counters, symbols | **Done** |
| [7](sprint-07-sampling-hotpaths.md) | 2 | PC sampling, hotpaths, validation | **Ready** |

## 8. Related documents

- [`../phases.md`](../phases.md) — phase exit criteria.
- [`../checkouts.md`](../checkouts.md) — verified upstream repositories.
- [`../analysis/README.md`](../analysis/README.md) — reference implementation study plan.
- [`../measurements/README.md`](../measurements/README.md) — measured evidence policy.
- [`../memory-map.md`](../memory-map.md) — documentation index.
