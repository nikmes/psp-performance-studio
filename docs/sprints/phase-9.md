# Phase 9 — PS Vita target backend

> **Status:** Planned — sprints 33–37 written and Ready · **Indicative sprints:** 33–37 · **Phase definition:** [Phases](../phases.md)

Add PS Vita as a second target backend after the PSP measurement path is proven, without forking the core.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 33 | [Vita toolchain, deploy and transport/privilege spike](sprint-33-vita-toolchain-transport.md) | **Ready** |
| 34 | [Device identity and capability negotiation](sprint-34-vita-identity-capabilities.md) | **Ready** |
| 35 | [Vita telemetry live session](sprint-35-vita-telemetry.md) | **Ready** |
| 36 | [Recorder, replay and target-aware analysis](sprint-36-vita-recorder-analysis.md) | **Ready** |
| 37 | [Benchmark feasibility and the Phase 9 gate](sprint-37-vita-benchmark-gate.md) | **Ready** |

Numbering note: Phase 8 owns 28–31 and Sprint 32 is its follow-up spike, so Phase 9
starts at 33. The earlier 31–34 sketch collided with Phase 8 and is replaced.

## Why five sprints

The transport and privilege decision (33) gates every later choice, so it is a
sprint of its own rather than a task inside an agent sprint. Identity and
capability negotiation (34) comes before telemetry because the host must not
label a Vita stream by guesswork. Telemetry (35) and recorder/analysis (36)
split the live path from the persisted path, matching how the PSP path was
built. The gate sprint (37) owns the benchmark decision and the PSP regression.

## Dependency and ordering

- Phase 9 does not depend on the raylib-psp checkout; it touches `core/` and
  `target/vita/`. Sprint 32 (the Phase 8 follow-up) runs first if scheduled.
- Sprint 33 depends on the Vita being reachable and VitaCompanion running; the
  address is DHCP-assigned and must be re-discovered each session.
- Sprint 37's PSP regression uses both lanes; a busy lane is recorded as a gap,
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
