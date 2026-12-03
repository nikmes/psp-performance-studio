# Documentation Memory Map

> **Status:** Living · **Last updated:** 2026-11-24

This is the map of the project's written memory. It answers three questions: what exists, what each document owns, and where new knowledge belongs. It is an index and a maintenance contract, not an architecture document.

The project is in Sprint 0 implementation. The headless CLI, one test and CI exist; measurement features are not implemented.

## Status vocabulary

| Status | Meaning |
|---|---|
| **Accepted** | A binding decision. Changing it requires a new ADR that supersedes it. |
| **Proposed** | Recommended direction, not yet binding. |
| **Draft** | A spec or plan under active writing; may change without an ADR. |
| **Living** | Updated continuously as reality changes. |
| **Reference** | Descriptive background; not normative. |
| **Not started** | Reserved slot; no document yet. |

## Source-of-truth order

When documents disagree, the higher entry wins:

1. **Accepted ADRs** — [`decisions/`](decisions/README.md)
2. **Accepted specs** — [`specs/`](specs/protocol.md)
3. **Project direction** — [`project-overview.md`](project-overview.md), [`vision.md`](vision.md), [`ecosystem.md`](ecosystem.md), [`delivery-model.md`](delivery-model.md), [`phases.md`](phases.md), [`status.md`](status.md), [`architecture.md`](architecture.md)
4. **Original memo** — `psp-performance-studio-full-architecture.md` at the repository root (rationale and history; not part of the served site)
5. **Agent operating rules** — `AGENTS.md` at the repository root (not part of the served site)
6. **Code and tests** — once they exist, they are the final truth about behavior; documentation must then be corrected to match.

## Document inventory

| Path | Owns | Status |
|---|---|---|
| [`index.md`](index.md) | Documentation home (MkDocs) and reading paths | Living |
| `README.md` (repository-only) | GitHub-facing docs entry; excluded from the MkDocs site in favour of `index.md` | Living |
| [`memory-map.md`](memory-map.md) | This index, status vocabulary, knowledge placement rules | Living |
| [`project-overview.md`](project-overview.md) | Problem, product definition, scope, audiences, constraints, current state | Proposed |
| [`vision.md`](vision.md) | Long-term outcomes, principles, differentiators, success criteria | Proposed |
| [`phases.md`](phases.md) | Studio phase sequence, deliverables, exit criteria, dependencies | Proposed |
| [`ecosystem.md`](ecosystem.md) | Mature ecosystem aim, projects, workstreams, master repository layout and program roadmap | Proposed |
| [`raylib-psp.md`](raylib-psp.md) | raylib-psp promise, subsystem commitments, proof method and acceptance criteria | Proposed |
| [`delivery-model.md`](delivery-model.md) | Relationship between program roadmap, Studio phases and sprints; MVP/UI definitions; implementation order | Proposed |
| [`status.md`](status.md) | Current phase, active sprint, blockers, decisions due and next gate | Living |
| [`architecture.md`](architecture.md) | Layers, components, data flow, threading, time, quality, USB scheduling, source layout | Proposed |
| [`repository-structure.md`](repository-structure.md) | Program workspace, Studio source layout, Sprint 0 minimum and sibling checkouts | Living |
| [`acceleration-backends.md`](acceleration-backends.md) | Hardware-exploiting backend catalogue (CPU, VFPU, GE, ME, DMA, memory, assets, VME, AVC, CSC, crypto) with corrected priorities and the profiler evidence each needs | Living |
| [`hardware.md`](hardware.md) | Physical PSP/Vita matrix, PSPLink ports, roles, clocks and low-memory profile | Living |
| [`ui.md`](ui.md) | Navigation, layout, interface states, widgets, visual identity, accessibility | Proposed |
| [`testing-strategy.md`](testing-strategy.md) | Verification layers, simulator and replay, hardware-in-the-loop, CI | Proposed |
| [`risks.md`](risks.md) | Risk register with impact, likelihood, mitigation and status | Living |
| [`open-questions.md`](open-questions.md) | Unresolved decisions, options and the phase that needs an answer | Living |
| [`glossary.md`](glossary.md) | Project and PSP terminology | Living |
| [`contributing.md`](contributing.md) | Documentation workflow, status headers, ADR process | Living |
| [`references.md`](references.md) | External technical references, verified hardware facts, source-to-document mapping | Living |
| [`checkouts.md`](checkouts.md) | Verified upstream repositories, sibling layout, reproducibility rules | Living |
| [`analysis/README.md`](analysis/README.md) | Reference implementation study plan, analysis questions and findings template | Living |
| [`analysis/psp-neural-networks.md`](analysis/psp-neural-networks.md) | Case study: VFPU throughput, I-cache, USBHostFS, profiler registers and PPSSPP caveats | Reference |
| [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md) | Graphics library research matrix, raylib-psp subsystem mapping, B01–B30 benchmarks and EXP001–EXP020 | Proposed backlog |
| [`analysis/raylib-psp.md`](analysis/raylib-psp.md) | Method study of the raylib-psp measurement harness: approval guard, frame-indexed scenes, STAT/SPLIT, driver substitution | Draft |
| [`sprints/sprint-03-handover.md`](sprints/sprint-03-handover.md) | Rules, environment, traps and remaining work for the next agent | Living |
| [`transport-audit.md`](transport-audit.md) | Host↔console topology, live probe results, PSPLink quirks, unverified transport properties | Accepted |
| [`measurements/README.md`](measurements/README.md) | Measured evidence policy, environment header and measurement template | Living |
| [`sprints/README.md`](sprints/README.md) | Sprint cadence, phase-to-sprint map, Definition of Ready/Done | Proposed |
| [`sprints/phase-0.md`](sprints/phase-0.md) … [`sprints/phase-9.md`](sprints/phase-9.md) | Per-phase sprint indexes and planned sprint sequences (all ten phase pages) | Living |
| [`sprints/template.md`](sprints/template.md) | Copyable sprint plan template | Living |
| [`sprints/sprint-00-kickoff.md`](sprints/sprint-00-kickoff.md) | Sprint 0 — repository bootstrap, checkouts, hardware and contract review | Planned |
| [`sprints/sprint-01-usb-baseline.md`](sprints/sprint-01-usb-baseline.md) | Sprint 1 — USB throughput and latency baseline | Planned |
| [`sprints/sprint-02-protocol-trace-v0.md`](sprints/sprint-02-protocol-trace-v0.md) | Sprint 2 — protocol/trace v0 and headless pipeline | Planned |
| [`decisions/README.md`](decisions/README.md) | ADR index, template and supersession rules | Living |
| [`decisions/0001-core-gui-separation.md`](decisions/0001-core-gui-separation.md) | The measurement core must not depend on any GUI | Accepted |
| [`decisions/0002-host-side-recording.md`](decisions/0002-host-side-recording.md) | Host-side rolling recording plus a small device safety buffer | Proposed |
| [`decisions/0003-windows-first-native-ui.md`](decisions/0003-windows-first-native-ui.md) | Windows-first native UI; portable core; other front ends deferred | Proposed |
| [`decisions/0004-measurement-provenance.md`](decisions/0004-measurement-provenance.md) | Provenance is part of every metric sample | Accepted |
| [`decisions/0005-usb-link-qos.md`](decisions/0005-usb-link-qos.md) | The shared USB link is scheduled with priority classes | Proposed |
| [`decisions/0006-dual-target-and-toolchains.md`](decisions/0006-dual-target-and-toolchains.md) | Design for PSP and Vita; PSP first; one account and shared toolchain root | Accepted |
| [`decisions/0007-v1-scope-and-support-baseline.md`](decisions/0007-v1-scope-and-support-baseline.md) | V1 scope, host OS, hardware baseline, Remote Screen and plugin exclusions | Accepted |
| [`decisions/0008-target-agent-privilege.md`](decisions/0008-target-agent-privilege.md) | User-mode first; optional kernel PRX for kernel-only data | Accepted |
| [`decisions/0009-core-deployment-model.md`](decisions/0009-core-deployment-model.md) | In-process core in v1; service boundary later | Accepted |
| [`decisions/0010-cpu-profiling-method.md`](decisions/0010-cpu-profiling-method.md) | PC sampling default; instrumentation opt-in; profiler-block probe | Accepted |
| [`decisions/0011-trace-format.md`](decisions/0011-trace-format.md) | Custom binary PSPTRACE container with export adapters | Accepted |
| [`decisions/0012-transport-reliability.md`](decisions/0012-transport-reliability.md) | No generic retransmission; reliable control, drop-and-report telemetry | Accepted |
| [`decisions/0013-telemetry-and-retention-budgets.md`](decisions/0013-telemetry-and-retention-budgets.md) | Default rates, ring buffer and retention policy | Accepted |
| [`decisions/0014-shared-target-instrumentation.md`](decisions/0014-shared-target-instrumentation.md) | One shared target instrumentation core for Studio and PSPProfiler | Accepted |
| [`decisions/0015-vfpu-canonical-benchmark.md`](decisions/0015-vfpu-canonical-benchmark.md) | 4×4 matrix multiply as the canonical VFPU benchmark | Accepted |
| [`decisions/0016-distribution-and-licensing-gate.md`](decisions/0016-distribution-and-licensing-gate.md) | No binary distribution until a license is chosen | Accepted |
| [`specs/README.md`](specs/README.md) | Specification index, status and writing rules | Living |
| [`specs/protocol.md`](specs/protocol.md) | Host↔device framing, session lifecycle, telemetry schema, flow control | Draft |
| [`specs/protocol-trace-v0-review.md`](specs/protocol-trace-v0-review.md) | Frozen framing decisions, five ambiguity fixes, eleven closed open questions | Accepted |
| [`specs/measurement-methods.md`](specs/measurement-methods.md) | How each metric is obtained, its overhead, fidelity and fallback | Draft |
| [`specs/trace-format.md`](specs/trace-format.md) | Recording container, chunks, compression, indexing, crash safety | Draft |
| [`specs/target-runtime.md`](specs/target-runtime.md) | PSP-side agent, privilege, memory budget, threads, crash handling, firmware matrix | Draft |
| [`specs/benchmarking.md`](specs/benchmarking.md) | Reproducibility contract, statistics, artifacts, CI baselines | Draft |

The phase range row covers all ten phase pages, `sprints/phase-0.md` through `sprints/phase-9.md`; the range keeps the inventory readable.

## Reading paths

**Newcomer**
`index.md` → `project-overview.md` → `vision.md` → `ecosystem.md` → `delivery-model.md` → `phases.md` → `status.md`

**Implementer starting Phase 0**
`architecture.md` → `decisions/` → `specs/protocol.md` → `specs/measurement-methods.md` → `specs/trace-format.md` → `specs/target-runtime.md` → `testing-strategy.md`

**Agent picking up work**
`AGENTS.md` → `memory-map.md` → relevant ADRs → relevant specs → `risks.md` and `open-questions.md`

**Hardware background**
`references.md` → `project-overview.md` → `specs/measurement-methods.md` → `specs/target-runtime.md`

**Starting delivery**
`delivery-model.md` → `sprints/README.md` → `sprints/phase-0.md` → `sprints/sprint-00-kickoff.md` → `checkouts.md` → `measurements/README.md`

**Mature ecosystem**
`vision.md` → `ecosystem.md` → `raylib-psp.md` → `analysis/graphics-libraries.md` → `delivery-model.md`

**Vita target**
`decisions/0006-dual-target-and-toolchains.md` → `phases.md` (Phase 9) → `sprints/phase-9.md` → `repository-structure.md` → `specs/protocol.md`

**Hardware validation**
`hardware.md` → `specs/target-runtime.md` → `specs/measurement-methods.md` → `measurements/README.md`

## Hardware state

Confirmed on 2026-11-28. Both consoles are left as they are; no CFW upgrade is planned.

| Role | Device | CFW | RAM | PSPLink |
|---|---|---|---|---|
| Primary | PSP Street (1002) | ARK-5 | 64 MB | PID `0x1CA`, port 10000, 333/166 MHz, ~51 MiB free |
| Compatibility | PSP-1000 | ARK-4 | 32 MB | PID `0x1C9`, port 11000, 222/111 MHz, ~764 KiB free / 512 KiB max block |
| Phase 9 | PS Vita | VitaCompanion | TBD | `054c:1337` UDCD; no v1 target |

Access is one `usbhostfs_pc` per PID on a distinct base port, then `pspsh -p 10000` or `pspsh -p 11000`. The PSP-1000 stays on ARK-4 as the low-memory compatibility target; the Street remains the ARK-5 primary. ARK-5 is currently a pre-release, and upgrading the only ARK-4 device would remove compatibility coverage. Revisit only if matching CFW becomes a benchmark requirement and a tested recovery path is ready. Details and open items: [`hardware.md`](hardware.md).

## Where new knowledge belongs

| Kind of knowledge | Record it in |
|---|---|
| A choice between alternatives | A new ADR in `decisions/`, plus the index and this map |
| A wire format, schema or contract | A spec in `specs/` |
| How a metric is measured | `specs/measurement-methods.md` |
| A phase change or new exit criterion | `phases.md` |
| An unknown or undecided choice | `open-questions.md` |
| A danger, dependency or failure mode | `risks.md` |
| A word a new contributor may not know | `glossary.md` |
| An external source or hardware fact | `references.md`, then update the owning spec |
| A verified code checkout | `checkouts.md` |
| A device identity, hardware profile or role assignment | `hardware.md` |
| A cross-project aim, workstream or program roadmap | `ecosystem.md` |
| A raylib-psp commitment or acceptance criterion | `raylib-psp.md` |
| A repository or directory layout change | `repository-structure.md`, plus `architecture.md` and `AGENTS.md` |
| A definition of how program, phases and sprints relate | `delivery-model.md` |
| The current phase, active sprint or blocker | `status.md` |
| A graphics-library research backlog or experiment | `analysis/graphics-libraries.md` |
| A technique observed in a reference implementation | `analysis/` (use the template in `analysis/README.md`) |
| A sprint plan or retrospective | `sprints/`, using `sprints/template.md` |
| A measured baseline or measurement report | `measurements/` |
| A local agent skill or toolchain convention | `AGENTS.md`; skills live outside the repository |
| A change to repository layout or commands | `AGENTS.md` and this map |

## Local agent skills

User-scope skills are installed outside this repository under `/home/psp/.kimi-code/skills` and are documented in `AGENTS.md` at the repository root:

- `psp-developer` — PSP homebrew, PSPDEV/PSPSDK, profiling and hardware behavior.
- `vita-port` — porting games and engines to PS Vita.
- `vita-app-port` — porting Android apps and non-game tools to PS Vita.

Skills are not project source and are not part of the MkDocs site. Project ADRs, specs and `AGENTS.md` take precedence over generic skill advice.

## Maintenance rules

1. Add every new document to the inventory in the same change that creates it.
2. When an ADR supersedes another, mark the older one **Superseded** and link forward.
3. Keep the status vocabulary honest. A document is not **Accepted** because it was written; it is accepted because a decision was made.
4. If an accepted spec and the implementation disagree, fix the implementation or write a new ADR. Do not silently edit history.
5. Update `AGENTS.md` when the tree, commands or sources of truth change.
6. Do not claim implemented behaviour without verifying it in the tree.

## Coverage of the original memo

| Memo chapter | Maintained location |
|---|---|
| §1 Revised architecture inspired by TMOG | [`architecture.md`](architecture.md) (design lineage), [ADR-0001](decisions/0001-core-gui-separation.md) |
| §2 Should we reconsider Dear ImGui? | [ADR-0003](decisions/0003-windows-first-native-ui.md) (full comparison table), [`architecture.md`](architecture.md) |
| §3 Navigation | [`ui.md`](ui.md), [`project-overview.md`](project-overview.md) |
| §4 Visual identity | [`ui.md`](ui.md) (mock-up and widgets), [`vision.md`](vision.md) |
| §5 Themes | [`ui.md`](ui.md) (palette and historical preview) |
| §6 Flight Recorder | [`architecture.md`](architecture.md) (investigation targets), [`specs/measurement-methods.md`](specs/measurement-methods.md) (target-to-metric coverage), [`specs/trace-format.md`](specs/trace-format.md), [ADR-0002](decisions/0002-host-side-recording.md) |
| §7 Source organization | [`architecture.md`](architecture.md) |
| §8 Technology stack | [`architecture.md`](architecture.md) (full proposed stack table) |
| §9 Ecosystem | [`project-overview.md`](project-overview.md), [`vision.md`](vision.md) (design lineage), [`glossary.md`](glossary.md) |

Post-memo additions are tracked in the inventory: the raylib-psp promise, dual-target/Vita strategy, delivery model, status dashboard, repository structure, case studies and graphics research.

The detailed memo content is carried explicitly: the ImGui/Win32 comparison matrix is in ADR-0003; the instrument-panel mock-up and theme preview are in `ui.md`; the Flight Recorder investigation targets and their metric coverage are in `architecture.md` and `specs/measurement-methods.md`; the Windows technology stack is in `architecture.md`; and the TMOG lineage is recorded in `architecture.md`, `project-overview.md` and `vision.md`.

## Reserved slots

These are known gaps, not forgotten documents:

- Detailed UI component specification (per-widget behaviour, layout tokens, final typography)
- Symbol pipeline (ELF/DWARF, PRX load addresses, build matching)
- Remote Screen integration and USB scheduling details
- Plugin/extension API for third-party analyses
- Installer, driver distribution and release process
- Protocol conformance test vectors
- Trace format formal grammar and reference reader
- Vita transport and privilege model (Phase 9)
- Vita metric definitions and target-scope matrix
