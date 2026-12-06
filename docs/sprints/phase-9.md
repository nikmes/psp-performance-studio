# Phase 9 — PS Vita target backend

> **Status:** Planned — sprints 32–36 written and Ready · **Indicative sprints:** 32–36 · **Phase definition:** [Phases](../phases.md)

Add PS Vita as a second target backend after the PSP measurement path is proven, without forking the core.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 32 | [Vita toolchain, deploy and transport/privilege spike](sprint-32-vita-toolchain-transport.md) | **Ready** |
| 33 | [Device identity and capability negotiation](sprint-33-vita-identity-capabilities.md) | **Ready** |
| 34 | [Vita telemetry live session](sprint-34-vita-telemetry.md) | **Ready** |
| 35 | [Recorder, replay and target-aware analysis](sprint-35-vita-recorder-analysis.md) | **Ready** |
| 36 | [Benchmark feasibility and the Phase 9 gate](sprint-36-vita-benchmark-gate.md) | **Ready** |

Numbering note: Phase 8 owns 28–31, so Phase 9 starts at 32. The earlier
31–34 sketch collided with Phase 8 and is replaced.

## Why five sprints

The transport and privilege decision (32) gates every later choice, so it is a
sprint of its own rather than a task inside an agent sprint. Identity and
capability negotiation (33) comes before telemetry because the host must not
label a Vita stream by guesswork. Telemetry (34) and recorder/analysis (35)
split the live path from the persisted path, matching how the PSP path was
built. The gate sprint (36) owns the benchmark decision and the PSP regression.

## Dependency and ordering

- Phase 9 does **not** depend on Phase 8's held Sprint 29; the two touch
  different trees (`core/` and this repository vs `/home/psp/raylib-psp`).
  Phase 9 can start while Sprint 29 waits for raylib-psp to settle.
- Sprint 32 depends on the Vita being reachable and VitaCompanion running; the
  address is DHCP-assigned and must be re-discovered each session.
- Sprint 36's PSP regression uses both lanes; a busy lane is recorded as a gap,
  not skipped silently.

## Phase gate

A Vita session is captured, recorded and replayed through the same core and
trace container; device-specific code stays in `target/vita/`; the host
identifies the target and never compares PSP/Vita metrics without matching
definitions; PSP tests and benchmarks still pass.

## Links

- [Sprint process](README.md)
- [Phase 8](phase-8.md)
- [Dual-target decision](../decisions/0006-dual-target-and-toolchains.md)
- [Repository structure](../repository-structure.md)
- [Protocol spec](../specs/protocol.md)
- [Vita hardware notes](../hardware.md)
