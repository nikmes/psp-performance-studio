# Project Status

> **Status:** Living · **Last updated:** 2026-12-06

This is the one-screen answer to “where are we?”. Update it at every sprint review and phase gate.

## Current state

| Field | Value |
|---|---|
| Project state | **Phases 0–8 closed; Phase 9 next.** Phase 8 is conditional: the SDK instrumentation package is measured on both consoles (Sprint 28), raylib-psp's own optimisation work was consumed at its final pin `57192548` (Sprint 30), and the gate records two deviations — upstream-delivered before/after evidence, and no device regression in CI. [Sprint 32](sprints/sprint-32-raylib-profiler.md) followed with raylib profiling: user-module attribution, GE-submission counts and per-frame GE lists. Phase 9 (sprints 33–37) is in progress: Sprint 33 closed the toolchain, deploy and transport; Sprint 34 has the agent answering `HELLO`/`CAPS` on hardware, the host decoding it with `psp-studio-cli identity`, and captures embedding a `SESS` record that `replay` prints. |
| Version control | Git on `main`; documentation and target code committed. Hosted CI disabled; local CI is the gate. |
| Toolchains | PSP and Vita verified (`psp-gcc 15.2.0`, `arm-vita-eabi-gcc 15.2.0`); Qt 6.4.2 for the reference front end. |
| Hardware | **Lane B** (default): PSP Street 64 MB / ARK-5, port 10000, `/home/psp/psp-lanes/street`. **Lane A**: PSP-1000 32 MB / ARK-4, port 11000, `/home/psp/psp-lanes/p1000`; both lanes are ours to use, under the lock protocol. The Vita (model `0x00010000`, firmware 3.70, VitaCompanion 1.11 at 192.168.0.109) is online for Phase 9. |
| CFW plan | No changes: Street stays ARK-5, PSP-1000 stays ARK-4 for compatibility; no reflash planned. |
| Current phase | **Phase 9 — PS Vita target backend** (in progress; Sprint 33 done, Sprint 34 S34-01 done). |
| Active sprint | [Sprint 34 — Vita device identity and capability negotiation](sprints/sprint-34-vita-identity-capabilities.md): S34-01 (agent answer), S34-02 (host reader) and S34-03 (`SESS` metadata) done; S34-04 next. Sprint 33 is done. Sprint 25 (Win32 shell) remains blocked. |
| Next gate | Phase 9 gate after Sprint 37. |
| Documentation site | `mkdocs build --strict` passes into `site/`; `scripts/serve-docs.sh` binds `0.0.0.0:9001` when started (not running now). |
| Latest evidence | [Vita session handshake 2026-12-06](measurements/2026-12-06-vita-session-handshake.md): agent answers `HELLO` with `device_type=2`, caps `0x13`, nonce 7 echoed; host `identity --device psp` refused, missing ack named. 2D VFPU-trig A/B 2026-12-06: work 6.82 → 3.13 ms (Street) and 10.24 → 4.71 ms (PSP-1000), frame unchanged (presentation-bound). Raylib profiler 2026-12-06: 98 % of user samples attributed; B10 1 draw / 300 vertices per frame; 200 GE lists. Phase 8 gate 2026-12-06; SDK instrumentation 2026-12-06. Older baselines: [`measurements/`](measurements/README.md). |
| CI | `scripts/ci-local.sh` passes; it also checks the raylib-psp pin. No device regression on every push. |
| Upstream raylib-psp | Frozen at `57192548` (6.5-dev); phases 12 (release gate) and 13 (sample corpus) were unfinished when development stopped; the pin is guarded by `manifests/raylib-psp.txt`. |
| V1 boundary | Windows production UI (Win32 shell still blocked); Qt reference front end exists; PSP only; one model/CFW baseline; one workload family; no live Remote Screen (recorded frames only), plugin API host-only, no macOS production front end; The Vita (model `0x00010000`, firmware 3.70, VitaCompanion 1.11 at 192.168.0.109) is online for Phase 9. |

## Phase status

| Phase | Name | Status |
|---|---|---|
| 0 | Research and foundations | **Done** |
| 1 | Transport and telemetry | **Done** |
| 2 | SDK instrumentation and CPU | **Done** |
| 3 | GE and frame timeline | **Done** |
| 4 | Memory, VFPU, ME and cache | **Done** |
| 5 | Graphics lab and benchmarks | **Done** |
| 6 | Studio UI v1 | **Done** |
| 7 | Platforms and extensions | **Closed — conditional** |
| 8 | Optimization and ecosystem evolution | **Closed — conditional** |
| 9 | PS Vita target backend | **In progress** |

## Open items

| Item | Impact | Next action | Owner |
|---|---|---|---|
| GitHub Actions billing | Hosted CI stays disabled | Re-enable with `gh workflow enable CI` on instruction; `scripts/ci-local.sh` is the interim gate | TBD |
| Win32 production shell (Sprint 25) | No production Windows UI | Needs a Windows environment; a KVM Windows VM is the candidate | TBD |
| Live RemoteJoy streaming | Screen pane is recorded-only | Needs a host protocol reader; device PRX exists | TBD |
| Device regression CI | Phase 8 gate deviation | Needs a hardware runner or a pinned benchmark job | TBD |
| macOS production front end | Deferred | No macOS build environment | Accepted |
| Driver distribution and signing | Risk R-14 | Not started; follows a Windows/macOS packaging decision | TBD |
| Vita transport and privilege model | Blocks Phase 9 telemetry | Decide in Sprint 33; write ADR-0021 | Sprint 33 |
| Exact PSP model/ARK revision strings | Support-matrix precision only | Read from console settings when convenient | Low |
| PSPProfiler and PSP-GPLab absent locally | Ecosystem comparison only | Not required for v1; our own adapters carry the comparison | Accepted |
| Lane A shared lock | A busy lock delays a run | Use Lane B and record the gap | Accepted |

## Decisions

All Phase 0–8 decisions are recorded in [`decisions/`](decisions/README.md). The only open decision is the Vita transport and privilege model, due in Sprint 33 (ADR-0021).

## Next actions

1. Start [Sprint 34 — Vita device identity and capability negotiation](sprints/sprint-34-vita-identity-capabilities.md).
2. Run `./scripts/ci-local.sh` before every push while hosted CI is disabled; it checks the raylib-psp pin.
3. Keep Sprint 25 (Win32 shell) blocked until a Windows build and verification environment exists.
4. Keep live RemoteJoy streaming blocked until a host protocol reader exists.
5. Optional, measurement-only: profiling survey of Galaga, the 3D showcase and B05/`PSP_2D_BATCH` before Phase 10; not a committed sprint.

## Links

- [`delivery-model.md`](delivery-model.md) — how program, phases and sprints relate.
- [`phases.md`](phases.md) — phase definitions and exit criteria.
- [`sprints/README.md`](sprints/README.md) — sprint process.
- [`measurements/README.md`](measurements/README.md) — evidence policy.
- [`open-questions.md`](open-questions.md) — unresolved decisions.
- [`risks.md`](risks.md) — risk register.
