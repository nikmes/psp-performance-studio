# Sprint 36 — Vita benchmark feasibility and the Phase 9 gate

> **Status:** Ready · **Phase:** 9 · **Dates:** after Sprint 35
> **Previous:** [Sprint 35 — recorder and analysis](sprint-35-vita-recorder-analysis.md) · **Next:** Phase 10 (to be planned)

## Goal

Close Phase 9 honestly: either a Vita benchmark adapter with a recorded
manifest, or a feasibility report that says why not — plus proof that the PSP
path did not regress and a gate that states what is and is not comparable.

## Readiness

- Telemetry, recording, replay and analysis work on the Vita through the shared
  core (Sprints 34–35).
- The benchmark harness, manifest schema and comparison guard exist from
  Phase 5, with `device_type` added in Sprint 33.
- VitaSDK provides GXM headers and `SceDisplay`; the chosen privilege level
  limits what a benchmark may touch.
- Both PSP lanes remain available for the regression run.

## How it will work

| Concern | Decision |
|---|---|
| Adapter scope | one Vita adapter first: a display-path scene (clear/present) plus one CPU benchmark; no attempt to mirror B01–B30 |
| GPU API | GXM if the SDK path builds and presents; otherwise the adapter is a CPU-only workload and the report says what blocked the GPU path |
| Comparability | Vita metrics are never compared with PSP numbers; the manifest records `device_type=2` and the method |
| Baseline | a same-target baseline and a repeat run, with a tolerance stated before the run |
| PSP regression | host CI plus a smoke run on both PSP lanes; traces still verify |
| Gate | criteria table with met / deviation / blocked, evidence links, and the carried items named |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S36-01 | Vita benchmark adapter or feasibility report | vita | L | S35-04 | Ready | the adapter builds and runs 200 frames with a recorded manifest, or the report names the exact blocker (API, privilege, toolchain) with evidence; in both cases no performance claim is made beyond what was measured |
| S36-02 | Manifest and comparison guard | host | S | S36-01 | Ready | the manifest carries `device_type=2`, model, firmware and method; `compare_benchmarks` refuses a PSP/Vita pair with an explicit verdict; a same-target comparison works |
| S36-03 | PSP regression | psp | M | S36-02 | Ready | host debug/release and CTest green; both PSP lanes run a smoke capture with 0 drops; PSP traces and the Phase 0–8 fixtures still load unchanged |
| S36-04 | Phase 9 gate | all | M | S36-03 | Ready | gate document labels every deliverable and exit criterion met/deviation/blocked with evidence; device confinement (`core/` has no Vita dependency) proven; carried items listed |

## Out of scope

- A full Vita benchmark suite or GPLab parity.
- GPU performance claims without repeated hardware runs.
- Kernel hooks or system-wide profiling.
- A production Vita UI; the reference UI with target labels is enough.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| GXM cannot present under the chosen privilege/deploy path | Adapter blocked | CPU-only fallback plus a feasibility report with the blocker recorded | Planned |
| A Vita run is compared with a PSP run by accident | Invalid benchmark | Manifest `device_type` and a refusing comparison; gate repeats the rule | Planned |
| PSP lanes busy during the regression | Gate delayed | Lock first; if a lane is held, record the gap rather than skipping silently | Accepted |
| Scope creep into a full benchmark suite | Phase never closes | One display-path and one CPU workload; the suite is future work | Planned |

## Verification

- Device: 200-frame adapter run (or the documented blocker); manifest recorded.
- Host: `scripts/ci-local.sh`; CTest; the comparison-refusal test.
- PSP: a smoke capture on lane A and lane B; trace `verify`.
- Docs: `mkdocs build --strict`; gate page in the nav.

## Evidence and artifacts

- Adapter manifest and run logs, or the feasibility report with its evidence.
- PSP smoke traces and the host CI output.
- `docs/measurements/2026-XX-XX-phase-9-gate.md`.

## Definition of Done

- [ ] Adapter or feasibility report delivered with evidence.
- [ ] Manifest carries device identity; cross-target comparison refused.
- [ ] PSP regression passed on both lanes or the gap recorded.
- [ ] Gate document written with met/deviation/blocked rows.
- [ ] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
