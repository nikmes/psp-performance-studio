# Project Status

> **Status:** Living · **Last updated:** 2026-11-28

This is the one-screen answer to “where are we?”. Update it at every sprint review and phase gate.

## Current state

| Field | Value |
|---|---|
| Project state | **Sprint 0 implementation**; headless CLI, one test and CI exist; measurement features not started |
| Version control | Git initialized; documentation committed |
| Toolchains | PSP and Vita verified (`psp-gcc 15.2.0`, `arm-vita-eabi-gcc 15.2.0`) |
| Hardware | PSP Street 64 MB / ARK-5 on port 10000; PSP-1000 32 MB / ARK-4 on port 11000; Vita on UDCD for Phase 9 |
| CFW plan | No changes: Street stays ARK-5, PSP-1000 stays ARK-4 for compatibility; no reflash planned |
| Current phase | **Phase 0 — Research and foundations** (in progress) |
| Active sprint | [Sprint 0 — Kickoff](sprints/sprint-00-kickoff.md) — **in progress** |
| Next gate | Phase 0 gate after Sprint 2 |
| Documentation site | Running at `0.0.0.0:9001`; `mkdocs build --strict` passes |
| Latest measured baseline | None yet; first is the Sprint 1 USB baseline |
| V1 boundary | Windows-only UI, PSP only, one model/CFW baseline, one workload family, no Remote Screen/plugin API/macOS |

## Phase status

| Phase | Name | Status |
|---|---|---|
| 0 | Research and foundations | **In progress** |
| 1 | Transport and telemetry | Planned |
| 2 | SDK instrumentation and CPU | Planned |
| 3 | GE and frame timeline | Planned |
| 4 | Memory, VFPU, ME and cache | Planned |
| 5 | Graphics lab and benchmarks | Planned |
| 6 | Studio UI v1 | Planned |
| 7 | Platforms and extensions | Planned |
| 8 | Optimization and ecosystem evolution | Planned |
| 9 | PS Vita target backend | Planned |

## Blockers and unknowns

| Item | Impact | Next action | Owner |
|---|---|---|---|
| Exact PSP/Vita model revisions and CFW versions | Support-matrix precision | Confirm labels/system settings in Sprint 0 | TBD |
| PSP-1000 has ~764 KiB free after PSPLink | Limits ring buffer and agent footprint | Use the 128–256 KiB low-memory profile; measure after unloading non-essential plugins | TBD |
| GitHub Actions billing/spending limit | Hosted CI jobs cannot start | Resolve GitHub billing; local build/test/docs are the current evidence | TBD |
| PSPLink Next / USBHostFS fork path | Blocks Sprint 1 and transport work | Confirm local/private location in Sprint 0 | TBD |
| PSPProfiler and PSP-GPLab locations | Blocks target-agent and benchmark work | Confirm paths and owners in Sprint 0 | TBD |
| Test framework choice | Blocks the first test skeleton | Choose Catch2, doctest or GoogleTest in Sprint 0 | TBD |
| Target-agent privilege | Blocks the instrumented path | Record an ADR after the Sprint 1 probe | TBD |
| Profiler block at `0xBC400000` | Unknown capability | Probe access and semantics in Phase 0/2 | TBD |

## Decisions due

| Decision | Needed by | Status |
|---|---|---|
| Test framework | Sprint 0 | **Adopted** — doctest |
| C++ standard and build presets | Sprint 0 | **Adopted** — C++20; host/psp/vita presets |
| Target-agent privilege | Sprint 1 | **Closed** — [ADR-0008](decisions/0008-target-agent-privilege.md) |
| Trace compression default | Sprint 2 | **Closed** — [ADR-0011](decisions/0011-trace-format.md) |
| Profiler-block usefulness | Phase 2 | **Closed** — probe policy in [ADR-0010](decisions/0010-cpu-profiling-method.md); use only if validated |
| VFPU canonical microbenchmark | Phase 2 | **Closed** — [ADR-0015](decisions/0015-vfpu-canonical-benchmark.md) |
| Vita transport and privilege model | Phase 9 | **Closed** — Phase 9 spike per [ADR-0006](decisions/0006-dual-target-and-toolchains.md) |
| Licensing and distribution | Before first release | **Closed** — gate policy in [ADR-0016](decisions/0016-distribution-and-licensing-gate.md) |

## Next actions

1. Execute [Sprint 0 — Kickoff](sprints/sprint-00-kickoff.md): repository, toolchains, checkouts, hardware, protocol/trace review and reference study.
2. Run `./scripts/check-toolchains.sh` to confirm both SDKs after any environment change.
3. Run [Sprint 1 — USB baseline](sprints/sprint-01-usb-baseline.md).
4. Run [Sprint 2 — Protocol and trace v0](sprints/sprint-02-protocol-trace-v0.md).
5. Hold the Phase 0 gate review and update this page.

## Links

- [`delivery-model.md`](delivery-model.md) — how program, phases and sprints relate.
- [`phases.md`](phases.md) — phase definitions and exit criteria.
- [`sprints/README.md`](sprints/README.md) — sprint process.
- [`measurements/README.md`](measurements/README.md) — evidence policy.
- [`open-questions.md`](open-questions.md) — unresolved decisions.
- [`risks.md`](risks.md) — risk register.
