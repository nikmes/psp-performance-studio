# Phase 9 — PS Vita target backend

> **Status:** Planned · **Indicative sprints:** 31–34 · **Phase definition:** [Phases](../phases.md)

Add PS Vita as a second target backend after the PSP measurement path is proven, without forking the core.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 31 | Vita toolchain verification, transport/privilege spike and minimal target agent | Planned |
| 32 | Device identity, capability negotiation and host device switch | Planned |
| 33 | Vita telemetry, recorder and replay through the shared core | Planned |
| 34 | Vita analysis spike, benchmark adapter and Phase 9 gate | Planned |

## Phase gate

A Vita session is captured, recorded and replayed through the same core and trace container; device-specific code stays in `target/vita/`; the host identifies the target and never compares PSP/Vita metrics without matching definitions; PSP tests and benchmarks still pass.

## Links

- [Sprint process](README.md)
- [Phase 8](phase-8.md)
- [Dual-target decision](../decisions/0006-dual-target-and-toolchains.md)
- [Repository structure](../repository-structure.md)
- [Protocol spec](../specs/protocol.md)
