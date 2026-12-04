# Phase 4 — Memory, VFPU, Media Engine and cache

> **Status:** Done · **Indicative sprints:** 12–13 · **Phase definition:** [Phases](../phases.md)

Cover the remaining subsystems without inventing measurements.

## Sprint sequence

| Sprint | Focus | Status |
|---|---|---|
| 12 | [Memory map, pools and fragmentation](sprint-12-memory-map.md) | **Done** |
| 13 | [VFPU, Media Engine, cache and the gate](sprint-13-vfpu-me-cache.md) | **Done** |

## Phase gate

Every metric in these views has a method and provenance in [Measurement methods](../specs/measurement-methods.md); unsupported metrics are disabled with an explanation, not faked.

## Gate evidence

[`../measurements/2026-12-04-phase-4-gate.md`](../measurements/2026-12-04-phase-4-gate.md) — passed with two metrics labelled `unavailable` (ME codec start, cache misses) and one `unsupported` (custom ME execution).

## Links

- [Sprint process](README.md)
- [Phase 3](phase-3.md)
- [Measurement methods](../specs/measurement-methods.md)
- [Glossary](../glossary.md)
